#include "platform.h"
#include "filesystem_stage.h"
#include "builtins_internal.h"
#include "host_types.h"
#include "typed_native.h"
#include <errno.h>
#include <stdlib.h>
#include <string.h>
#include <stdatomic.h>
#ifndef __EMSCRIPTEN__
#include <dirent.h>
#include <pthread.h>
#include <fcntl.h>
#include <stdio.h>
#include <sys/stat.h>
#include <unistd.h>
#ifdef __linux__
#include <sys/syscall.h>
#endif
/* Handles belong to one VM invocation. Slots are never reused, so a closed
 * handle cannot acquire a later stage. No package or archive policy lives here. */
#define STAGE_LIMIT 64
#define STAGE_TABLE_LIMIT 32
#define CHUNK_LIMIT 65536
struct Stage { int parent, directory; char *parent_path; char name[64]; bool live, consumed; atomic_bool busy; };
struct VMFilesystemStages { struct Stage slots[STAGE_LIMIT]; atomic_size_t count, references; VMStageOwner *owner; VMIOOwner *io_owner; atomic_bool cleanup_failed; struct VMFilesystemStages *cleanup_next; };
#endif

struct VMStageOwner {
    atomic_size_t references;
    /* Owner-thread only. After detach these pointers are identities only;
     * escaped stamped headers retain their own handles. Workers never inspect
     * these fields and final token destruction performs no schema operations. */
    VMSchemaOwner *schema;
    VMSchemaHandle *contracts[64];
    bool detached;
};

VMSchemaHandle *filesystem_stage_value_contract(const Value *value)
{
    if(!value||value->kind!=V_DIRECTORY_STAGE||!value_schema(value))return NULL;
    VMStageOwner *owner=value->as.directory_stage.owner;size_t slot=value->as.directory_stage.slot;
    return owner&&slot&&slot<=64&&owner->contracts[slot-1]==value_schema(value)?value_schema(value):NULL;
}

static VMSchemaOwner *stage_schema(VM *vm)
{
    return vm->program&&vm->program->verified_typed?vm->program->schema_owner:NULL;
}

#ifndef __EMSCRIPTEN__
static void stage_detach(VMStageOwner *owner)
{
    if(!owner||owner->detached)return;
    owner->detached=true;
    for(size_t i=0;i<64;i++)vm_schema_handle_release(owner->contracts[i]);
    vm_schema_owner_release(owner->schema);
}
#endif

void filesystem_stage_owner_release(VMStageOwner *owner)
{
    if (owner && atomic_fetch_sub(&owner->references, 1) == 1) free(owner);
}

static Value *stage_error(const char *operation, const char *code, int error)
{
    char *fields[] = {"operation", "code", "native_code"};
    Value *values[] = {value_data(V_STR, (const uint8_t *)operation, strlen(operation)),
        value_data(V_STR, (const uint8_t *)code, strlen(code)), value_size(error < 0 ? 0 : (size_t)error)};
    Value *record = values[0] && values[1] && values[2] ? named_value(V_RECORD, "HostError", fields, values, 3) : NULL;
    for (size_t i = 0; i < 3; i++) release(values[i]);
    return host_variant("Error", record);
}
#ifndef __EMSCRIPTEN__
static Value *stage_ok(void) { return host_variant("Ok", value_unit()); }
static char *stage_path(Value *value)
{
    if (value->kind != V_PATH || !value->as.bytes.length || value->as.bytes.length > 4096 ||
        memchr(value->as.bytes.data, 0, value->as.bytes.length)) { errno = EINVAL; return NULL; }
    char *text = malloc(value->as.bytes.length + 1);
    if (text) { memcpy(text, value->as.bytes.data, value->as.bytes.length); text[value->as.bytes.length] = 0; }
    return text;
}
/* Open every ancestor, refusing symlinks. Relative '..' is deliberately not
 * accepted by the confined API; callers can canonicalise a trusted parent. */
static int stage_directory(int base, const char *path)
{
    int current = path[0] == '/' ? open("/", O_RDONLY | O_DIRECTORY | O_CLOEXEC) : dup(base);
    if (current < 0) return -1;
    char *copy = strdup(path), *save = NULL;
    if (!copy) { close(current); return -1; }
    bool first = true;
    (void)first;
    for (char *part = strtok_r(copy, "/", &save); part; part = strtok_r(NULL, "/", &save)) {
        if (!strcmp(part, ".")) continue;
        if (!strcmp(part, "..")) { errno = EINVAL; close(current); free(copy); return -1; }
        int flags = O_RDONLY | O_DIRECTORY | O_NOFOLLOW | O_CLOEXEC;
#ifdef __APPLE__
        /* macOS exposes these root-owned system directories through symlinks.
         * Permit only the initial OS alias, never a user-controlled ancestor. */
        if (first && path[0] == '/' &&
            (!strcmp(part, "tmp") || !strcmp(part, "var") || !strcmp(part, "etc"))) {
            flags &= ~O_NOFOLLOW;
        }
#endif
        first = false;
        int next = openat(current, part, flags);
        int error = errno; close(current); current = next; errno = error;
        if (current < 0) break;
    }
    free(copy); return current;
}
static int stage_parent(int base, char *path, char **leaf)
{
    if (path[0] == '/' || strchr(path, '\\')) { errno = EINVAL; return -1; }
    char *last = strrchr(path, '/');
    *leaf = last ? last + 1 : path;
    if (!**leaf || !strcmp(*leaf, ".") || !strcmp(*leaf, "..")) { errno = EINVAL; return -1; }
    if (!last) return dup(base);
    *last = 0;
    return stage_directory(base, path);
}
static int stage_remove(int parent, const char *name)
{
    int fd = openat(parent, name, O_RDONLY | O_DIRECTORY | O_NOFOLLOW | O_CLOEXEC);
    if (fd < 0) return -1;
    DIR *directory = fdopendir(fd);
    if (!directory) { close(fd); return -1; }
    int error = 0;
    for (;;) {
        errno = 0; struct dirent *entry = readdir(directory);
        if (!entry) { if (errno) error = errno; break; }
        if (!strcmp(entry->d_name, ".") || !strcmp(entry->d_name, "..")) continue;
        struct stat info;
        if (fstatat(fd, entry->d_name, &info, AT_SYMLINK_NOFOLLOW)) { error = errno; break; }
        int result = S_ISDIR(info.st_mode) ? stage_remove(fd, entry->d_name) : unlinkat(fd, entry->d_name, 0);
        if (result) { error = errno; break; }
    }
    closedir(directory);
    if (!error && unlinkat(parent, name, AT_REMOVEDIR)) error = errno;
    errno = error; return error ? -1 : 0;
}
static void stage_forget(struct Stage *stage)
{
    close(stage->directory);
    close(stage->parent);
    free(stage->parent_path);
    stage->live = false;
}

static void stage_cleanup_warning(struct Stage *stage, int error)
{
    fprintf(stderr, "Panack could not clean up staged directory near %s/%s: %s (errno %d). The parent path may have changed; inspect the remaining directory before removing it.\n",
            stage->parent_path, stage->name, strerror(error), error);
}

static int stage_release(struct Stage *stage)
{
    if (!stage->live) return 0;
    int error = 0;
    if (stage->name[0]) {
        struct stat held, named;
        if (fstat(stage->directory, &held) ||
            fstatat(stage->parent, stage->name, &named, AT_SYMLINK_NOFOLLOW) ||
            held.st_dev != named.st_dev || held.st_ino != named.st_ino) {
            error = ESTALE;
        } else if (stage_remove(stage->parent, stage->name)) {
            error = errno;
        }
    }
    if (!error) stage_forget(stage);
    return error;
}

static bool stage_parent_matches(struct Stage *stage)
{
    int cwd = open(".", O_RDONLY | O_DIRECTORY | O_CLOEXEC);
    int parent = cwd < 0 ? -1 : stage_directory(cwd, stage->parent_path);
    if (cwd >= 0) close(cwd);
    if (parent < 0) return false;
    struct stat held, named;
    bool same = !fstat(stage->parent, &held) && !fstat(parent, &named) &&
        held.st_dev == named.st_dev && held.st_ino == named.st_ino;
    close(parent);
    return same;
}

#endif
#ifndef __EMSCRIPTEN__
static atomic_size_t stage_tables, pending_cleanup;
static pthread_mutex_t cleanup_mutex = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t cleanup_ready = PTHREAD_COND_INITIALIZER;
static struct VMFilesystemStages *cleanup_head, *cleanup_tail;
static bool cleanup_started;
static void stage_table_release(struct VMFilesystemStages *table);

static void *stage_cleanup_worker(void *unused)
{
    (void)unused;
    for (;;) {
        pthread_mutex_lock(&cleanup_mutex);
        while (!cleanup_head) pthread_cond_wait(&cleanup_ready, &cleanup_mutex);
        struct VMFilesystemStages *table = cleanup_head;
        cleanup_head = table->cleanup_next;
        if (!cleanup_head) cleanup_tail = NULL;
        pthread_mutex_unlock(&cleanup_mutex);
        stage_table_release(table);
        pthread_mutex_lock(&cleanup_mutex);
        atomic_fetch_sub(&pending_cleanup, 1);
        pthread_cond_broadcast(&cleanup_ready);
        pthread_mutex_unlock(&cleanup_mutex);
    }
    return NULL;
}

static bool stage_cleanup_start(void)
{
    pthread_mutex_lock(&cleanup_mutex);
    if (!cleanup_started) {
        pthread_attr_t attributes;
        if (!pthread_attr_init(&attributes)) {
            int error = pthread_attr_setdetachstate(&attributes, PTHREAD_CREATE_DETACHED);
            pthread_t worker;
            if (!error) error = pthread_create(&worker, &attributes, stage_cleanup_worker, NULL);
            pthread_attr_destroy(&attributes);
            cleanup_started = !error;
        }
    }
    bool started = cleanup_started;
    pthread_mutex_unlock(&cleanup_mutex);
    return started;
}

static bool stage_table_ensure(VM *vm)
{
    if (!vm->filesystem_stages) {
        if (!stage_cleanup_start()) return false;
        size_t count = atomic_load(&stage_tables);
        while (count < STAGE_TABLE_LIMIT &&
               !atomic_compare_exchange_weak(&stage_tables, &count, count + 1)) {}
        if (count == STAGE_TABLE_LIMIT) return false;
        struct VMFilesystemStages *table = calloc(1, sizeof(*table));
        if (!table) { atomic_fetch_sub(&stage_tables, 1); return false; }
        atomic_init(&table->references, 1);
        atomic_init(&table->count, 0);
        atomic_init(&table->cleanup_failed,false);
        for (size_t i = 0; i < STAGE_LIMIT; i++) atomic_init(&table->slots[i].busy, false);
        vm->filesystem_stages = table;
    }
    if (!vm->filesystem_stages->owner) {
        VMStageOwner *owner = calloc(1, sizeof(*owner));
        if (!owner) return false;
        atomic_init(&owner->references, 1);
        owner->schema=stage_schema(vm);
        if(owner->schema&&!vm_schema_owner_retain(owner->schema)){free(owner);return false;}
        vm->filesystem_stages->owner = owner;
    }
    return true;
}

static void stage_table_release(struct VMFilesystemStages *table)
{
    if (atomic_fetch_sub(&table->references, 1) != 1) return;
    for (size_t i = 0; i < table->count; i++) {
        struct Stage *stage = &table->slots[i];
        int error = stage_release(stage);
        if (error) { stage_cleanup_warning(stage, error); stage_forget(stage); atomic_store(&table->cleanup_failed,true); }
    }
    filesystem_stage_owner_release(table->owner);
    VMIOOwner *owner=table->io_owner;
    if(atomic_load(&table->cleanup_failed)) io_owner_fail(owner);
    free(table);
    atomic_fetch_sub(&stage_tables, 1);
    io_owner_leave(owner);
}
#endif

void filesystem_stage_destroy(VM *vm)
{
#ifndef __EMSCRIPTEN__
    struct VMFilesystemStages *table = vm->filesystem_stages;
    vm->filesystem_stages = NULL;
    if (table) {stage_detach(table->owner);stage_table_release(table);}
#else
    (void)vm;
#endif
}
void filesystem_stage_destroy_deferred(VM *vm)
{ filesystem_stage_destroy_deferred_owned(vm,NULL); }
void filesystem_stage_destroy_deferred_owned(VM *vm,VMIOOwner *owner)
{
    (void)owner;
#ifndef __EMSCRIPTEN__
    struct VMFilesystemStages *table = vm->filesystem_stages;
    vm->filesystem_stages = NULL;
    if (!table) return;
    stage_detach(table->owner);
    table->io_owner=owner; io_owner_enter(owner);
    /* Transfer the invocation reference without allocating or doing host I/O. */
    pthread_mutex_lock(&cleanup_mutex);
    atomic_fetch_add(&pending_cleanup, 1);
    if (cleanup_tail) cleanup_tail->cleanup_next = table;
    else cleanup_head = table;
    cleanup_tail = table;
    pthread_cond_signal(&cleanup_ready);
    pthread_mutex_unlock(&cleanup_mutex);
#else
    (void)vm;
#endif
}

size_t filesystem_stage_pending_cleanup(void)
{
#ifndef __EMSCRIPTEN__
    return atomic_load(&pending_cleanup);
#else
    return 0;
#endif
}

static Value *stage_call(VM *vm, const char *name, Value **a, bool leased, size_t creation_slot)
{
#ifdef __EMSCRIPTEN__
    (void)vm; (void)a; (void)leased; (void)creation_slot;
    return stage_error(name, "unsupported", 0);
#else
    if (!strcmp(name, "fs_read_link")) {
        char *root_path = stage_path(a[0]);
        char *relative = stage_path(a[1]);
        if (!root_path || !relative) {
            free(root_path);
            free(relative);
            return stage_error(name, "invalid_path", 0);
        }
        int cwd = open(".", O_RDONLY | O_DIRECTORY | O_CLOEXEC);
        int root = cwd < 0 ? -1 : stage_directory(cwd, root_path);
        if (cwd >= 0) {
            close(cwd);
        }
        char *leaf = NULL;
        int parent = root < 0 ? -1 : stage_parent(root, relative, &leaf);
        int error = errno;
        if (root >= 0) {
            close(root);
        }
        Value *result = NULL;
        if (parent >= 0) {
            // One spare byte distinguishes a supported target from truncation.
            uint8_t target[4097];
            ssize_t count = readlinkat(parent, leaf, (char *)target, sizeof(target));
            error = count < 0 ? errno : count > 4096 ? EOVERFLOW : 0;
            if (!error) {
                result = host_variant("Ok", value_data(V_BYTES, target, (size_t)count));
            }
            close(parent);
        }
        free(root_path);
        free(relative);
        return error ? stage_error(name, "filesystem_error", error) : result;
    }
    if (!strcmp(name, "fs_read_chunk") || !strcmp(name, "fs_atomic_write")) {
        char *full = stage_path(a[0]);
        if (!full) return stage_error(name, "invalid_path", errno);
        char *slash = strrchr(full, '/');
        char *leaf = slash ? slash + 1 : full;
        if (!*leaf || !strcmp(leaf, ".") || !strcmp(leaf, "..")) { free(full); return stage_error(name,"invalid_path",0); }
        char *parent_path = ".";
        if (slash) { *slash = 0; parent_path = slash == full ? "/" : full; }
        int cwd = open(".", O_RDONLY | O_DIRECTORY | O_CLOEXEC);
        int parent = cwd < 0 ? -1 : stage_directory(cwd, parent_path);
        if (cwd >= 0) close(cwd);
        if (parent < 0) { int e=errno; free(full); return stage_error(name,"invalid_parent",e); }
        Value *result = NULL;
        int error = 0;
        if (!strcmp(name,"fs_read_chunk")) {
            size_t offset, limit;
            if (a[1]->kind != V_NAT || a[2]->kind != V_NAT ||
                !pn_big_fits_size(&a[1]->as.integer,&offset) || !pn_big_fits_size(&a[2]->as.integer,&limit) ||
                limit > CHUNK_LIMIT || offset > 256u*1024u*1024u) error=EINVAL;
            else {
                int file=openat(parent,leaf,O_RDONLY|O_NOFOLLOW|O_NONBLOCK|O_CLOEXEC);
                if(file<0) error=errno;
                else {
                    struct stat info;
                    if(fstat(file,&info)) error=errno;
                    else if(!S_ISREG(info.st_mode)) error=EINVAL;
                    uint8_t buffer[CHUNK_LIMIT]; ssize_t count=-1;
                    if(!error) {
                        do { count=pread(file,buffer,limit,(off_t)offset); } while(count<0 && errno==EINTR);
                        if(count<0)error=errno;
                    }
                    if(close(file)&&!error)error=errno;
                    if(!error)result=host_variant("Ok",value_data(V_BYTES,buffer,(size_t)count));
                }
            }
        } else {
            if(a[1]->kind!=V_BYTES || a[1]->as.bytes.length>32u*1024u*1024u)error=EINVAL;
            char temporary[64];int file=-1;
            for(unsigned attempt=0;!error && attempt<128;attempt++) {
                snprintf(temporary,sizeof(temporary),".panack-write-%ld-%u",(long)getpid(),attempt);
                file=openat(parent,temporary,O_WRONLY|O_CREAT|O_EXCL|O_NOFOLLOW|O_CLOEXEC,0600);
                if(file>=0)break;
                if(errno!=EEXIST)error=errno;
            }
            if(file<0 && !error)error=EEXIST;
            if(file>=0) {
                size_t at=0;
                while(!error && at<a[1]->as.bytes.length) {
                    ssize_t count=write(file,a[1]->as.bytes.data+at,a[1]->as.bytes.length-at);
                    if(count>0)at+=(size_t)count;
                    else if(count<0&&errno==EINTR)continue;
                    else error=count<0?errno:EIO;
                }
                if(close(file)&&!error)error=errno;
                struct stat target;
                int exists=fstatat(parent,leaf,&target,AT_SYMLINK_NOFOLLOW);
                if(!error && ((!exists&&!S_ISREG(target.st_mode)) || (exists&&errno!=ENOENT)))error=EINVAL;
                if(!error&&renameat(parent,temporary,parent,leaf))error=errno;
                if(error)unlinkat(parent,temporary,0);
                else result=stage_ok();
            }
        }
        close(parent);free(full);
        return error?stage_error(name,"filesystem_error",error):result;
    }
    if (!strcmp(name, "fs_stage_begin")) {
        char *path = stage_path(a[0]);
        if (!path) return stage_error(name, "invalid_path", errno);
        int cwd = open(".", O_RDONLY | O_DIRECTORY | O_CLOEXEC);
        int parent = cwd < 0 ? -1 : stage_directory(cwd, path);
        if (cwd >= 0) close(cwd);
        if (parent < 0) { int e = errno; free(path); return stage_error(name, "invalid_parent", e); }
        if (!stage_table_ensure(vm) || (!creation_slot && vm->filesystem_stages->count == STAGE_LIMIT)) {
            close(parent); free(path); return stage_error(name, "resource_limit", 0);
        }
        size_t slot = creation_slot ? creation_slot - 1 : vm->filesystem_stages->count++;
        struct Stage *stage = &vm->filesystem_stages->slots[slot];
        int created = -1;
        for (unsigned attempt = 0; attempt < 128; attempt++) {
            snprintf(stage->name, sizeof(stage->name), ".panack-stage-%ld-%zu-%u", (long)getpid(), slot, attempt);
            created = mkdirat(parent, stage->name, 0700);
            if (!created || errno != EEXIST) break;
        }
        if (created) { int e = errno; close(parent); free(path); return stage_error(name, "create_failed", e); }
        int directory = openat(parent, stage->name, O_RDONLY | O_DIRECTORY | O_NOFOLLOW | O_CLOEXEC);
        if (directory < 0) { int e = errno; unlinkat(parent, stage->name, AT_REMOVEDIR); close(parent); free(path); return stage_error(name, "open_failed", e); }
        stage->parent = parent; stage->directory = directory; stage->parent_path = path; stage->live = true;
        return host_variant("Ok", value_size(slot + 1));
    }
    size_t handle;
    if (a[0]->kind != V_NAT || !pn_big_fits_size(&a[0]->as.integer, &handle) || !handle ||
        !vm->filesystem_stages || handle > vm->filesystem_stages->count)
        return stage_error(name, "invalid_handle", 0);
    struct Stage *stage = &vm->filesystem_stages->slots[handle - 1];
    if (!leased && atomic_load(&stage->busy)) return stage_error(name, "busy", 0);
    if (!stage->live || stage->consumed) return stage_error(name, "invalid_handle", 0);
    if (!strcmp(name, "fs_stage_close")) {
        int error = stage_release(stage);
        return error ? stage_error(name, "cleanup_failed", error) : stage_ok();
    }
    if ((!strcmp(name, "fs_stage_path") || !strcmp(name, "fs_stage_publish")) &&
        !stage_parent_matches(stage)) return stage_error(name, "parent_changed", 0);
    if (!strcmp(name, "fs_stage_path")) {
        size_t length = strlen(stage->parent_path) + strlen(stage->name) + 2;
        char *path = malloc(length);
        if (!path) return NULL;
        snprintf(path, length, "%s/%s", stage->parent_path, stage->name);
        Value *result = host_variant("Ok", value_data(V_PATH, (const uint8_t *)path, strlen(path)));
        free(path); return result;
    }
    char *path = stage_path(a[1]), *leaf = NULL;
    if (!path) return stage_error(name, "invalid_path", errno);
    if (!strcmp(name, "fs_stage_publish")) {
        if (strchr(path, '/') || !strcmp(path, ".") || !strcmp(path, "..") || a[2]->kind != V_BOOL) {
            free(path); return stage_error(name, "invalid_argument", 0);
        }
        struct stat source, held, target;
        if (fstat(stage->directory, &held) || fstatat(stage->parent, stage->name, &source, AT_SYMLINK_NOFOLLOW) ||
            held.st_dev != source.st_dev || held.st_ino != source.st_ino) {
            free(path); return stage_error(name, "stage_changed", 0);
        }
        int exists = fstatat(stage->parent, path, &target, AT_SYMLINK_NOFOLLOW);
        if ((exists && errno != ENOENT) || (!exists && (!S_ISDIR(target.st_mode) || !a[2]->as.boolean))) {
            free(path); return stage_error(name, "destination_conflict", errno);
        }
        Value *success = stage_ok();
        if (!success) { free(path); return NULL; }
        int result;
#ifdef __APPLE__
        result = renameatx_np(stage->parent, stage->name, stage->parent, path, exists ? RENAME_EXCL : RENAME_SWAP);
#elif defined(__linux__)
        result = (int)syscall(SYS_renameat2, stage->parent, stage->name, stage->parent, path, exists ? 1 : 2);
#else
        errno = ENOTSUP; result = -1;
#endif
        int error = errno; free(path);
        if (result) { release(success); return stage_error(name, "publication_failed", error); }
        stage->consumed = true;
        /* The exchange commits publication. Cleanup of the old generation is
         * separate; never report a publication failure after a successful swap. */
        if (exists) stage->name[0] = 0;
        else {
            int old = openat(stage->parent, stage->name, O_RDONLY | O_DIRECTORY | O_NOFOLLOW | O_CLOEXEC);
            struct stat old_info;
            int old_error = old < 0 ? errno : fstat(old, &old_info) ? errno :
                old_info.st_dev != target.st_dev || old_info.st_ino != target.st_ino ? ESTALE : 0;
            if (old_error) {
                if (old >= 0) close(old);
                stage_cleanup_warning(stage, old_error);
                stage->name[0] = 0; /* Never delete a substituted old generation. */
            } else {
                close(stage->directory);
                stage->directory = old;
            }
        }
        int cleanup_error = stage_release(stage);
        if (cleanup_error) stage_cleanup_warning(stage, cleanup_error);
        return success;
    }
    int parent = stage_parent(stage->directory, path, &leaf);
    if (parent < 0) { int e = errno; free(path); return stage_error(name, "invalid_parent", e); }
    int error = 0;
    if (!strcmp(name, "fs_stage_directory")) {
        if (mkdirat(parent, leaf, 0700)) error = errno;
    } else if (!strcmp(name, "fs_stage_symlink")) {
        char *target = stage_path(a[2]);
        if (!target) {
            error = EINVAL;
        } else {
            if (symlinkat(target, parent, leaf)) {
                error = errno;
            }
            free(target);
        }
    } else if (!strcmp(name, "fs_stage_write")) {
        size_t offset;
        if (a[2]->kind != V_BYTES || a[2]->as.bytes.length > CHUNK_LIMIT || a[3]->kind != V_NAT ||
            !pn_big_fits_size(&a[3]->as.integer, &offset) || offset > 256u * 1024u * 1024u) error = EINVAL;
        else {
            int flags = O_WRONLY | O_NOFOLLOW | O_CLOEXEC | O_NONBLOCK;
            if (!offset) flags |= O_CREAT | O_EXCL;
            int file = openat(parent, leaf, flags, 0600);
            if (file < 0) error = errno;
            else {
                struct stat info;
                if (fstat(file, &info)) error = errno;
                else if (!S_ISREG(info.st_mode) || info.st_nlink != 1 || (size_t)info.st_size != offset) error = EINVAL;
                size_t at = 0;
                while (!error && at < a[2]->as.bytes.length) {
                    ssize_t n = pwrite(file, a[2]->as.bytes.data + at, a[2]->as.bytes.length - at, (off_t)(offset + at));
                    if (n > 0) at += (size_t)n;
                    else if (n < 0 && errno == EINTR) continue;
                    else error = n < 0 ? errno : EIO;
                }
                if (close(file) && !error) error = errno;
            }
        }
    } else {
        error = EINVAL;
    }
    close(parent); free(path);
    return error ? stage_error(name, "filesystem_error", error) : stage_ok();
#endif
}

Value *filesystem_stage_call(VM *vm, const char *name, Value **arguments)
{
#ifndef __EMSCRIPTEN__
    if(!strncmp(name,"fs_stage_",9)&&(stage_schema(vm)||
        (vm->filesystem_stages&&vm->filesystem_stages->owner&&vm->filesystem_stages->owner->schema)))
        return stage_error(name,"invalid_handle",0);
#endif
    return stage_call(vm, name, arguments, false, 0);
}

/* Native resource adapter. Owner tokens outlive destroyed VMs while a value
 * still references them; an old value cannot match a newly allocated table. */
Value *filesystem_stage_resource_checked(VM *vm, const char *name, Value **arguments)
{
#ifdef __EMSCRIPTEN__
    (void)vm; (void)arguments;
    return stage_error(name, "unsupported", 0);
#else
    if(vm->filesystem_stages&&vm->filesystem_stages->owner&&
       (vm->filesystem_stages->owner->detached||vm->filesystem_stages->owner->schema!=stage_schema(vm)))
        return stage_error(name,"invalid_handle",0);
    if (!strcmp(name, "stage_create")) {
        size_t before=vm->filesystem_stages?vm->filesystem_stages->count:0;
        Value *result = stage_call(vm, "fs_stage_begin", arguments,false,0);
        if (!result || strcmp(result->as.named.name, "Ok")) {
            if(vm->filesystem_stages&&vm->filesystem_stages->count>before) {
                struct Stage *stage=&vm->filesystem_stages->slots[before];
                int error=stage_release(stage);if(error)stage_cleanup_warning(stage,error);
            }
            return result;
        }
        Value *number = result->as.named.values[0];
        size_t slot;
        if (!pn_big_fits_size(&number->as.integer, &slot)) { release(result); return NULL; }
        Value *resource = value_new(V_DIRECTORY_STAGE);
        if (!resource) {
            Value *cleanup_args[] = {number};
            release(stage_call(vm, "fs_stage_close", cleanup_args,false,0));
            release(result);
            return NULL;
        }
        resource->as.directory_stage.owner = vm->filesystem_stages->owner;
        resource->as.directory_stage.slot = slot;
        resource->as.directory_stage.owner->references++;
        result->as.named.values[0] = resource;
        release(number);
        return result;
    }
    const char *operation = NULL;
    const char *names[] = {"stage_path", "stage_directory", "stage_write", "stage_symlink", "stage_publish", "stage_discard"};
    const char *legacy[] = {"fs_stage_path", "fs_stage_directory", "fs_stage_write", "fs_stage_symlink", "fs_stage_publish", "fs_stage_close"};
    const size_t arities[] = {1, 2, 4, 3, 3, 1};
    size_t arity = 0;
    for (size_t i = 0; i < sizeof(names) / sizeof(*names); i++) {
        if (!strcmp(name, names[i])) { operation = legacy[i]; arity = arities[i]; break; }
    }
    if (!operation) { vm->error = "VM trap: unknown staging resource operation"; return NULL; }
    Value *resource = arguments[0];
    if (resource->kind != V_DIRECTORY_STAGE || !vm->filesystem_stages ||
        resource->as.directory_stage.owner != vm->filesystem_stages->owner ||
        (stage_schema(vm)?!filesystem_stage_value_contract(resource):value_schema(resource)!=NULL)) {
        return stage_error(name, "invalid_handle", 0);
    }
    Value *number = value_size(resource->as.directory_stage.slot);
    if (!number) return NULL;
    Value *adapted[4] = {number};
    for (size_t i = 1; i < arity; i++) adapted[i] = arguments[i];
    Value *result = stage_call(vm, operation, adapted,false,0);
    release(number);
    return result;
#endif
}

Value *filesystem_stage_resource_call(VM *vm,const char *name,Value **arguments)
{
    if(stage_schema(vm)&&!strcmp(name,"stage_create"))return stage_error(name,"invalid_handle",0);
    return filesystem_stage_resource_checked(vm,name,arguments);
}

VMSchemaStatus filesystem_stage_result(VM *vm,VMSchemaHandle *type,const Value *raw,Value **out)
{
    if(!out)return SCHEMA_INVALID;
    *out=NULL;
    if(!typed_host_resource_result_type(type,SCHEMA_DIRECTORY_STAGE))return SCHEMA_INVALID;
    if(!raw||value_schema(raw)||raw->kind!=V_VARIANT||raw->as.named.count!=1)return SCHEMA_INVALID;
    if(strcmp(raw->as.named.name,"Ok"))return typed_host_result(type,raw,out);
#ifdef __EMSCRIPTEN__
    (void)vm;return SCHEMA_INVALID;
#else
    Value *source=raw->as.named.values[0];
    struct VMFilesystemStages *table=vm->filesystem_stages;
    if(!source||value_schema(source)||source->kind!=V_DIRECTORY_STAGE||!table||!table->owner||
       source->as.directory_stage.owner!=table->owner||table->owner->detached||
       table->owner->schema!=stage_schema(vm)||vm_schema_handle_owner(type)!=stage_schema(vm))return SCHEMA_INVALID;
    size_t slot=source->as.directory_stage.slot;
    if(!slot||slot>table->count||!table->slots[slot-1].live||table->slots[slot-1].consumed||table->owner->contracts[slot-1])return SCHEMA_INVALID;
    VMSchemaHandle *contract=vm_schema_handle_argument(type,0);Value *handle=NULL;
    VMSchemaStatus status=vm_schema_host_create(contract,&handle);
    if(status!=SCHEMA_OK)return status;
    handle->as.directory_stage=source->as.directory_stage;
    atomic_fetch_add(&table->owner->references,1);
    if(!vm_schema_handle_retain(contract)){release(handle);return SCHEMA_LIMIT;}
    table->owner->contracts[slot-1]=contract;
    status=vm_schema_variant_create(type,0,&handle,1,out);
    release(handle);
    if(status!=SCHEMA_OK){table->owner->contracts[slot-1]=NULL;vm_schema_handle_release(contract);}
    return status;
#endif
}

void filesystem_stage_discard_created(VM *vm,Value *value)
{
#ifndef __EMSCRIPTEN__
    if(!value||value->kind!=V_DIRECTORY_STAGE||!vm->filesystem_stages||!vm->filesystem_stages->owner||
       value->as.directory_stage.owner!=vm->filesystem_stages->owner||
       vm->filesystem_stages->owner->schema!=stage_schema(vm))return;
    size_t slot=value->as.directory_stage.slot;
    if(!slot||slot>vm->filesystem_stages->count)return;
    struct Stage *stage=&vm->filesystem_stages->slots[slot-1];
    int error=stage_release(stage);if(error)stage_cleanup_warning(stage,error);
#else
    (void)vm;(void)value;
#endif
}

struct VMStageLease {
#ifndef __EMSCRIPTEN__
    struct VMFilesystemStages *table;
    size_t slot;
#endif
    bool reserved;
};

VMStageLease *filesystem_stage_acquire(VM *vm, Value *resource, Value **failure)
{
    *failure = NULL;
#ifdef __EMSCRIPTEN__
    (void)vm; (void)resource;
    *failure = stage_error("stage_acquire", "unsupported", 0);
    return NULL;
#else
    struct VMFilesystemStages *table = vm->filesystem_stages;
    if (!table || !table->owner || resource->kind != V_DIRECTORY_STAGE ||
        table->owner->detached||table->owner->schema!=stage_schema(vm)||
        (stage_schema(vm)?!filesystem_stage_value_contract(resource):value_schema(resource)!=NULL)||
        resource->as.directory_stage.owner != table->owner ||
        !resource->as.directory_stage.slot || resource->as.directory_stage.slot > table->count) {
        *failure = stage_error("stage_acquire", "invalid_handle", 0);
        return NULL;
    }
    size_t slot = resource->as.directory_stage.slot;
    struct Stage *stage = &table->slots[slot - 1];
    bool expected = false;
    if (!atomic_compare_exchange_strong(&stage->busy, &expected, true)) {
        *failure = stage_error("stage_acquire", "busy", 0);
        return NULL;
    }
    if (!stage->live || stage->consumed) {
        atomic_store(&stage->busy, false);
        *failure = stage_error("stage_acquire", "invalid_handle", 0);
        return NULL;
    }
    VMStageLease *lease = calloc(1, sizeof(*lease));
    if (!lease) { atomic_store(&stage->busy, false); return NULL; }
    atomic_fetch_add(&table->references, 1);
    lease->table = table;
    lease->slot = slot;
    lease->reserved = true;
    return lease;
#endif
}

Value *filesystem_stage_leased_call(VMStageLease *lease, const char *name, Value **arguments)
{
#ifdef __EMSCRIPTEN__
    (void)lease; (void)arguments;
    return stage_error(name, "unsupported", 0);
#else
    size_t arity;
    if (!strcmp(name, "fs_stage_path") || !strcmp(name, "fs_stage_close")) arity = 1;
    else if (!strcmp(name, "fs_stage_directory")) arity = 2;
    else if (!strcmp(name, "fs_stage_symlink") || !strcmp(name, "fs_stage_publish")) arity = 3;
    else if (!strcmp(name, "fs_stage_write")) arity = 4;
    else return stage_error(name, "invalid_argument", 0);
    VM isolated = {.filesystem_stages = lease->table};
    Value *number = value_size(lease->slot);
    if (!number) return NULL;
    Value *adapted[4] = {number};
    for (size_t i = 1; i < arity; i++) adapted[i] = arguments[i - 1];
    Value *result = stage_call(&isolated, name, adapted, true, 0);
    release(number);
    return result;
#endif
}

void filesystem_stage_lease_release(VMStageLease *lease)
{
    if (!lease) return;
#ifndef __EMSCRIPTEN__
    atomic_store(&lease->table->slots[lease->slot - 1].busy, false);
    stage_table_release(lease->table);
#endif
    free(lease);
}

VMStageLease *filesystem_stage_reserve(VM *vm, Value **failure)
{
    *failure = NULL;
#ifdef __EMSCRIPTEN__
    (void)vm;
    *failure = stage_error("stage_create", "unsupported", 0);
    return NULL;
#else
    if(vm->filesystem_stages&&vm->filesystem_stages->owner&&
       (vm->filesystem_stages->owner->detached||vm->filesystem_stages->owner->schema!=stage_schema(vm))) {
        *failure=stage_error("stage_create","invalid_handle",0);return NULL;
    }
    if (!stage_table_ensure(vm)) {
        *failure = stage_error("stage_create", "resource_limit", 0);
        return NULL;
    }
    struct VMFilesystemStages *table = vm->filesystem_stages;
    if (table->count == STAGE_LIMIT) {
        *failure = stage_error("stage_create", "resource_limit", 0);
        return NULL;
    }
    VMStageLease *lease = calloc(1, sizeof(*lease));
    if (!lease) return NULL;
    lease->table = table;
    lease->slot = ++table->count;
    atomic_store(&table->slots[lease->slot - 1].busy, true);
    atomic_fetch_add(&table->references, 1);
    return lease;
#endif
}

Value *filesystem_stage_leased_create(VMStageLease *lease, Value **arguments)
{
#ifdef __EMSCRIPTEN__
    (void)lease; (void)arguments;
    return stage_error("stage_create", "unsupported", 0);
#else
    VM isolated = {.filesystem_stages = lease->table};
    /* Allocate the opaque value before creating the filesystem object. */
    Value *resource = value_new(V_DIRECTORY_STAGE);
    if (!resource) return NULL;
    Value *result = stage_call(&isolated, "fs_stage_begin", arguments, true, lease->slot);
    if (!result || strcmp(result->as.named.name, "Ok")) {
        release(resource);
        /* Result allocation may fail after creation; do not strand it. */
        struct Stage *stage = &lease->table->slots[lease->slot - 1];
        int error = stage_release(stage);
        if (error) stage_cleanup_warning(stage, error);
        return result;
    }
    resource->as.directory_stage.owner = lease->table->owner;
    resource->as.directory_stage.slot = lease->slot;
    atomic_fetch_add(&lease->table->owner->references, 1);
    release(result->as.named.values[0]);
    result->as.named.values[0] = resource;
    return result;
#endif
}

void filesystem_stage_cancel_created(VMStageLease *lease)
{
#ifndef __EMSCRIPTEN__
    struct Stage *stage = &lease->table->slots[lease->slot - 1];
    int error = stage_release(stage);
    if (error) { stage_cleanup_warning(stage, error); atomic_store(&lease->table->cleanup_failed,true); }
#else
    (void)lease;
#endif
}

void filesystem_stage_drain_cleanup(void)
{
#ifndef __EMSCRIPTEN__
    pthread_mutex_lock(&cleanup_mutex);
    while (atomic_load(&pending_cleanup)) pthread_cond_wait(&cleanup_ready, &cleanup_mutex);
    pthread_mutex_unlock(&cleanup_mutex);
#endif
}
