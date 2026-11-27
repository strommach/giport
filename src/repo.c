#include "internal/repo_internal.h"
#include "internal/buf.h"
#include "internal/platform.h"

#include <stdlib.h>
#include <string.h>

static char *gp_repo_strdup(const char *s) {
    size_t n;
    char *copy;
    if (!s) return NULL;
    n = strlen(s);
    copy = (char *)malloc(n + 1);
    if (!copy) return NULL;
    memcpy(copy, s, n + 1);
    return copy;
}

static bool gp_is_valid_git_dir(const char *dir) {
    gp_buf head = GP_BUF_INIT;
    gp_buf objs = GP_BUF_INIT;
    gp_buf refs = GP_BUF_INIT;
    bool ok = false;

    if (gp_path_join(&head, dir, "HEAD") == GP_OK &&
        gp_path_join(&objs, dir, "objects") == GP_OK &&
        gp_path_join(&refs, dir, "refs") == GP_OK) {
        ok = gp_fs_is_file(head.data) &&
             gp_fs_is_dir(objs.data) &&
             gp_fs_is_dir(refs.data);
    }

    gp_buf_free(&head);
    gp_buf_free(&objs);
    gp_buf_free(&refs);
    return ok;
}

static gp_error_t gp_repo_alloc(gp_repo **out, const char *git_dir, const char *workdir, bool is_bare) {
    gp_repo *r;
    gp_buf norm_git = GP_BUF_INIT;
    gp_buf norm_work = GP_BUF_INIT;
    gp_buf objs = GP_BUF_INIT;
    gp_error_t err;

    r = (gp_repo *)calloc(1, sizeof(gp_repo));
    if (!r) return gp_set_error(GP_ERR_NOMEM, "out of memory allocating gp_repo");

    err = gp_path_normalize(&norm_git, git_dir);
    if (err != GP_OK) goto fail;

    err = gp_path_join(&objs, norm_git.data, "objects");
    if (err != GP_OK) goto fail;

    r->git_dir = gp_repo_strdup(norm_git.data);
    r->objects_dir = gp_repo_strdup(objs.data);
    r->is_bare = is_bare;

    if (!is_bare && workdir) {
        err = gp_path_normalize(&norm_work, workdir);
        if (err != GP_OK) goto fail;
        r->workdir = gp_repo_strdup(norm_work.data);
        if (!r->workdir) {
            err = gp_set_error(GP_ERR_NOMEM, "out of memory copying workdir");
            goto fail;
        }
    }

    if (!r->git_dir || !r->objects_dir) {
        err = gp_set_error(GP_ERR_NOMEM, "out of memory copying repo paths");
        goto fail;
    }

    gp_buf_free(&norm_git);
    gp_buf_free(&norm_work);
    gp_buf_free(&objs);
    *out = r;
    return GP_OK;

fail:
    gp_buf_free(&norm_git);
    gp_buf_free(&norm_work);
    gp_buf_free(&objs);
    gp_repo_free(r);
    return err;
}

GP_API gp_error_t gp_repo_init(gp_repo **out, const char *path, bool bare) {
    gp_buf git_dir = GP_BUF_INIT;
    gp_buf sub = GP_BUF_INIT;
    gp_buf cfg_path = GP_BUF_INIT;
    gp_buf head_path = GP_BUF_INIT;
    gp_config cfg;
    gp_error_t err;

    if (!out || !path || path[0] == '\0') {
        return gp_set_error(GP_ERR_INVALID_ARG, "invalid repo_init arguments");
    }
    *out = NULL;
    gp_config_init(&cfg);

    if (bare) {
        err = gp_path_normalize(&git_dir, path);
    } else {
        err = gp_path_join(&git_dir, path, ".git");
    }
    if (err != GP_OK) goto cleanup;

    /* Create standard .git directory tree */
    err = gp_fs_mkdir_p(git_dir.data);
    if (err != GP_OK) goto cleanup;

    err = gp_path_join(&sub, git_dir.data, "objects/info");
    if (err != GP_OK) goto cleanup;
    err = gp_fs_mkdir_p(sub.data);
    if (err != GP_OK) goto cleanup;

    err = gp_path_join(&sub, git_dir.data, "objects/pack");
    if (err != GP_OK) goto cleanup;
    err = gp_fs_mkdir_p(sub.data);
    if (err != GP_OK) goto cleanup;

    err = gp_path_join(&sub, git_dir.data, "refs/heads");
    if (err != GP_OK) goto cleanup;
    err = gp_fs_mkdir_p(sub.data);
    if (err != GP_OK) goto cleanup;

    err = gp_path_join(&sub, git_dir.data, "refs/tags");
    if (err != GP_OK) goto cleanup;
    err = gp_fs_mkdir_p(sub.data);
    if (err != GP_OK) goto cleanup;

    /* Write HEAD if not already present (re-init safe) */
    err = gp_path_join(&head_path, git_dir.data, "HEAD");
    if (err != GP_OK) goto cleanup;
    if (!gp_fs_exists(head_path.data)) {
        const char *head_content = "ref: refs/heads/main\n";
        err = gp_fs_write_file(head_path.data, head_content, strlen(head_content), 0644);
        if (err != GP_OK) goto cleanup;
    }

    /* Write default config if not already present */
    err = gp_path_join(&cfg_path, git_dir.data, "config");
    if (err != GP_OK) goto cleanup;
    if (!gp_fs_exists(cfg_path.data)) {
        err = gp_config_set(&cfg, "core", NULL, "repositoryformatversion", "0");
        if (err != GP_OK) goto cleanup;
        err = gp_config_set(&cfg, "core", NULL, "filemode", "true");
        if (err != GP_OK) goto cleanup;
        err = gp_config_set(&cfg, "core", NULL, "bare", bare ? "true" : "false");
        if (err != GP_OK) goto cleanup;
        if (!bare) {
            err = gp_config_set(&cfg, "core", NULL, "logallrefupdates", "true");
            if (err != GP_OK) goto cleanup;
        }
        err = gp_config_save(cfg_path.data, &cfg);
        if (err != GP_OK) goto cleanup;
    }

    err = gp_repo_alloc(out, git_dir.data, bare ? NULL : path, bare);

cleanup:
    gp_config_free(&cfg);
    gp_buf_free(&git_dir);
    gp_buf_free(&sub);
    gp_buf_free(&cfg_path);
    gp_buf_free(&head_path);
    return err;
}

/* Resolve a `.git` gitfile containing `gitdir: <path>` */
static gp_error_t gp_resolve_gitfile(const char *gitfile_path, const char *parent_dir, gp_buf *out_git_dir) {
    gp_buf content = GP_BUF_INIT;
    gp_error_t err;
    const char *p;
    size_t len;

    err = gp_fs_read_file(gitfile_path, &content);
    if (err != GP_OK) {
        gp_buf_free(&content);
        return err;
    }

    if (content.len < 8 || memcmp(content.data, "gitdir:", 7) != 0) {
        gp_buf_free(&content);
        return gp_set_error(GP_ERR_CORRUPT, "invalid gitfile format: %s", gitfile_path);
    }

    p = content.data + 7;
    while (*p == ' ' || *p == '\t') p++;
    len = strlen(p);
    while (len > 0 && (p[len - 1] == '\n' || p[len - 1] == '\r' || p[len - 1] == ' ')) {
        len--;
    }

    if (len == 0) {
        gp_buf_free(&content);
        return gp_set_error(GP_ERR_CORRUPT, "empty gitdir in gitfile: %s", gitfile_path);
    }

    {
        gp_buf target = GP_BUF_INIT;
        err = gp_buf_put(&target, p, len);
        gp_buf_free(&content);
        if (err != GP_OK) {
            gp_buf_free(&target);
            return err;
        }

        if (target.data[0] == '/' || target.data[0] == '\\' ||
            (target.len > 2 && target.data[1] == ':')) {
            err = gp_path_normalize(out_git_dir, target.data);
        } else {
            gp_buf joined = GP_BUF_INIT;
            err = gp_path_join(&joined, parent_dir, target.data);
            if (err == GP_OK) {
                err = gp_path_normalize(out_git_dir, joined.data);
            }
            gp_buf_free(&joined);
        }
        gp_buf_free(&target);
    }

    return err;
}

GP_API gp_error_t gp_repo_open(gp_repo **out, const char *path) {
    gp_buf dot_git = GP_BUF_INIT;
    gp_buf resolved_git = GP_BUF_INIT;
    gp_buf parent = GP_BUF_INIT;
    gp_error_t err;

    if (!out || !path || path[0] == '\0') {
        return gp_set_error(GP_ERR_INVALID_ARG, "invalid repo_open arguments");
    }
    *out = NULL;

    /* Case 1: `path/.git` exists (directory or gitfile) */
    err = gp_path_join(&dot_git, path, ".git");
    if (err != GP_OK) goto cleanup;

    if (gp_fs_is_dir(dot_git.data) && gp_is_valid_git_dir(dot_git.data)) {
        err = gp_repo_alloc(out, dot_git.data, path, false);
        goto cleanup;
    }

    if (gp_fs_is_file(dot_git.data)) {
        err = gp_resolve_gitfile(dot_git.data, path, &resolved_git);
        if (err != GP_OK) goto cleanup;
        if (!gp_is_valid_git_dir(resolved_git.data)) {
            err = gp_set_error(GP_ERR_NOT_A_REPO, "gitfile target is not a valid git dir: %s", resolved_git.data);
            goto cleanup;
        }
        err = gp_repo_alloc(out, resolved_git.data, path, false);
        goto cleanup;
    }

    /* Case 2: `path` itself is a valid git directory (bare or `.git`) */
    if (gp_fs_is_dir(path) && gp_is_valid_git_dir(path)) {
        gp_config cfg;
        gp_buf cfg_path = GP_BUF_INIT;
        bool is_bare = true;

        gp_config_init(&cfg);
        if (gp_path_join(&cfg_path, path, "config") == GP_OK &&
            gp_config_load(cfg_path.data, &cfg) == GP_OK) {
            is_bare = gp_config_get_bool(&cfg, "core", NULL, "bare", true);
        }
        gp_config_free(&cfg);
        gp_buf_free(&cfg_path);

        if (!is_bare && strcmp(gp_path_basename(path), ".git") == 0) {
            err = gp_path_dirname(&parent, path);
            if (err != GP_OK) goto cleanup;
            err = gp_repo_alloc(out, path, parent.data, false);
        } else {
            err = gp_repo_alloc(out, path, NULL, true);
        }
        goto cleanup;
    }

    err = gp_set_error(GP_ERR_NOT_A_REPO, "not a git repository: %s", path);

cleanup:
    gp_buf_free(&dot_git);
    gp_buf_free(&resolved_git);
    gp_buf_free(&parent);
    return err;
}

GP_API gp_error_t gp_repo_discover(gp_repo **out, const char *start_path) {
    gp_buf cur = GP_BUF_INIT;
    gp_buf next = GP_BUF_INIT;
    gp_error_t err;

    if (!out) {
        return gp_set_error(GP_ERR_INVALID_ARG, "out is NULL");
    }
    *out = NULL;

    if (start_path && start_path[0] != '\0') {
        if (start_path[0] == '/' || start_path[0] == '\\' ||
            (strlen(start_path) > 2 && start_path[1] == ':')) {
            err = gp_path_normalize(&cur, start_path);
        } else {
            gp_buf cwd = GP_BUF_INIT;
            gp_buf joined = GP_BUF_INIT;
            err = gp_fs_getcwd(&cwd);
            if (err == GP_OK) err = gp_path_join(&joined, cwd.data, start_path);
            if (err == GP_OK) err = gp_path_normalize(&cur, joined.data);
            gp_buf_free(&cwd);
            gp_buf_free(&joined);
        }
    } else {
        err = gp_fs_getcwd(&cur);
    }
    if (err != GP_OK) goto cleanup;

    /* If start_path is a file, start from its parent directory */
    if (gp_fs_is_file(cur.data)) {
        err = gp_path_dirname(&next, cur.data);
        if (err != GP_OK) goto cleanup;
        gp_buf_clear(&cur);
        err = gp_buf_puts(&cur, next.data);
        if (err != GP_OK) goto cleanup;
    }

    for (;;) {
        if (gp_repo_open(out, cur.data) == GP_OK) {
            err = GP_OK;
            goto cleanup;
        }
        err = gp_path_dirname(&next, cur.data);
        if (err != GP_OK) goto cleanup;
        if (strcmp(next.data, cur.data) == 0) {
            err = gp_set_error(GP_ERR_NOT_A_REPO, "no git repository found in parent directories");
            goto cleanup;
        }
        gp_buf_clear(&cur);
        err = gp_buf_puts(&cur, next.data);
        if (err != GP_OK) goto cleanup;
    }

cleanup:
    gp_buf_free(&cur);
    gp_buf_free(&next);
    return err;
}

GP_API void gp_repo_free(gp_repo *repo) {
    if (!repo) return;
    free(repo->git_dir);
    free(repo->workdir);
    free(repo->objects_dir);
    free(repo);
}

GP_API const char *gp_repo_git_dir(const gp_repo *repo) {
    return repo ? repo->git_dir : NULL;
}

GP_API const char *gp_repo_workdir(const gp_repo *repo) {
    return repo ? repo->workdir : NULL;
}

GP_API const char *gp_repo_objects_dir(const gp_repo *repo) {
    return repo ? repo->objects_dir : NULL;
}

GP_API bool gp_repo_is_bare(const gp_repo *repo) {
    return repo ? repo->is_bare : false;
}

GP_API gp_error_t gp_repo_load_config(const gp_repo *repo, gp_config *out_cfg) {
    gp_buf path = GP_BUF_INIT;
    gp_error_t err;
    if (!repo || !out_cfg) {
        return gp_set_error(GP_ERR_INVALID_ARG, "invalid repo_load_config arguments");
    }
    err = gp_path_join(&path, repo->git_dir, "config");
    if (err != GP_OK) {
        gp_buf_free(&path);
        return err;
    }
    err = gp_config_load(path.data, out_cfg);
    gp_buf_free(&path);
    return err;
}

GP_API gp_error_t gp_repo_save_config(const gp_repo *repo, const gp_config *cfg) {
    gp_buf path = GP_BUF_INIT;
    gp_error_t err;
    if (!repo || !cfg) {
        return gp_set_error(GP_ERR_INVALID_ARG, "invalid repo_save_config arguments");
    }
    err = gp_path_join(&path, repo->git_dir, "config");
    if (err != GP_OK) {
        gp_buf_free(&path);
        return err;
    }
    err = gp_config_save(path.data, cfg);
    gp_buf_free(&path);
    return err;
}
