#if !defined(_WIN32) && !defined(_POSIX_C_SOURCE) && !defined(__APPLE__)
#  define _POSIX_C_SOURCE 200809L
#endif

#include "internal/platform.h"

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#ifdef _WIN32
#  ifndef WIN32_LEAN_AND_MEAN
#    define WIN32_LEAN_AND_MEAN
#  endif
#  include <windows.h>
#  include <direct.h>
#  include <sys/stat.h>
#else
#  include <dirent.h>
#  include <fcntl.h>
#  include <sys/stat.h>
#  include <sys/types.h>
#  include <unistd.h>
#endif

GP_INTERNAL int64_t gp_time_now_utc(void) {
    return (int64_t)time(NULL);
}

GP_INTERNAL gp_error_t gp_fs_stat(const char *path, gp_stat_info *out) {
    if (!path || !out) {
        return gp_set_error(GP_ERR_INVALID_ARG, "invalid stat arguments");
    }
    memset(out, 0, sizeof(*out));

#ifdef _WIN32
    struct _stat64 st;
    if (_stat64(path, &st) != 0) {
        if (errno == ENOENT) {
            return gp_set_error(GP_ERR_NOT_FOUND, "path not found: %s", path);
        }
        return gp_set_error(GP_ERR_IO, "stat failed for %s: %s", path, strerror(errno));
    }
    out->size = (uint64_t)st.st_size;
    out->ctime_sec = (int64_t)st.st_ctime;
    out->mtime_sec = (int64_t)st.st_mtime;
    out->dev = (uint32_t)st.st_dev;
    out->ino = (uint32_t)st.st_ino;
    out->mode = (uint32_t)st.st_mode;
    out->is_dir = (st.st_mode & _S_IFDIR) != 0;
    out->is_file = (st.st_mode & _S_IFREG) != 0;
    out->is_symlink = false;
    out->is_exec = false;
    return GP_OK;
#else
    struct stat st;
    if (lstat(path, &st) != 0) {
        if (errno == ENOENT || errno == ENOTDIR) {
            return gp_set_error(GP_ERR_NOT_FOUND, "path not found: %s", path);
        }
        return gp_set_error(GP_ERR_IO, "lstat failed for %s: %s", path, strerror(errno));
    }
    out->size = (uint64_t)st.st_size;
    out->ctime_sec = (int64_t)st.st_ctime;
    out->mtime_sec = (int64_t)st.st_mtime;
#  if defined(__APPLE__)
    out->ctime_nsec = (uint32_t)st.st_ctimespec.tv_nsec;
    out->mtime_nsec = (uint32_t)st.st_mtimespec.tv_nsec;
#  elif defined(_POSIX_C_SOURCE) && _POSIX_C_SOURCE >= 200809L
    out->ctime_nsec = (uint32_t)st.st_ctim.tv_nsec;
    out->mtime_nsec = (uint32_t)st.st_mtim.tv_nsec;
#  endif
    out->dev = (uint32_t)st.st_dev;
    out->ino = (uint32_t)st.st_ino;
    out->uid = (uint32_t)st.st_uid;
    out->gid = (uint32_t)st.st_gid;
    out->mode = (uint32_t)st.st_mode;
    out->is_dir = S_ISDIR(st.st_mode) != 0;
    out->is_file = S_ISREG(st.st_mode) != 0;
    out->is_symlink = S_ISLNK(st.st_mode) != 0;
    out->is_exec = out->is_file && ((st.st_mode & 0111) != 0);
    return GP_OK;
#endif
}

GP_INTERNAL bool gp_fs_exists(const char *path) {
    gp_stat_info info;
    return gp_fs_stat(path, &info) == GP_OK;
}

GP_INTERNAL bool gp_fs_is_dir(const char *path) {
    gp_stat_info info;
    return gp_fs_stat(path, &info) == GP_OK && info.is_dir;
}

GP_INTERNAL bool gp_fs_is_file(const char *path) {
    gp_stat_info info;
    return gp_fs_stat(path, &info) == GP_OK && info.is_file;
}

static gp_error_t gp_mkdir_single(const char *path) {
#ifdef _WIN32
    if (_mkdir(path) != 0 && errno != EEXIST) {
        return gp_set_error(GP_ERR_IO, "mkdir failed for %s: %s", path, strerror(errno));
    }
#else
    if (mkdir(path, 0755) != 0 && errno != EEXIST) {
        return gp_set_error(GP_ERR_IO, "mkdir failed for %s: %s", path, strerror(errno));
    }
#endif
    return GP_OK;
}

GP_INTERNAL gp_error_t gp_fs_mkdir_p(const char *path) {
    gp_buf tmp = GP_BUF_INIT;
    gp_error_t err;
    size_t i;

    if (!path || path[0] == '\0') {
        return gp_set_error(GP_ERR_INVALID_ARG, "empty directory path");
    }

    if (gp_fs_is_dir(path)) {
        return GP_OK;
    }

    err = gp_buf_puts(&tmp, path);
    if (err != GP_OK) return err;

    /* Strip trailing separators */
    while (tmp.len > 1 && (tmp.data[tmp.len - 1] == '/' || tmp.data[tmp.len - 1] == '\\')) {
        tmp.data[--tmp.len] = '\0';
    }

    for (i = 1; i < tmp.len; i++) {
        if (tmp.data[i] == '/' || tmp.data[i] == '\\') {
            char saved = tmp.data[i];
            tmp.data[i] = '\0';
            if (tmp.len > 0 && !gp_fs_is_dir(tmp.data)) {
                err = gp_mkdir_single(tmp.data);
                if (err != GP_OK) {
                    gp_buf_free(&tmp);
                    return err;
                }
            }
            tmp.data[i] = saved;
        }
    }

    err = gp_mkdir_single(tmp.data);
    gp_buf_free(&tmp);
    return err;
}

GP_INTERNAL gp_error_t gp_fs_read_file(const char *path, gp_buf *out) {
    FILE *fp;
    unsigned char chunk[8192];
    size_t n;
    gp_error_t err;

    if (!path || !out) {
        return gp_set_error(GP_ERR_INVALID_ARG, "invalid read_file arguments");
    }

    gp_buf_clear(out);
    fp = fopen(path, "rb");
    if (!fp) {
        if (errno == ENOENT) {
            return gp_set_error(GP_ERR_NOT_FOUND, "file not found: %s", path);
        }
        return gp_set_error(GP_ERR_IO, "cannot open %s: %s", path, strerror(errno));
    }

    while ((n = fread(chunk, 1, sizeof(chunk), fp)) > 0) {
        err = gp_buf_put(out, chunk, n);
        if (err != GP_OK) {
            fclose(fp);
            return err;
        }
    }

    if (ferror(fp)) {
        fclose(fp);
        return gp_set_error(GP_ERR_IO, "read error on %s", path);
    }

    fclose(fp);
    if (!out->data) {
        err = gp_buf_put(out, "", 0);
        if (err != GP_OK) return err;
    }
    return GP_OK;
}

GP_INTERNAL gp_error_t gp_fs_write_file(const char *path, const void *data, size_t len, uint32_t mode) {
    FILE *fp;
    gp_buf dir = GP_BUF_INIT;
    gp_error_t err;

    if (!path || (len > 0 && !data)) {
        return gp_set_error(GP_ERR_INVALID_ARG, "invalid write_file arguments");
    }

    err = gp_path_dirname(&dir, path);
    if (err != GP_OK) {
        gp_buf_free(&dir);
        return err;
    }
    if (dir.len > 0 && strcmp(dir.data, ".") != 0) {
        err = gp_fs_mkdir_p(dir.data);
        if (err != GP_OK) {
            gp_buf_free(&dir);
            return err;
        }
    }
    gp_buf_free(&dir);

    fp = fopen(path, "wb");
    if (!fp) {
        return gp_set_error(GP_ERR_IO, "cannot open %s for writing: %s", path, strerror(errno));
    }

    if (len > 0 && fwrite(data, 1, len, fp) != len) {
        fclose(fp);
        return gp_set_error(GP_ERR_IO, "write error on %s", path);
    }

    if (fclose(fp) != 0) {
        return gp_set_error(GP_ERR_IO, "close error on %s: %s", path, strerror(errno));
    }

#ifndef _WIN32
    if (mode != 0) {
        chmod(path, (mode_t)(mode & 0777));
    }
#else
    GP_UNUSED(mode);
#endif
    return GP_OK;
}

GP_INTERNAL gp_error_t gp_fs_remove(const char *path) {
    if (!path) return gp_set_error(GP_ERR_INVALID_ARG, "path is NULL");
#ifdef _WIN32
    if (gp_fs_is_dir(path)) {
        if (_rmdir(path) != 0) {
            return gp_set_error(GP_ERR_IO, "rmdir failed for %s: %s", path, strerror(errno));
        }
        return GP_OK;
    }
#endif
    if (remove(path) != 0) {
        if (errno == ENOENT) {
            return gp_set_error(GP_ERR_NOT_FOUND, "cannot remove %s: not found", path);
        }
        return gp_set_error(GP_ERR_IO, "remove failed for %s: %s", path, strerror(errno));
    }
    return GP_OK;
}

static gp_error_t gp_rmdir_cb(const char *name, bool is_dir, void *payload) {
    const char *parent = (const char *)payload;
    gp_buf child = GP_BUF_INIT;
    gp_error_t err;

    err = gp_path_join(&child, parent, name);
    if (err != GP_OK) {
        gp_buf_free(&child);
        return err;
    }

    if (is_dir) {
        err = gp_fs_rmdir_recursive(child.data);
    } else {
        err = gp_fs_remove(child.data);
    }
    gp_buf_free(&child);
    return err;
}

GP_INTERNAL gp_error_t gp_fs_rmdir_recursive(const char *path) {
    gp_error_t err;
    if (!path) return gp_set_error(GP_ERR_INVALID_ARG, "path is NULL");
    if (!gp_fs_exists(path)) return GP_OK;

    if (!gp_fs_is_dir(path)) {
        return gp_fs_remove(path);
    }

    err = gp_fs_listdir(path, gp_rmdir_cb, (void *)path);
    if (err != GP_OK) return err;

#ifdef _WIN32
    if (_rmdir(path) != 0) {
        return gp_set_error(GP_ERR_IO, "rmdir failed for %s: %s", path, strerror(errno));
    }
#else
    if (rmdir(path) != 0) {
        return gp_set_error(GP_ERR_IO, "rmdir failed for %s: %s", path, strerror(errno));
    }
#endif
    return GP_OK;
}

GP_INTERNAL gp_error_t gp_fs_rename(const char *old_path, const char *new_path) {
    if (!old_path || !new_path) {
        return gp_set_error(GP_ERR_INVALID_ARG, "invalid rename arguments");
    }
#ifdef _WIN32
    if (!MoveFileExA(old_path, new_path, MOVEFILE_REPLACE_EXISTING)) {
        return gp_set_error(GP_ERR_IO, "MoveFileEx failed: %s -> %s", old_path, new_path);
    }
#else
    if (rename(old_path, new_path) != 0) {
        return gp_set_error(GP_ERR_IO, "rename failed (%s -> %s): %s", old_path, new_path, strerror(errno));
    }
#endif
    return GP_OK;
}

GP_INTERNAL gp_error_t gp_fs_listdir(const char *dir_path, gp_dir_cb cb, void *payload) {
    if (!dir_path || !cb) {
        return gp_set_error(GP_ERR_INVALID_ARG, "invalid listdir arguments");
    }

#ifdef _WIN32
    gp_buf pattern = GP_BUF_INIT;
    WIN32_FIND_DATAA ffd;
    HANDLE h;
    gp_error_t err = gp_path_join(&pattern, dir_path, "*");
    if (err != GP_OK) {
        gp_buf_free(&pattern);
        return err;
    }
    h = FindFirstFileA(pattern.data, &ffd);
    gp_buf_free(&pattern);
    if (h == INVALID_HANDLE_VALUE) {
        return gp_set_error(GP_ERR_IO, "FindFirstFile failed for %s", dir_path);
    }
    do {
        if (strcmp(ffd.cFileName, ".") == 0 || strcmp(ffd.cFileName, "..") == 0) {
            continue;
        }
        bool is_dir = (ffd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) != 0;
        err = cb(ffd.cFileName, is_dir, payload);
        if (err != GP_OK) {
            FindClose(h);
            return err;
        }
    } while (FindNextFileA(h, &ffd));
    FindClose(h);
    return GP_OK;
#else
    DIR *dir = opendir(dir_path);
    struct dirent *ent;
    gp_buf full = GP_BUF_INIT;
    gp_error_t err = GP_OK;

    if (!dir) {
        if (errno == ENOENT) {
            return gp_set_error(GP_ERR_NOT_FOUND, "directory not found: %s", dir_path);
        }
        return gp_set_error(GP_ERR_IO, "opendir failed for %s: %s", dir_path, strerror(errno));
    }

    while ((ent = readdir(dir)) != NULL) {
        gp_stat_info st;
        if (strcmp(ent->d_name, ".") == 0 || strcmp(ent->d_name, "..") == 0) {
            continue;
        }
        err = gp_path_join(&full, dir_path, ent->d_name);
        if (err != GP_OK) break;

        if (gp_fs_stat(full.data, &st) != GP_OK) {
            continue;
        }
        err = cb(ent->d_name, st.is_dir, payload);
        if (err != GP_OK) break;
    }

    gp_buf_free(&full);
    closedir(dir);
    return err;
#endif
}

GP_INTERNAL gp_error_t gp_fs_getcwd(gp_buf *out) {
    char tmp[4096];
    if (!out) return gp_set_error(GP_ERR_INVALID_ARG, "out is NULL");
    gp_buf_clear(out);
#ifdef _WIN32
    if (!_getcwd(tmp, sizeof(tmp))) {
        return gp_set_error(GP_ERR_IO, "getcwd failed: %s", strerror(errno));
    }
#else
    if (!getcwd(tmp, sizeof(tmp))) {
        return gp_set_error(GP_ERR_IO, "getcwd failed: %s", strerror(errno));
    }
#endif
    return gp_buf_puts(out, tmp);
}

/* --- Atomic Lockfile --- */

GP_INTERNAL gp_error_t gp_lockfile_acquire(gp_lockfile *lock, const char *target_path) {
    gp_buf dir = GP_BUF_INIT;
    gp_error_t err;

    if (!lock || !target_path) {
        return gp_set_error(GP_ERR_INVALID_ARG, "invalid lockfile arguments");
    }

    memset(lock, 0, sizeof(*lock));
    lock->fd = -1;

    err = gp_buf_puts(&lock->target_path, target_path);
    if (err != GP_OK) goto fail;
    err = gp_buf_printf(&lock->lock_path, "%s.lock", target_path);
    if (err != GP_OK) goto fail;

    err = gp_path_dirname(&dir, target_path);
    if (err != GP_OK) goto fail;
    if (dir.len > 0 && strcmp(dir.data, ".") != 0) {
        err = gp_fs_mkdir_p(dir.data);
        if (err != GP_OK) goto fail;
    }
    gp_buf_free(&dir);

#ifdef _WIN32
    {
        HANDLE h = CreateFileA(
            lock->lock_path.data,
            GENERIC_WRITE,
            0,
            NULL,
            CREATE_NEW,
            FILE_ATTRIBUTE_NORMAL,
            NULL
        );
        if (h == INVALID_HANDLE_VALUE) {
            DWORD e = GetLastError();
            err = (e == ERROR_FILE_EXISTS)
                ? gp_set_error(GP_ERR_LOCKED, "lockfile already exists: %s", lock->lock_path.data)
                : gp_set_error(GP_ERR_IO, "failed to create lockfile: %s", lock->lock_path.data);
            goto fail;
        }
        lock->win_handle = (void *)h;
    }
#else
    lock->fd = open(lock->lock_path.data, O_WRONLY | O_CREAT | O_EXCL, 0666);
    if (lock->fd < 0) {
        if (errno == EEXIST) {
            err = gp_set_error(GP_ERR_LOCKED, "lockfile already exists: %s", lock->lock_path.data);
        } else {
            err = gp_set_error(GP_ERR_IO, "cannot create lockfile %s: %s", lock->lock_path.data, strerror(errno));
        }
        goto fail;
    }
#endif

    lock->active = true;
    return GP_OK;

fail:
    gp_buf_free(&dir);
    gp_buf_free(&lock->target_path);
    gp_buf_free(&lock->lock_path);
    return err;
}

GP_INTERNAL gp_error_t gp_lockfile_write(gp_lockfile *lock, const void *data, size_t len) {
    if (!lock || !lock->active) {
        return gp_set_error(GP_ERR_INVALID_ARG, "lockfile is not active");
    }
    if (len == 0) return GP_OK;
    if (!data) return gp_set_error(GP_ERR_INVALID_ARG, "data is NULL");

#ifdef _WIN32
    {
        const uint8_t *p = (const uint8_t *)data;
        size_t remaining = len;
        while (remaining > 0) {
            DWORD chunk = (remaining > 0x7FFFFFFFu) ? 0x7FFFFFFFu : (DWORD)remaining;
            DWORD written = 0;
            if (!WriteFile((HANDLE)lock->win_handle, p, chunk, &written, NULL) || written != chunk) {
                return gp_set_error(GP_ERR_IO, "WriteFile failed on lockfile %s", lock->lock_path.data);
            }
            p += written;
            remaining -= written;
        }
    }
#else
    {
        const uint8_t *p = (const uint8_t *)data;
        size_t remaining = len;
        while (remaining > 0) {
            ssize_t n = write(lock->fd, p, remaining);
            if (n < 0) {
                if (errno == EINTR) continue;
                return gp_set_error(GP_ERR_IO, "write failed on lockfile %s: %s", lock->lock_path.data, strerror(errno));
            }
            p += (size_t)n;
            remaining -= (size_t)n;
        }
    }
#endif
    return GP_OK;
}

GP_INTERNAL gp_error_t gp_lockfile_commit(gp_lockfile *lock) {
    gp_error_t err;
    if (!lock || !lock->active) {
        return gp_set_error(GP_ERR_INVALID_ARG, "lockfile is not active");
    }

#ifdef _WIN32
    CloseHandle((HANDLE)lock->win_handle);
    lock->win_handle = NULL;
#else
    if (close(lock->fd) != 0) {
        lock->fd = -1;
        gp_lockfile_rollback(lock);
        return gp_set_error(GP_ERR_IO, "close failed on lockfile");
    }
    lock->fd = -1;
#endif

    err = gp_fs_rename(lock->lock_path.data, lock->target_path.data);
    if (err != GP_OK) {
        remove(lock->lock_path.data);
    }

    lock->active = false;
    gp_buf_free(&lock->target_path);
    gp_buf_free(&lock->lock_path);
    return err;
}

GP_INTERNAL void gp_lockfile_rollback(gp_lockfile *lock) {
    if (!lock) return;
#ifdef _WIN32
    if (lock->win_handle) {
        CloseHandle((HANDLE)lock->win_handle);
        lock->win_handle = NULL;
    }
#else
    if (lock->fd >= 0) {
        close(lock->fd);
        lock->fd = -1;
    }
#endif
    if (lock->active && lock->lock_path.data) {
        remove(lock->lock_path.data);
    }
    lock->active = false;
    gp_buf_free(&lock->target_path);
    gp_buf_free(&lock->lock_path);
}
