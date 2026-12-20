/* OS lifetime evidence for protected invocations. Never unlock a shared open
 * description: descendants may still own it. Recovery keeps complete records. */
#include <dirent.h>
#define INVOCATION_MARKER "panack-invocation-v1\n"
#define INVOCATION_LIMIT 4096
struct invocation_lease {
    int directory, record;
    struct stat identity, file;
    char name[81], contents[512];
    ssize_t length;
};
static bool invocation_owned(const struct stat *s, bool directory) {
    return (directory ? S_ISDIR(s->st_mode) : S_ISREG(s->st_mode)) &&
        s->st_uid == getuid() && !(s->st_mode & 0022) && (directory || s->st_nlink == 1);
}
static bool invocation_name(const char *name) {
    size_t n = strlen(name);
    if (n <= 4 || n > 80 || strncmp(name, "use.", 4)) return false;
    for (size_t i = 4; i < n; i++)
        if (!((name[i] >= 'a' && name[i] <= 'z') || (name[i] >= 'A' && name[i] <= 'Z') ||
              (name[i] >= '0' && name[i] <= '9'))) return false;
    return true;
}
static bool invocation_contents(const char *data, ssize_t length) {
    size_t marker = sizeof INVOCATION_MARKER - 1;
    if (length <= (ssize_t)marker || length >= 512 || memcmp(data, INVOCATION_MARKER, marker) ||
        memchr(data, 0, (size_t)length) || data[length - 1] != '\n') return false;
    /* Remaining fields are the diagnostic PID, and optionally runtime/generation.
     * They are never interpreted as liveness or deletion authority. */
    size_t i = marker, start = i;
    while (i < (size_t)length && data[i] >= '0' && data[i] <= '9') i++;
    if (i == start || i - start > 20 || data[start] == '0' || data[i++] != '\n') return false;
    if (i == (size_t)length) return true;
    if ((size_t)length - i < 9 || memcmp(data + i, "releases/", 9)) return false;
    i += 9; start = i;
    while (i < (size_t)length && data[i] != '\n') {
        char c = data[i++];
        if (!((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
              (c >= '0' && c <= '9') || c == '.' || c == '-' || c == '_')) return false;
    }
    if (i == start || i - start > 256 || i >= (size_t)length) return false;
    i++;
    if ((size_t)length - i < 5 || memcmp(data + i, "gen.", 4)) return false;
    i += 4; start = i;
    while (i < (size_t)length && data[i] != '\n') {
        char c = data[i++];
        if (!((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9'))) return false;
    }
    return i > start && i - start <= 76 && i + 1 == (size_t)length;
}
static bool invocation_only_record(int directory) {
    int copy = openat(directory, ".", O_RDONLY | O_DIRECTORY | O_CLOEXEC);
    DIR *stream = copy < 0 ? NULL : fdopendir(copy);
    if (!stream) { if (copy >= 0) close(copy); return false; }
    bool valid = true; struct dirent *entry;
    errno = 0;
    while ((entry = readdir(stream))) {
        if (strcmp(entry->d_name, ".") && strcmp(entry->d_name, "..") &&
            strcmp(entry->d_name, "supervisor")) { valid = false; break; }
    }
    if (errno) valid = false;
    closedir(stream); return valid;
}
static bool invocation_read(struct invocation_lease *lease) {
    struct stat named;
    if (fstat(lease->directory, &lease->identity) || !invocation_owned(&lease->identity, true) ||
        !invocation_only_record(lease->directory)) return false;
    lease->record = openat(lease->directory, "supervisor", O_RDWR | O_NOFOLLOW | O_CLOEXEC);
    if (lease->record < 0 || fstat(lease->record, &lease->file) || !invocation_owned(&lease->file, false) ||
        fstatat(lease->directory, "supervisor", &named, AT_SYMLINK_NOFOLLOW) ||
        named.st_dev != lease->file.st_dev || named.st_ino != lease->file.st_ino) return false;
    lease->length = pread(lease->record, lease->contents, sizeof lease->contents, 0);
    return invocation_contents(lease->contents, lease->length);
}
static bool invocation_lock_descriptor(const char *path) {
    struct invocation_lease lease = { .directory = -1, .record = -1 };
    lease.directory = open(path, O_RDONLY | O_DIRECTORY | O_NOFOLLOW | O_CLOEXEC);
    struct stat inherited;
    bool valid = lease.directory >= 0 && invocation_read(&lease) &&
        !fstat(9, &inherited) && inherited.st_dev == lease.file.st_dev && inherited.st_ino == lease.file.st_ino &&
        !flock(9, LOCK_EX | LOCK_NB);
    if (lease.record >= 0) close(lease.record);
    if (lease.directory >= 0) close(lease.directory);
    return valid;
}
static int invocation_rename(int from, const char *name, int to) {
#ifdef __APPLE__
    return renameatx_np(from, name, to, name, RENAME_EXCL);
#elif defined(__linux__)
    return (int)syscall(SYS_renameat2, from, name, to, name, 1);
#else
    errno = ENOTSUP; return -1;
#endif
}
static bool invocation_finish(const char *path) {
    struct invocation_lease lease = { .directory = -1, .record = -1 };
    struct stat named;
    lease.directory = open(path, O_RDONLY | O_DIRECTORY | O_NOFOLLOW | O_CLOEXEC);
    bool valid = lease.directory >= 0 && invocation_read(&lease) &&
        !flock(lease.record, LOCK_EX | LOCK_NB) &&
        !lstat(path, &named) && named.st_dev == lease.identity.st_dev && named.st_ino == lease.identity.st_ino &&
        !fstatat(lease.directory, "supervisor", &named, AT_SYMLINK_NOFOLLOW) &&
        named.st_dev == lease.file.st_dev && named.st_ino == lease.file.st_ino;
    /* Keep the independently acquired lock through both removals. Recovery
     * must never validate the record and then archive a concurrently emptied root. */
    if (valid) valid = !unlinkat(lease.directory, "supervisor", 0) && !rmdir(path);
    if (lease.record >= 0) close(lease.record);
    if (lease.directory >= 0) close(lease.directory);
    return valid;
}
static int invocation_recover(const char *roots, const char *history) {
    int root = open(roots, O_RDONLY | O_DIRECTORY | O_NOFOLLOW | O_CLOEXEC);
    int archive = open(history, O_RDONLY | O_DIRECTORY | O_NOFOLLOW | O_CLOEXEC);
    struct stat s;
    struct invocation_lease *leases = calloc(INVOCATION_LIMIT, sizeof *leases);
    size_t count = 0; int result = 1; DIR *stream = NULL;
    if (root < 0 || archive < 0 || !leases || fstat(root, &s) || !invocation_owned(&s, true) ||
        fstat(archive, &s) || !invocation_owned(&s, true)) goto done;
    int scan = openat(root, ".", O_RDONLY | O_DIRECTORY | O_CLOEXEC);
    stream = scan < 0 ? NULL : fdopendir(scan);
    if (!stream) { if (scan >= 0) close(scan); goto done; }
    struct dirent *entry;
    for (;;) {
        errno = 0; entry = readdir(stream);
        if (!entry) { if (errno) goto done; break; }
        if (!strcmp(entry->d_name, ".") || !strcmp(entry->d_name, "..")) continue;
        if (!invocation_name(entry->d_name) || count == INVOCATION_LIMIT) goto done;
        struct invocation_lease *lease = &leases[count++];
        lease->record = -1;
        strcpy(lease->name, entry->d_name);
        lease->directory = openat(root, entry->d_name, O_RDONLY | O_DIRECTORY | O_NOFOLLOW | O_CLOEXEC);
        if (lease->directory < 0 || !invocation_read(lease) || flock(lease->record, LOCK_EX | LOCK_NB)) goto done;
        if (!fstatat(archive, lease->name, &s, AT_SYMLINK_NOFOLLOW) || errno != ENOENT) goto done;
    }
    /* Admission is held by the caller. Check every record before moving any.
     * Each rename is a complete retirement; interruption can safely be retried. */
    for (size_t i = 0; i < count; i++) {
        struct invocation_lease *lease = &leases[i];
        char contents[512];
        ssize_t length = pread(lease->record, contents, sizeof contents, 0);
        if (fstatat(root, lease->name, &s, AT_SYMLINK_NOFOLLOW) ||
            s.st_dev != lease->identity.st_dev || s.st_ino != lease->identity.st_ino ||
            !invocation_only_record(lease->directory) ||
            fstatat(lease->directory, "supervisor", &s, AT_SYMLINK_NOFOLLOW) ||
            s.st_dev != lease->file.st_dev || s.st_ino != lease->file.st_ino ||
            length != lease->length || memcmp(contents, lease->contents, (size_t)length)) goto done;
    }
    for (size_t i = 0; i < count; i++)
        if (invocation_rename(root, leases[i].name, archive)) goto done;
    printf("Recovered %zu interrupted invocation record%s. Retained history: %s\n", count, count == 1 ? "" : "s", history);
    result = 0;
done:
    if (result) fputs("panack: active, legacy, incomplete or changed invocation records prevent recovery; nothing may be forced. Stop tools and background work before retrying.\n", stderr);
    if (stream) closedir(stream);
    for (size_t i = 0; i < count; i++) {
        if (leases[i].record >= 0) close(leases[i].record);
        if (leases[i].directory >= 0) close(leases[i].directory);
    }
    free(leases);
    if (root >= 0) close(root);
    if (archive >= 0) close(archive);
    return result;
}
