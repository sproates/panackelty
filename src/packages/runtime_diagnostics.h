#ifndef PANACKELTY_RUNTIME_DIAGNOSTICS_H
#define PANACKELTY_RUNTIME_DIAGNOSTICS_H
/* Private source-error coordinator. All subprocesses use runner_child, so the
 * program retains inherited stdio and the launcher's signal/status semantics. */
#include <limits.h>
#ifndef PANACK_DIAGNOSTIC_REPLAY_SECONDS
#define PANACK_DIAGNOSTIC_REPLAY_SECONDS 60
#endif

static int diagnostic_status(int status) {
    if (status < 0) return 1;
    if (WIFEXITED(status)) return WEXITSTATUS(status);
    return WIFSIGNALED(status) ? 128 + WTERMSIG(status) : 1;
}
static int diagnostic_signal(int status) { return status >= 0 && WIFSIGNALED(status) ? WTERMSIG(status) : 0; }
static bool diagnostic_success(int status) { return status >= 0 && WIFEXITED(status) && WEXITSTATUS(status) == 0; }
static bool diagnostic_suffix(const char *path, const char *suffix) {
    size_t a = strlen(path), b = strlen(suffix);
    return a >= b && !strcmp(path + a - b, suffix);
}
static int diagnostic_open(const char *path, int flags) {
    int fd = open(path, flags | O_CLOEXEC | O_NOFOLLOW, 0600);
    if (fd >= 0 && fd < 3) { int copy = fcntl(fd, F_DUPFD_CLOEXEC, 3); close(fd); fd = copy; }
    if (fd >= 0 && (flags & O_CREAT) && fchmod(fd, 0600)) { close(fd); return -1; }
    return fd;
}
static bool diagnostic_copy(const char *source, const char *destination) {
    int input = open(source, O_RDONLY | O_CLOEXEC | O_NONBLOCK);
    int output = diagnostic_open(destination, O_WRONLY | O_CREAT | O_EXCL);
    struct stat st;
    bool ok = input >= 0 && output >= 0 && !fstat(input, &st) && S_ISREG(st.st_mode) && st.st_size >= 0 && st.st_size <= 16777216;
    char data[8192]; size_t total = 0;
    while (ok && !interrupted) {
        ssize_t n = read(input, data, sizeof data);
        if (n < 0 && errno == EINTR) continue;
        if (n == 0) break;
        if (n < 0 || (total += (size_t)n) > 16777216) { ok = false; break; }
        size_t at = 0;
        while (at < (size_t)n) {
            ssize_t written = write(output, data + at, (size_t)n - at);
            if (written < 0 && errno == EINTR) continue;
            if (written <= 0) { ok = false; break; }
            at += (size_t)written;
        }
    }
    if (input >= 0) close(input);
    if (output >= 0 && close(output)) ok = false;
    return ok && !interrupted;
}
static void diagnostic_unavailable(void) { fputs("source context unavailable: runtime report or source-map validation failed\n", stderr); }

/* If optional staging is unavailable, retain ordinary standalone execution.
 * No application has started at this point, so this cannot rerun a program. */
static int diagnostic_plain(char *vm, char *compiler, char *input, bool saved,
                            int argc, char **argv, int first_argument) {
    char **command = calloc((size_t)(argc - first_argument) + 6, sizeof *command);
    if (!command) return 1;
    int n = 0; command[n++] = vm; command[n++] = "run";
    if (!saved) { command[n++] = compiler; command[n++] = "run"; }
    command[n++] = input;
    for (int i = first_argument; i < argc; i++) command[n++] = argv[i];
    execv(vm, command);
    perror("panack runtime"); free(command); return 127;
}

/* vm compiler package-tool [--project manifest] [source.panack|saved.bc]
 * [--source source.panack --source-map map] [-- application arguments] */
static int runtime_diagnostics(int argc, char **argv, char *runner) {
    if (argc < 3) return 2;
    char *vm = argv[0], *compiler = argv[1], *packages = argv[2];
    char *project = NULL, *input = NULL, *source = NULL, *map = NULL;
    int first_argument = argc;
    for (int i = 3; i < argc; i++) {
        if (!strcmp(argv[i], "--")) { first_argument = i + 1; break; }
        char **option = !strcmp(argv[i], "--project") ? &project :
            !strcmp(argv[i], "--source") ? &source : !strcmp(argv[i], "--source-map") ? &map : NULL;
        if (option) {
            if (*option || i + 1 >= argc || !*argv[i + 1]) goto usage;
            *option = argv[++i];
        } else if (!input && argv[i][0] != '-') input = argv[i];
        else goto usage;
    }
    bool saved = input && diagnostic_suffix(input, ".bc");
    if ((!input && !project) || (input && !saved && !diagnostic_suffix(input, ".panack")) ||
        (!saved && (source || map || (project && input))) || (project && source) ||
        (saved && !project && ((source == NULL) != (map == NULL))) ||
        (source && !diagnostic_suffix(source, ".panack"))) goto usage;

    struct sigaction forwarding; memset(&forwarding, 0, sizeof forwarding);
    forwarding.sa_handler = forward_signal; sigemptyset(&forwarding.sa_mask);
    int signals[] = {SIGHUP, SIGINT, SIGQUIT, SIGTERM};
    for (size_t i = 0; i < sizeof signals / sizeof signals[0]; i++)
        if (sigaction(signals[i], &forwarding, NULL)) return 1;
    const char *temporary = getenv("TMPDIR");
    if (!temporary || !*temporary) temporary = "/tmp";
    char directory[PATH_MAX];
    if (snprintf(directory, sizeof directory, "%s/panack-diagnostics.XXXXXX", temporary) >= (int)sizeof directory || !mkdtemp(directory)) {
        if (interrupted) { signal(interrupted, SIG_DFL); raise(interrupted); return 128 + interrupted; }
        if (input) return diagnostic_plain(vm, compiler, input, saved, argc, argv, first_argument);
        fputs("panack: cannot create private diagnostic workspace\n", stderr); return 1;
    }
    enum { ARTIFACT, MAP, REPORT, DESCRIPTOR, OUTPUT, FILES };
    const char *names[FILES] = {"program.bc", "program.pmap", "failure", "resolved.json", "context"};
    char paths[FILES][PATH_MAX];
    if (strlen(directory) + 32 >= PATH_MAX) { rmdir(directory); return 1; }
    for (int i = 0; i < FILES; i++) {
        strcpy(paths[i], directory); strcat(paths[i], "/"); strcat(paths[i], names[i]);
    }
    int status = 1, terminal_signal = 0, null = diagnostic_open("/dev/null", O_RDWR), report = -1, out = -1;
    bool application_finished = false;
    if (null < 0 || interrupted) goto cleanup;
    bool mapped = saved ? map != NULL : true;
    if (project) {
        int descriptor = diagnostic_open(paths[DESCRIPTOR], O_WRONLY | O_CREAT | O_EXCL);
        if (descriptor < 0) goto cleanup;
        char parent[PATH_MAX], resolved_parent[PATH_MAX];
        if (strlen(project) >= sizeof parent) { close(descriptor); goto cleanup; }
        strcpy(parent, project);
        char *slash = strrchr(parent, '/');
        if (slash == parent) slash[1] = 0;
        else if (slash) *slash = 0;
        else strcpy(parent, ".");
        /* Source runs use ordinary preparation, under the existing project
         * lock. Saved-program metadata and later replay never fetch. */
        char *prepare_saved[] = {vm, "run", packages, "prepare", "--project", project, NULL};
        char *prepare_source[] = {runner, "--project-exec", resolved_parent, vm, "run", packages,
            "prepare-run", "--project", project, "default", "online", NULL};
        int prepared = -1;
        if (saved || realpath(parent, resolved_parent))
            prepared = runner_child(saved ? prepare_saved : prepare_source, descriptor, saved ? null : -1, -1, saved ? PANACK_DIAGNOSTIC_REPLAY_SECONDS : 0);
        else fputs("panack: project directory is unavailable\n", stderr);
        close(descriptor);
        if (interrupted) { status = diagnostic_status(prepared); terminal_signal = diagnostic_signal(prepared); goto cleanup; }
        if (!diagnostic_success(prepared)) {
            if (!saved) { status = diagnostic_status(prepared); terminal_signal = diagnostic_signal(prepared); goto cleanup; }
            mapped = false;
        }
    }
    if (saved) {
        if (!diagnostic_copy(input, paths[ARTIFACT])) { if (!interrupted) fputs("error: could not read artifact\n", stderr); goto cleanup; }
        if (mapped) { mapped = diagnostic_copy(map, paths[MAP]); map = paths[MAP]; }
    } else {
        char *compile[14]; int n = 0;
        compile[n++] = vm; compile[n++] = "run"; compile[n++] = compiler; compile[n++] = "compile";
        if (project) { compile[n++] = "--resolved-project"; compile[n++] = paths[DESCRIPTOR]; }
        else compile[n++] = input;
        compile[n++] = "-o"; compile[n++] = paths[ARTIFACT];
        int ordinary_end = n;
        compile[n++] = "--source-map"; compile[n++] = paths[MAP]; compile[n] = NULL;
        mode_t normal_mask = umask(077);
        int compiled = runner_child(compile, null, null, -1, 0);
        umask(normal_mask);
        if (interrupted) { status = diagnostic_status(compiled); terminal_signal = diagnostic_signal(compiled); goto cleanup; }
        if (!diagnostic_success(compiled)) {
            /* Mapping is optional. Retry compilation, never execution, through
             * the ordinary path if bounded metadata preparation failed. */
            mapped = false; unlink(paths[ARTIFACT]); unlink(paths[MAP]);
            compile[ordinary_end] = NULL;
            umask(077);
            compiled = runner_child(compile, null, -1, -1, 0);
            umask(normal_mask);
        }
        if (!diagnostic_success(compiled) || interrupted) { status = diagnostic_status(compiled); terminal_signal = diagnostic_signal(compiled); goto cleanup; }
        source = input; map = paths[MAP];
    }
    if (interrupted) goto cleanup;
    report = diagnostic_open(paths[REPORT], O_RDWR | O_CREAT | O_EXCL);
    char fd_text[32]; snprintf(fd_text, sizeof fd_text, "%d", report);
    size_t argument_count = (size_t)(argc - first_argument);
    char **execute = calloc(argument_count + 6, sizeof *execute);
    if (!execute) goto cleanup;
    size_t count = 0; execute[count++] = vm;
    if (report >= 0) { execute[count++] = "--failure-report"; execute[count++] = fd_text; }
    execute[count++] = "run"; execute[count++] = paths[ARTIFACT];
    for (int i = first_argument; i < argc; i++) execute[count++] = argv[i];
    int executed = runner_child(execute, -1, -1, report, 0);
    application_finished = true;
    free(execute); status = diagnostic_status(executed); terminal_signal = diagnostic_signal(executed);
    if (interrupted || executed < 0 || !WIFEXITED(executed) || status == 0) goto cleanup;
    /* Optional stderr output must not turn a completed application failure into
     * SIGPIPE if the caller closes its reader before source replay finishes. */
    struct sigaction no_pipe; memset(&no_pipe, 0, sizeof no_pipe);
    no_pipe.sa_handler = SIG_IGN; sigemptyset(&no_pipe.sa_mask);
    if (sigaction(SIGPIPE, &no_pipe, NULL)) goto cleanup;

    struct stat record;
    /* Deliberate process.exit and invalid bytecode do not invent trap frames. */
    if (report < 0 || fstat(report, &record) || record.st_size == 0) goto cleanup;
    if (!mapped || record.st_size > 298) { diagnostic_unavailable(); goto cleanup; }
    out = diagnostic_open(paths[OUTPUT], O_RDWR | O_CREAT | O_EXCL);
    if (out < 0) { diagnostic_unavailable(); goto cleanup; }
    char *locate[16]; int n = 0;
    locate[n++] = vm; locate[n++] = "run"; locate[n++] = compiler; locate[n++] = "locate";
    if (project) { locate[n++] = "--resolved-project"; locate[n++] = paths[DESCRIPTOR]; }
    locate[n++] = paths[ARTIFACT];
    if (!project) { locate[n++] = "--source"; locate[n++] = source; }
    locate[n++] = "--source-map"; locate[n++] = map;
    locate[n++] = "--failure-report"; locate[n++] = paths[REPORT]; locate[n] = NULL;
    int located = runner_child(locate, out, null, -1, PANACK_DIAGNOSTIC_REPLAY_SECONDS);
    struct stat rendered;
    if (interrupted || !diagnostic_success(located) || fstat(out, &rendered) || rendered.st_size <= 0 || rendered.st_size > 32768) {
        diagnostic_unavailable(); goto cleanup;
    }
    char output[32768];
    if (lseek(out, 0, SEEK_SET) < 0 || read(out, output, (size_t)rendered.st_size) != rendered.st_size) diagnostic_unavailable();
    else (void)fwrite(output, 1, (size_t)rendered.st_size, stderr);
cleanup:
    if (out >= 0) close(out);
    if (report >= 0) close(report);
    if (null >= 0) close(null);
    for (int i = 0; i < FILES; i++) unlink(paths[i]);
    rmdir(directory);
    if (interrupted && !application_finished) { terminal_signal = interrupted; status = 128 + terminal_signal; }
    if (terminal_signal) {
        struct sigaction action; memset(&action, 0, sizeof action);
        action.sa_handler = SIG_DFL; sigemptyset(&action.sa_mask);
        sigaction(terminal_signal, &action, NULL);
        sigset_t mask; sigemptyset(&mask); sigaddset(&mask, terminal_signal);
        sigprocmask(SIG_UNBLOCK, &mask, NULL);
        raise(terminal_signal);
    }
    return status;
usage:
    fputs("usage: panack run --source-errors [--project panack.json] SOURCE.panack|ARTIFACT.bc [--source SOURCE.panack --source-map MAP] [-- arguments...]\n", stderr);
    return 2;
}
#endif
