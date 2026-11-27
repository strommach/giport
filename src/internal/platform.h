#ifndef GITPORT_INTERNAL_PLATFORM_H
#define GITPORT_INTERNAL_PLATFORM_H

#include "internal/buf.h"
#include <stdint.h>
#include <stdbool.h>

typedef struct gp_stat_info {
    uint64_t size;
    int64_t  ctime_sec;
    uint32_t ctime_nsec;
    int64_t  mtime_sec;
    uint32_t mtime_nsec;
    uint32_t dev;
    uint32_t ino;
    uint32_t uid;
    uint32_t gid;
    uint32_t mode;
    bool     is_dir;
    bool     is_file;
    bool     is_symlink;
    bool     is_exec;
} gp_stat_info;

typedef gp_error_t (*gp_dir_cb)(const char *name, bool is_dir, void *payload);

typedef struct gp_lockfile {
    gp_buf target_path;
    gp_buf lock_path;
    int    fd;
    void  *win_handle;
    bool   active;
} gp_lockfile;

#define GP_LOCKFILE_INIT { GP_BUF_INIT, GP_BUF_INIT, -1, NULL, false }

GP_INTERNAL gp_error_t gp_fs_stat(const char *path, gp_stat_info *out);
GP_INTERNAL bool       gp_fs_exists(const char *path);
GP_INTERNAL bool       gp_fs_is_dir(const char *path);
GP_INTERNAL bool       gp_fs_is_file(const char *path);

GP_INTERNAL gp_error_t gp_fs_mkdir_p(const char *path);
GP_INTERNAL gp_error_t gp_fs_read_file(const char *path, gp_buf *out);
GP_INTERNAL gp_error_t gp_fs_write_file(const char *path, const void *data, size_t len, uint32_t mode);
GP_INTERNAL gp_error_t gp_fs_remove(const char *path);
GP_INTERNAL gp_error_t gp_fs_rmdir_recursive(const char *path);
GP_INTERNAL gp_error_t gp_fs_rename(const char *old_path, const char *new_path);
GP_INTERNAL gp_error_t gp_fs_listdir(const char *dir_path, gp_dir_cb cb, void *payload);
GP_INTERNAL gp_error_t gp_fs_getcwd(gp_buf *out);
GP_INTERNAL int64_t    gp_time_now_utc(void);

/* Atomic lockfile (.lock -> rename) */
GP_INTERNAL gp_error_t gp_lockfile_acquire(gp_lockfile *lock, const char *target_path);
GP_INTERNAL gp_error_t gp_lockfile_write(gp_lockfile *lock, const void *data, size_t len);
GP_INTERNAL gp_error_t gp_lockfile_commit(gp_lockfile *lock);
GP_INTERNAL void       gp_lockfile_rollback(gp_lockfile *lock);

#endif /* GITPORT_INTERNAL_PLATFORM_H */
