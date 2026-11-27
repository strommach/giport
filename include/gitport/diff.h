#ifndef GITPORT_DIFF_H
#define GITPORT_DIFF_H

#include "common.h"
#include "object.h"
#include "repo.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum gp_diff_delta_type_t {
    GP_DELTA_ADDED    = 1,
    GP_DELTA_DELETED  = 2,
    GP_DELTA_MODIFIED = 3
} gp_diff_delta_type_t;

typedef enum gp_diff_line_origin_t {
    GP_DIFF_LINE_CONTEXT  = ' ',
    GP_DIFF_LINE_ADDITION = '+',
    GP_DIFF_LINE_DELETION = '-'
} gp_diff_line_origin_t;

typedef struct gp_diff_line {
    gp_diff_line_origin_t origin;
    size_t                old_lineno; /* 1-based, 0 for additions */
    size_t                new_lineno; /* 1-based, 0 for deletions */
    char                 *text;       /* Line text without trailing '\n' */
    size_t                len;
} gp_diff_line;

typedef struct gp_diff_file {
    char                *path;
    gp_diff_delta_type_t type;
    gp_oid               old_oid;
    gp_oid               new_oid;
    uint32_t             old_mode;
    uint32_t             new_mode;
    bool                 is_binary;
    gp_diff_line        *lines;
    size_t               line_count;
} gp_diff_file;

typedef struct gp_diff {
    gp_diff_file *files;
    size_t        count;
    size_t        cap;
} gp_diff;

/**
 * Compute a line-level Myers diff between two text buffers.
 * Free result with gp_diff_lines_free().
 */
GP_API gp_error_t gp_diff_buffers(
    const char    *old_text,
    size_t         old_len,
    const char    *new_text,
    size_t         new_len,
    gp_diff_line **out_lines,
    size_t        *out_count
);

/**
 * Diff two tree objects (either OID may be NULL to represent an empty tree).
 */
GP_API gp_error_t gp_diff_trees(
    const gp_repo *repo,
    const gp_oid  *old_tree_oid,
    const gp_oid  *new_tree_oid,
    gp_diff       *out_diff
);

/**
 * Diff HEAD tree against the staging index (staged changes, like `git diff --cached`).
 */
GP_API gp_error_t gp_diff_head_to_index(const gp_repo *repo, gp_diff *out_diff);

/**
 * Diff the staging index against the working tree (unstaged changes, like `git diff`).
 */
GP_API gp_error_t gp_diff_index_to_workdir(const gp_repo *repo, gp_diff *out_diff);

/**
 * Format a gp_diff into standard unified diff text.
 * Caller must free `*out_text` with free().
 */
GP_API gp_error_t gp_diff_format_unified(
    const gp_diff *diff,
    size_t         context_lines,
    char         **out_text
);

GP_API void gp_diff_lines_free(gp_diff_line *lines, size_t count);
GP_API void gp_diff_free(gp_diff *diff);

#ifdef __cplusplus
}
#endif

#endif /* GITPORT_DIFF_H */
