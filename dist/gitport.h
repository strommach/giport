/*
 * gitport.h - Portable zero-dependency C99 Git library (single-header edition)
 *
 * AUTO-GENERATED FILE - DO NOT EDIT DIRECTLY.
 * Regenerate with: python3 tools/amalgamate.py
 *
 * Usage:
 *   In ONE C/C++ translation unit:
 *     #define GITPORT_IMPLEMENTATION
 *     #include "gitport.h"
 *
 *   In all other translation units:
 *     #include "gitport.h"
 *
 *   Optional: #define GITPORT_STATIC before including to make all API symbols static.
 *
 * License: MIT (see LICENSE.txt)
 */

#ifndef GITPORT_SINGLE_HEADER_H
#define GITPORT_SINGLE_HEADER_H

/* --- BEGIN include/gitport/common.h --- */
#ifndef GITPORT_COMMON_H
#define GITPORT_COMMON_H

#include <stddef.h>
#include <stdint.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

#define GITPORT_VERSION_MAJOR 0
#define GITPORT_VERSION_MINOR 1
#define GITPORT_VERSION_PATCH 0
#define GITPORT_VERSION_STRING "0.1.0"

#ifndef GP_MAYBE_UNUSED
#  if defined(__GNUC__) || defined(__clang__)
#    define GP_MAYBE_UNUSED __attribute__((unused))
#  else
#    define GP_MAYBE_UNUSED
#  endif
#endif

#ifndef GP_API
#  if defined(GITPORT_STATIC)
#    define GP_API static GP_MAYBE_UNUSED
#  elif defined(_WIN32) && defined(GITPORT_SHARED)
#    ifdef GITPORT_BUILDING
#      define GP_API __declspec(dllexport)
#    else
#      define GP_API __declspec(dllimport)
#    endif
#  elif (defined(__GNUC__) || defined(__clang__)) && defined(GITPORT_SHARED)
#    define GP_API __attribute__((visibility("default")))
#  else
#    define GP_API extern
#  endif
#endif

/**
 * Error codes returned by gitport functions.
 * GP_OK (0) indicates success; all errors are negative.
 */
typedef enum gp_error_t {
    GP_OK              =  0,
    GP_ERR_GENERIC     = -1,
    GP_ERR_INVALID_ARG = -2,
    GP_ERR_NOMEM       = -3,
    GP_ERR_IO          = -4,
    GP_ERR_NOT_FOUND   = -5,
    GP_ERR_EXISTS      = -6,
    GP_ERR_NOT_A_REPO  = -7,
    GP_ERR_CORRUPT     = -8,
    GP_ERR_ZLIB        = -9,
    GP_ERR_LOCKED      = -10,
    GP_ERR_DIRTY       = -11,
    GP_ERR_CONFLICT    = -12,
    GP_ERR_AMBIGUOUS   = -13,
    GP_ERR_UNSUPPORTED = -14
} gp_error_t;

#define GP_OID_RAW_SIZE 20
#define GP_OID_HEX_SIZE 41 /* 40 hex chars + NUL */

/**
 * 20-byte SHA-1 Git Object ID.
 */
typedef struct gp_oid {
    uint8_t raw[GP_OID_RAW_SIZE];
} gp_oid;

/**
 * Parse a 40-character hexadecimal SHA-1 string into a gp_oid.
 */
GP_API gp_error_t gp_oid_from_hex(gp_oid *out, const char *hex);

/**
 * Format a gp_oid as a NUL-terminated 40-character lowercase hex string.
 * `out_hex` must be at least GP_OID_HEX_SIZE (41) bytes.
 */
GP_API void gp_oid_to_hex(const gp_oid *oid, char out_hex[GP_OID_HEX_SIZE]);

/**
 * Lexicographically compare two OIDs (memcmp semantics).
 */
GP_API int gp_oid_cmp(const gp_oid *a, const gp_oid *b);

/**
 * Return true if two OIDs are identical.
 */
GP_API bool gp_oid_equal(const gp_oid *a, const gp_oid *b);

/**
 * Return true if all 20 bytes of the OID are zero.
 */
GP_API bool gp_oid_is_zero(const gp_oid *oid);

/**
 * Return the gitport library version string (e.g. "0.1.0").
 */
GP_API const char *gp_version_string(void);

/**
 * Return a human-readable description of the most recent error,
 * or an empty string if no error is recorded.
 */
GP_API const char *gp_last_error(void);

/**
 * Clear the last recorded error message.
 */
GP_API void gp_clear_error(void);

/**
 * Return a short static name for an error code.
 */
GP_API const char *gp_error_name(gp_error_t err);

#ifdef __cplusplus
}
#endif

#endif /* GITPORT_COMMON_H */
/* --- END include/gitport/common.h --- */

/* --- BEGIN include/gitport/object.h --- */
#ifndef GITPORT_OBJECT_H
#define GITPORT_OBJECT_H


#ifdef __cplusplus
extern "C" {
#endif

/**
 * Git object types (numeric values match Git packfile type IDs).
 */
typedef enum gp_object_type_t {
    GP_OBJ_INVALID = 0,
    GP_OBJ_COMMIT  = 1,
    GP_OBJ_TREE    = 2,
    GP_OBJ_BLOB    = 3,
    GP_OBJ_TAG     = 4
} gp_object_type_t;

/**
 * Raw decompressed Git object payload (without the "<type> <size>\0" header).
 * `data` is heap-allocated and NUL-terminated at `data[size]` for convenience.
 */
typedef struct gp_raw_object {
    gp_object_type_t type;
    uint8_t         *data;
    size_t           size;
} gp_raw_object;

/**
 * Return the canonical Git type string ("commit", "tree", "blob", "tag"),
 * or "invalid" for unknown types.
 */
GP_API const char *gp_object_type_name(gp_object_type_t type);

/**
 * Parse a Git object type name into a gp_object_type_t.
 */
GP_API gp_object_type_t gp_object_type_from_name(const char *name);

/**
 * Compute the Git SHA-1 Object ID for a raw object without writing to disk.
 */
GP_API gp_error_t gp_odb_hash(
    gp_object_type_t type,
    const void      *data,
    size_t           size,
    gp_oid          *out_oid
);

/**
 * Check whether an object exists in the given `.git/objects` directory.
 */
GP_API bool gp_odb_exists(const char *objects_dir, const gp_oid *oid);

/**
 * Write a loose object to `<objects_dir>/xx/yyyy...` atomically.
 * If the object already exists on disk, succeeds without overwriting.
 */
GP_API gp_error_t gp_odb_write(
    const char      *objects_dir,
    gp_object_type_t type,
    const void      *data,
    size_t           size,
    gp_oid          *out_oid
);

/**
 * Read and inflate an object from `<objects_dir>`.
 * Caller must release `out` with gp_raw_object_free().
 */
GP_API gp_error_t gp_odb_read(
    const char    *objects_dir,
    const gp_oid  *oid,
    gp_raw_object *out
);

/**
 * Free resources owned by a gp_raw_object.
 */
GP_API void gp_raw_object_free(gp_raw_object *obj);

/* ============================================================================
 * Structured Git Objects: Signature, Tree, Commit, Tag
 * ============================================================================ */

/* Standard Git file modes */
#define GP_MODE_TREE    0040000u
#define GP_MODE_BLOB    0100644u
#define GP_MODE_EXEC    0100755u
#define GP_MODE_SYMLINK 0120000u
#define GP_MODE_GITLINK 0160000u

typedef struct gp_signature {
    char   *name;
    char   *email;
    int64_t time;              /* Unix timestamp (seconds since epoch, UTC) */
    int32_t tz_offset_minutes; /* Timezone offset in minutes (e.g. -360 for -0600) */
} gp_signature;

typedef struct gp_tree_entry {
    uint32_t mode;
    char    *name;
    gp_oid   oid;
} gp_tree_entry;

typedef struct gp_tree {
    gp_tree_entry *entries;
    size_t         count;
} gp_tree;

typedef struct gp_commit_obj {
    gp_oid       tree;
    gp_oid      *parents;
    size_t       parent_count;
    gp_signature author;
    gp_signature committer;
    char        *message;
} gp_commit_obj;

typedef struct gp_tag_obj {
    gp_oid           target;
    gp_object_type_t target_type;
    char            *name;
    gp_signature     tagger;
    bool             has_tagger;
    char            *message;
} gp_tag_obj;

/* Tree API */
GP_API gp_error_t gp_tree_parse(const void *data, size_t size, gp_tree *out);
GP_API gp_error_t gp_tree_serialize(const gp_tree *tree, uint8_t **out_data, size_t *out_size);
GP_API const gp_tree_entry *gp_tree_find(const gp_tree *tree, const char *name);
GP_API void gp_tree_free(gp_tree *tree);

/* Commit API */
GP_API gp_error_t gp_commit_parse(const void *data, size_t size, gp_commit_obj *out);
GP_API gp_error_t gp_commit_serialize(const gp_commit_obj *commit, uint8_t **out_data, size_t *out_size);
GP_API void gp_commit_free(gp_commit_obj *commit);

/* Tag API */
GP_API gp_error_t gp_tag_parse(const void *data, size_t size, gp_tag_obj *out);
GP_API gp_error_t gp_tag_serialize(const gp_tag_obj *tag, uint8_t **out_data, size_t *out_size);
GP_API void gp_tag_free(gp_tag_obj *tag);

/* Signature helper */
GP_API void gp_signature_free(gp_signature *sig);

#ifdef __cplusplus
}
#endif

#endif /* GITPORT_OBJECT_H */
/* --- END include/gitport/object.h --- */

/* --- BEGIN include/gitport/config.h --- */
#ifndef GITPORT_CONFIG_H
#define GITPORT_CONFIG_H


#ifdef __cplusplus
extern "C" {
#endif

typedef struct gp_config_entry {
    char *section;
    char *subsection; /* NULL if no subsection */
    char *key;
    char *value;
} gp_config_entry;

typedef struct gp_config {
    gp_config_entry *entries;
    size_t           count;
    size_t           cap;
} gp_config;

/**
 * Initialize an empty gp_config structure.
 */
GP_API void gp_config_init(gp_config *cfg);

/**
 * Free all memory owned by a gp_config.
 */
GP_API void gp_config_free(gp_config *cfg);

/**
 * Parse Git INI-style config text into `cfg`.
 */
GP_API gp_error_t gp_config_parse(const char *text, size_t len, gp_config *cfg);

/**
 * Load and parse a Git config file from disk.
 */
GP_API gp_error_t gp_config_load(const char *path, gp_config *cfg);

/**
 * Atomically save `cfg` to `path` in canonical Git INI format.
 */
GP_API gp_error_t gp_config_save(const char *path, const gp_config *cfg);

/**
 * Look up a config value (section and key are case-insensitive; subsection is case-sensitive).
 * Returns the last matching value, or NULL if not found.
 */
GP_API const char *gp_config_get(
    const gp_config *cfg,
    const char      *section,
    const char      *subsection,
    const char      *key
);

/**
 * Look up a boolean config value ("true"/"yes"/"on"/"1" vs "false"/"no"/"off"/"0").
 */
GP_API bool gp_config_get_bool(
    const gp_config *cfg,
    const char      *section,
    const char      *subsection,
    const char      *key,
    bool             default_val
);

/**
 * Set (or update) a config entry.
 */
GP_API gp_error_t gp_config_set(
    gp_config  *cfg,
    const char *section,
    const char *subsection,
    const char *key,
    const char *value
);

/**
 * Remove a config entry. Returns GP_OK if removed, GP_ERR_NOT_FOUND if absent.
 */
GP_API gp_error_t gp_config_unset(
    gp_config  *cfg,
    const char *section,
    const char *subsection,
    const char *key
);

#ifdef __cplusplus
}
#endif

#endif /* GITPORT_CONFIG_H */
/* --- END include/gitport/config.h --- */

/* --- BEGIN include/gitport/repo.h --- */
#ifndef GITPORT_REPO_H
#define GITPORT_REPO_H


#ifdef __cplusplus
extern "C" {
#endif

/**
 * Opaque Git repository handle.
 */
typedef struct gp_repo gp_repo;

/**
 * Initialize a new Git repository at `path`.
 * If `bare` is false, creates `<path>/.git/...`; otherwise creates a bare repository directly in `path`.
 * Default initial branch is `main`.
 */
GP_API gp_error_t gp_repo_init(gp_repo **out, const char *path, bool bare);

/**
 * Open an existing Git repository at `path` (either a working directory containing `.git`,
 * a `.git` directory directly, a gitfile `.git` pointing to a gitdir, or a bare repo).
 */
GP_API gp_error_t gp_repo_open(gp_repo **out, const char *path);

/**
 * Discover and open a Git repository by walking upward from `start_path`
 * (or the current working directory if `start_path` is NULL).
 */
GP_API gp_error_t gp_repo_discover(gp_repo **out, const char *start_path);

/**
 * Free a repository handle and all associated resources.
 */
GP_API void gp_repo_free(gp_repo *repo);

/**
 * Return the path to the `.git` directory (or repo root for bare repos).
 */
GP_API const char *gp_repo_git_dir(const gp_repo *repo);

/**
 * Return the working tree root directory, or NULL if the repository is bare.
 */
GP_API const char *gp_repo_workdir(const gp_repo *repo);

/**
 * Return the path to `<git_dir>/objects`.
 */
GP_API const char *gp_repo_objects_dir(const gp_repo *repo);

/**
 * Return true if the repository is bare.
 */
GP_API bool gp_repo_is_bare(const gp_repo *repo);

/**
 * Load (or reload) the repository's `.git/config` into `out_cfg`.
 */
GP_API gp_error_t gp_repo_load_config(const gp_repo *repo, gp_config *out_cfg);

/**
 * Save `cfg` back to the repository's `.git/config`.
 */
GP_API gp_error_t gp_repo_save_config(const gp_repo *repo, const gp_config *cfg);

#ifdef __cplusplus
}
#endif

#endif /* GITPORT_REPO_H */
/* --- END include/gitport/repo.h --- */

/* --- BEGIN include/gitport/ref.h --- */
#ifndef GITPORT_REF_H
#define GITPORT_REF_H


#ifdef __cplusplus
extern "C" {
#endif

typedef enum gp_ref_type_t {
    GP_REF_DIRECT   = 1,
    GP_REF_SYMBOLIC = 2
} gp_ref_type_t;

typedef struct gp_ref {
    char         *name;
    gp_ref_type_t type;
    gp_oid        oid;           /* Valid when type == GP_REF_DIRECT */
    char         *symref_target; /* Valid when type == GP_REF_SYMBOLIC */
} gp_ref;

/**
 * Look up a reference by full name (e.g. "HEAD", "refs/heads/main", "refs/tags/v1.0").
 * Checks loose refs first, then falls back to packed-refs.
 * Does not peel symbolic refs.
 */
GP_API gp_error_t gp_ref_lookup(const gp_repo *repo, const char *name, gp_ref *out);

/**
 * Resolve a reference name (following symbolic refs) to its target OID.
 */
GP_API gp_error_t gp_ref_resolve(const gp_repo *repo, const char *name, gp_oid *out_oid);

/**
 * Resolve a human-friendly revision specifier ("Do What I Mean"):
 * accepts full 40-hex OIDs, HEAD, full ref names, short branch/tag names,
 * and parent suffixes (~N, ^).
 */
GP_API gp_error_t gp_ref_dwim(const gp_repo *repo, const char *spec, gp_oid *out_oid);

/**
 * Atomically create or update a direct reference to `oid`.
 * If `reflog_msg` is non-NULL, appends an entry to `.git/logs/<name>`.
 */
GP_API gp_error_t gp_ref_write_direct(
    const gp_repo      *repo,
    const char         *name,
    const gp_oid       *oid,
    const char         *reflog_msg,
    const gp_signature *sig
);

/**
 * Atomically create or update a symbolic reference (e.g. HEAD -> refs/heads/main).
 */
GP_API gp_error_t gp_ref_write_symbolic(
    const gp_repo *repo,
    const char    *name,
    const char    *target
);

/**
 * Delete a reference (both loose and packed-refs if present).
 */
GP_API gp_error_t gp_ref_delete(const gp_repo *repo, const char *name);

/**
 * List all references matching `prefix` (e.g. "refs/heads/", "refs/tags/", or NULL/"refs/" for all).
 * Results are deduplicated and sorted alphabetically.
 * Free with gp_ref_list_free().
 */
GP_API gp_error_t gp_ref_list(
    const gp_repo *repo,
    const char    *prefix,
    char        ***out_names,
    size_t        *out_count
);

/**
 * Free a gp_ref struct.
 */
GP_API void gp_ref_free(gp_ref *ref);

/**
 * Free a reference name list returned by gp_ref_list().
 */
GP_API void gp_ref_list_free(char **names, size_t count);

#ifdef __cplusplus
}
#endif

#endif /* GITPORT_REF_H */
/* --- END include/gitport/ref.h --- */

/* --- BEGIN include/gitport/index.h --- */
#ifndef GITPORT_INDEX_H
#define GITPORT_INDEX_H


#ifdef __cplusplus
extern "C" {
#endif

typedef struct gp_index_entry {
    uint32_t ctime_sec;
    uint32_t ctime_nsec;
    uint32_t mtime_sec;
    uint32_t mtime_nsec;
    uint32_t dev;
    uint32_t ino;
    uint32_t mode;
    uint32_t uid;
    uint32_t gid;
    uint32_t file_size;
    gp_oid   oid;
    uint16_t flags; /* stage = (flags >> 12) & 3 */
    char    *path;
} gp_index_entry;

typedef struct gp_index {
    gp_index_entry *entries;
    size_t          count;
    size_t          cap;
} gp_index;

#define GP_INDEX_STAGE(entry) (((entry)->flags >> 12) & 3u)

GP_API void gp_index_init(gp_index *idx);
GP_API void gp_index_free(gp_index *idx);

/**
 * Read `.git/index` into `idx`. If `.git/index` does not exist yet (new repo),
 * initializes an empty index and returns GP_OK.
 */
GP_API gp_error_t gp_index_read(const gp_repo *repo, gp_index *idx);

/**
 * Atomically write `idx` to `.git/index` via `.git/index.lock` with SHA-1 checksum.
 */
GP_API gp_error_t gp_index_write(const gp_repo *repo, const gp_index *idx);

/**
 * Find an entry matching `path` and `stage` (0..3), or NULL if not found.
 */
GP_API const gp_index_entry *gp_index_find(const gp_index *idx, const char *path, uint8_t stage);

/**
 * Insert or replace an index entry (matched by path + stage), maintaining canonical sort order.
 */
GP_API gp_error_t gp_index_add_entry(gp_index *idx, const gp_index_entry *entry);

/**
 * Remove all stages matching `path` from the index.
 * Returns GP_OK if at least one entry was removed, GP_ERR_NOT_FOUND otherwise.
 */
GP_API gp_error_t gp_index_remove(gp_index *idx, const char *path);

/**
 * Return true if any entry in the index has a merge conflict stage (1, 2, or 3).
 */
GP_API bool gp_index_has_conflicts(const gp_index *idx);

/**
 * Recursively build and write Git tree objects from `idx` into `repo`'s ODB.
 * Fails with GP_ERR_CONFLICT if the index contains unresolved conflicts.
 */
GP_API gp_error_t gp_index_write_tree(const gp_repo *repo, const gp_index *idx, gp_oid *out_tree_oid);

/**
 * Clear `idx` and populate it from a Git tree object in `repo`'s ODB.
 */
GP_API gp_error_t gp_index_read_tree(const gp_repo *repo, const gp_oid *tree_oid, gp_index *idx);

#ifdef __cplusplus
}
#endif

#endif /* GITPORT_INDEX_H */
/* --- END include/gitport/index.h --- */

/* --- BEGIN include/gitport/status.h --- */
#ifndef GITPORT_STATUS_H
#define GITPORT_STATUS_H


#ifdef __cplusplus
extern "C" {
#endif

#define GP_STATUS_CURRENT        0u
#define GP_STATUS_INDEX_NEW      (1u << 0)
#define GP_STATUS_INDEX_MODIFIED (1u << 1)
#define GP_STATUS_INDEX_DELETED  (1u << 2)
#define GP_STATUS_WT_NEW         (1u << 3)
#define GP_STATUS_WT_MODIFIED    (1u << 4)
#define GP_STATUS_WT_DELETED     (1u << 5)
#define GP_STATUS_CONFLICTED     (1u << 6)
#define GP_STATUS_IGNORED        (1u << 7)

typedef struct gp_status_entry {
    char    *path;
    uint32_t flags;
} gp_status_entry;

typedef struct gp_status_list {
    gp_status_entry *entries;
    size_t           count;
    size_t           cap;
} gp_status_list;

/**
 * Inspect repository status (HEAD vs Index vs Working Tree).
 * If `include_ignored` is true, ignored untracked files are also reported with GP_STATUS_IGNORED.
 * Free `out_list` with gp_status_list_free().
 */
GP_API gp_error_t gp_status(const gp_repo *repo, bool include_ignored, gp_status_list *out_list);

/**
 * Look up the status bitmask for `path` in `list`, or GP_STATUS_CURRENT (0) if clean.
 */
GP_API uint32_t gp_status_find(const gp_status_list *list, const char *path);

/**
 * Free a gp_status_list.
 */
GP_API void gp_status_list_free(gp_status_list *list);

#ifdef __cplusplus
}
#endif

#endif /* GITPORT_STATUS_H */
/* --- END include/gitport/status.h --- */

/* --- BEGIN include/gitport/diff.h --- */
#ifndef GITPORT_DIFF_H
#define GITPORT_DIFF_H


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
/* --- END include/gitport/diff.h --- */

/* --- BEGIN include/gitport/ops.h --- */
#ifndef GITPORT_OPS_H
#define GITPORT_OPS_H


#ifdef __cplusplus
extern "C" {
#endif

/**
 * Stage a file or directory (recursively, respecting .gitignore) into the index.
 * Pass "." or "" to stage all changes in the working tree.
 */
GP_API gp_error_t gp_add(const gp_repo *repo, const char *rel_path);

/**
 * Remove a tracked path from the index, and optionally delete it from the working tree.
 */
GP_API gp_error_t gp_remove(const gp_repo *repo, const char *rel_path, bool remove_from_workdir);

/**
 * Create a new commit from the current index state and advance HEAD (or its target branch).
 * If `author` or `committer` is NULL, falls back to `user.name`/`user.email` in `.git/config`.
 * If `author->time == 0` (or `committer->time == 0`), uses current UTC time.
 */
GP_API gp_error_t gp_commit(
    const gp_repo      *repo,
    const char         *message,
    const gp_signature *author,
    const gp_signature *committer,
    gp_oid             *out_commit_oid
);

/* ============================================================================
 * History (git log)
 * ============================================================================ */

typedef struct gp_log_entry {
    gp_oid        oid;
    gp_commit_obj commit;
} gp_log_entry;

typedef struct gp_log_list {
    gp_log_entry *entries;
    size_t        count;
    size_t        cap;
} gp_log_list;

/**
 * Walk commit history starting at `start_rev` (or "HEAD" if NULL) in reverse
 * chronological order (committer timestamp descending, deduplicated across merges).
 * Pass `max_count == 0` for unlimited history.
 */
GP_API gp_error_t gp_log(
    const gp_repo *repo,
    const char    *start_rev,
    size_t         max_count,
    gp_log_list   *out
);

/**
 * Free a gp_log_list and all owned commit objects.
 */
GP_API void gp_log_list_free(gp_log_list *list);

/* ============================================================================
 * Branches & Tags
 * ============================================================================ */

/**
 * List local branch short names (without "refs/heads/"). Free with gp_ref_list_free().
 */
GP_API gp_error_t gp_branch_list(const gp_repo *repo, char ***out_names, size_t *out_count);

/**
 * Get the current branch short name (caller must free `*out_name`).
 * Returns GP_ERR_NOT_FOUND if HEAD is detached.
 */
GP_API gp_error_t gp_branch_current(const gp_repo *repo, char **out_name);

/**
 * Create a new local branch pointing to `start_rev` (or "HEAD" if NULL).
 */
GP_API gp_error_t gp_branch_create(
    const gp_repo *repo,
    const char    *name,
    const char    *start_rev,
    bool           force
);

/**
 * Delete a local branch (fails if it is the currently checked-out branch).
 */
GP_API gp_error_t gp_branch_delete(const gp_repo *repo, const char *name);

/**
 * Rename a local branch (updates HEAD if renaming the current branch).
 */
GP_API gp_error_t gp_branch_rename(
    const gp_repo *repo,
    const char    *old_name,
    const char    *new_name,
    bool           force
);

/**
 * List tag short names (without "refs/tags/"). Free with gp_ref_list_free().
 */
GP_API gp_error_t gp_tag_list(const gp_repo *repo, char ***out_names, size_t *out_count);

/**
 * Create a lightweight tag pointing to `target_rev` (or "HEAD" if NULL).
 */
GP_API gp_error_t gp_tag_create_lightweight(
    const gp_repo *repo,
    const char    *name,
    const char    *target_rev,
    bool           force
);

/**
 * Create an annotated tag object and ref pointing to `target_rev` (or "HEAD" if NULL).
 */
GP_API gp_error_t gp_tag_create_annotated(
    const gp_repo      *repo,
    const char         *name,
    const char         *target_rev,
    const char         *message,
    const gp_signature *tagger,
    bool                force,
    gp_oid             *out_tag_oid
);

/**
 * Delete a tag reference.
 */
GP_API gp_error_t gp_tag_delete(const gp_repo *repo, const char *name);

/* ============================================================================
 * Checkout & Reset
 * ============================================================================ */

typedef enum gp_reset_mode_t {
    GP_RESET_SOFT  = 0,
    GP_RESET_MIXED = 1,
    GP_RESET_HARD  = 2
} gp_reset_mode_t;

/**
 * Switch branches or detach HEAD to `target` (branch name, tag, or commit rev).
 * Rejects with GP_ERR_DIRTY if tracked changes exist unless `force` is true.
 */
GP_API gp_error_t gp_checkout(const gp_repo *repo, const char *target, bool force);

/**
 * Reset current HEAD (and optionally index / working tree) to `target_rev`.
 */
GP_API gp_error_t gp_reset(const gp_repo *repo, const char *target_rev, gp_reset_mode_t mode);

/* ============================================================================
 * Merge (Merge-Base LCA, Fast-Forward, and 3-Way Merge)
 * ============================================================================ */

typedef enum gp_merge_status_t {
    GP_MERGE_UP_TO_DATE   = 0,
    GP_MERGE_FAST_FORWARD = 1,
    GP_MERGE_COMMITTED    = 2,
    GP_MERGE_CONFLICT     = 3
} gp_merge_status_t;

/**
 * Find the lowest common ancestor (merge-base) commit between `rev_a` and `rev_b`.
 */
GP_API gp_error_t gp_merge_base(
    const gp_repo *repo,
    const char    *rev_a,
    const char    *rev_b,
    gp_oid        *out_base_oid
);

/**
 * Merge `their_rev` into current HEAD.
 * Performs fast-forward when possible, otherwise runs a 3-way tree & line-level merge.
 * On conflict: writes conflict markers to workdir, records stages 1/2/3 in index,
 * writes MERGE_HEAD/MERGE_MSG, sets `*out_status = GP_MERGE_CONFLICT`, and returns GP_ERR_CONFLICT.
 */
GP_API gp_error_t gp_merge(
    const gp_repo      *repo,
    const char         *their_rev,
    const char         *message,
    const gp_signature *author,
    const gp_signature *committer,
    gp_merge_status_t  *out_status,
    gp_oid             *out_commit_oid
);

#ifdef __cplusplus
}
#endif

#endif /* GITPORT_OPS_H */
/* --- END include/gitport/ops.h --- */

#endif /* GITPORT_SINGLE_HEADER_H */

#ifdef GITPORT_IMPLEMENTATION
#ifndef GITPORT_IMPLEMENTATION_INCLUDED
#define GITPORT_IMPLEMENTATION_INCLUDED

#ifndef GITPORT_AMALGAMATED
#define GITPORT_AMALGAMATED 1
#endif

/* --- BEGIN src/internal/common_internal.h --- */
#ifndef GITPORT_INTERNAL_COMMON_H
#define GITPORT_INTERNAL_COMMON_H


#ifndef GP_INTERNAL
#  ifdef GITPORT_AMALGAMATED
#    define GP_INTERNAL static GP_MAYBE_UNUSED
#  elif defined(__GNUC__) || defined(__clang__)
#    define GP_INTERNAL __attribute__((visibility("hidden"))) extern
#  else
#    define GP_INTERNAL extern
#  endif
#endif

#ifndef GP_UNUSED
#  define GP_UNUSED(x) ((void)(x))
#endif

/**
 * Record a formatted error message for retrieval via gp_last_error().
 * Always returns `err` for convenient `return gp_set_error(GP_ERR_IO, ...);` usage.
 */
GP_INTERNAL gp_error_t gp_set_error(gp_error_t err, const char *fmt, ...);

#endif /* GITPORT_INTERNAL_COMMON_H */
/* --- END src/internal/common_internal.h --- */

/* --- BEGIN src/internal/buf.h --- */
#ifndef GITPORT_INTERNAL_BUF_H
#define GITPORT_INTERNAL_BUF_H

#include <stddef.h>

/**
 * Growable NUL-terminated byte buffer (safe for both binary data and C strings).
 */
typedef struct gp_buf {
    char  *data;
    size_t len;
    size_t cap;
} gp_buf;

#define GP_BUF_INIT { NULL, 0, 0 }

GP_INTERNAL void       gp_buf_init(gp_buf *buf);
GP_INTERNAL void       gp_buf_free(gp_buf *buf);
GP_INTERNAL void       gp_buf_clear(gp_buf *buf);
GP_INTERNAL gp_error_t gp_buf_reserve(gp_buf *buf, size_t additional);
GP_INTERNAL gp_error_t gp_buf_put(gp_buf *buf, const void *data, size_t len);
GP_INTERNAL gp_error_t gp_buf_puts(gp_buf *buf, const char *str);
GP_INTERNAL gp_error_t gp_buf_putc(gp_buf *buf, char c);
GP_INTERNAL gp_error_t gp_buf_printf(gp_buf *buf, const char *fmt, ...);
GP_INTERNAL char      *gp_buf_detach(gp_buf *buf, size_t *out_len);

/* Path helpers */
GP_INTERNAL gp_error_t gp_path_join(gp_buf *out, const char *a, const char *b);
GP_INTERNAL gp_error_t gp_path_normalize(gp_buf *out, const char *path);
GP_INTERNAL gp_error_t gp_path_dirname(gp_buf *out, const char *path);
GP_INTERNAL const char *gp_path_basename(const char *path);

#endif /* GITPORT_INTERNAL_BUF_H */
/* --- END src/internal/buf.h --- */

/* --- BEGIN src/internal/platform.h --- */
#ifndef GITPORT_INTERNAL_PLATFORM_H
#define GITPORT_INTERNAL_PLATFORM_H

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
/* --- END src/internal/platform.h --- */

/* --- BEGIN src/internal/sha1.h --- */
#ifndef GITPORT_INTERNAL_SHA1_H
#define GITPORT_INTERNAL_SHA1_H

#include <stddef.h>
#include <stdint.h>

typedef struct gp_sha1_ctx {
    uint32_t state[5];
    uint64_t bit_count;
    uint8_t  buffer[64];
    size_t   buf_len;
} gp_sha1_ctx;

GP_INTERNAL void gp_sha1_init(gp_sha1_ctx *ctx);
GP_INTERNAL void gp_sha1_update(gp_sha1_ctx *ctx, const void *data, size_t len);
GP_INTERNAL void gp_sha1_final(gp_sha1_ctx *ctx, uint8_t digest[GP_OID_RAW_SIZE]);
GP_INTERNAL void gp_sha1_compute(const void *data, size_t len, gp_oid *out);

#endif /* GITPORT_INTERNAL_SHA1_H */
/* --- END src/internal/sha1.h --- */

/* --- BEGIN src/internal/zlib.h --- */
#ifndef GITPORT_INTERNAL_ZLIB_H
#define GITPORT_INTERNAL_ZLIB_H

#include <stddef.h>
#include <stdint.h>

/**
 * Compute RFC 1950 Adler-32 checksum.
 */
GP_INTERNAL uint32_t gp_adler32(const void *data, size_t len);

/**
 * Inflate (decompress) an RFC 1950 zlib stream into `out`.
 * If `out_consumed` is non-NULL, stores the exact number of input bytes
 * consumed by the zlib stream (useful for packfiles).
 */
GP_INTERNAL gp_error_t gp_zlib_inflate(
    const void *in,
    size_t      in_len,
    gp_buf     *out,
    size_t     *out_consumed
);

/**
 * Deflate (compress) raw bytes into an RFC 1950 zlib stream in `out`.
 */
GP_INTERNAL gp_error_t gp_zlib_deflate(
    const void *in,
    size_t      in_len,
    gp_buf     *out
);

#endif /* GITPORT_INTERNAL_ZLIB_H */
/* --- END src/internal/zlib.h --- */

/* --- BEGIN src/internal/pack.h --- */
#ifndef GITPORT_INTERNAL_PACK_H
#define GITPORT_INTERNAL_PACK_H


/**
 * Check if `oid` exists in any `.idx` v2 packfile under `<objects_dir>/pack`.
 */
GP_INTERNAL bool gp_pack_exists(const char *objects_dir, const gp_oid *oid);

/**
 * Read and reconstruct (including OFS_DELTA / REF_DELTA) an object from
 * packfiles under `<objects_dir>/pack`.
 */
GP_INTERNAL gp_error_t gp_pack_read(
    const char    *objects_dir,
    const gp_oid  *oid,
    gp_raw_object *out
);

#endif /* GITPORT_INTERNAL_PACK_H */
/* --- END src/internal/pack.h --- */

/* --- BEGIN src/internal/repo_internal.h --- */
#ifndef GITPORT_INTERNAL_REPO_H
#define GITPORT_INTERNAL_REPO_H


struct gp_repo {
    char *git_dir;
    char *workdir;     /* NULL for bare repos */
    char *objects_dir;
    bool  is_bare;
};

#endif /* GITPORT_INTERNAL_REPO_H */
/* --- END src/internal/repo_internal.h --- */

/* --- BEGIN src/internal/ignore.h --- */
#ifndef GITPORT_INTERNAL_IGNORE_H
#define GITPORT_INTERNAL_IGNORE_H


typedef struct gp_ignore_rule {
    char *pattern;
    bool  negated;
    bool  dir_only;
    bool  anchored;
} gp_ignore_rule;

typedef struct gp_ignore_list {
    gp_ignore_rule *rules;
    size_t          count;
    size_t          cap;
} gp_ignore_list;

GP_INTERNAL void       gp_ignore_init(gp_ignore_list *list);
GP_INTERNAL void       gp_ignore_free(gp_ignore_list *list);
GP_INTERNAL gp_error_t gp_ignore_add_text(gp_ignore_list *list, const char *text, size_t len);
GP_INTERNAL gp_error_t gp_ignore_load_repo(const gp_repo *repo, gp_ignore_list *list);

/**
 * Check if `rel_path` (forward-slash separated, relative to workdir) is ignored.
 * `is_dir` should be true if `rel_path` is a directory.
 */
GP_INTERNAL bool gp_ignore_match(const gp_ignore_list *list, const char *rel_path, bool is_dir);

#endif /* GITPORT_INTERNAL_IGNORE_H */
/* --- END src/internal/ignore.h --- */

/* --- BEGIN src/error.c --- */
#include <stdarg.h>
#include <stdio.h>

#define GP_ERR_BUF_SIZE 512

static char g_gp_last_error[GP_ERR_BUF_SIZE] = "";

GP_API const char *gp_version_string(void) {
    return GITPORT_VERSION_STRING;
}

GP_API const char *gp_last_error(void) {
    return g_gp_last_error;
}

GP_API void gp_clear_error(void) {
    g_gp_last_error[0] = '\0';
}

GP_API const char *gp_error_name(gp_error_t err) {
    switch (err) {
        case GP_OK:              return "GP_OK";
        case GP_ERR_GENERIC:     return "GP_ERR_GENERIC";
        case GP_ERR_INVALID_ARG: return "GP_ERR_INVALID_ARG";
        case GP_ERR_NOMEM:       return "GP_ERR_NOMEM";
        case GP_ERR_IO:          return "GP_ERR_IO";
        case GP_ERR_NOT_FOUND:   return "GP_ERR_NOT_FOUND";
        case GP_ERR_EXISTS:      return "GP_ERR_EXISTS";
        case GP_ERR_NOT_A_REPO:  return "GP_ERR_NOT_A_REPO";
        case GP_ERR_CORRUPT:     return "GP_ERR_CORRUPT";
        case GP_ERR_ZLIB:        return "GP_ERR_ZLIB";
        case GP_ERR_LOCKED:      return "GP_ERR_LOCKED";
        case GP_ERR_DIRTY:       return "GP_ERR_DIRTY";
        case GP_ERR_CONFLICT:    return "GP_ERR_CONFLICT";
        case GP_ERR_AMBIGUOUS:   return "GP_ERR_AMBIGUOUS";
        case GP_ERR_UNSUPPORTED: return "GP_ERR_UNSUPPORTED";
        default:                 return "GP_ERR_UNKNOWN";
    }
}

GP_INTERNAL gp_error_t gp_set_error(gp_error_t err, const char *fmt, ...) {
    va_list args;
    if (!fmt) {
        g_gp_last_error[0] = '\0';
        return err;
    }
    va_start(args, fmt);
    vsnprintf(g_gp_last_error, sizeof(g_gp_last_error), fmt, args);
    va_end(args);
    g_gp_last_error[sizeof(g_gp_last_error) - 1] = '\0';
    return err;
}
/* --- END src/error.c --- */

/* --- BEGIN src/buf.c --- */
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

GP_INTERNAL void gp_buf_init(gp_buf *buf) {
    if (!buf) return;
    buf->data = NULL;
    buf->len = 0;
    buf->cap = 0;
}

GP_INTERNAL void gp_buf_free(gp_buf *buf) {
    if (!buf) return;
    free(buf->data);
    buf->data = NULL;
    buf->len = 0;
    buf->cap = 0;
}

GP_INTERNAL void gp_buf_clear(gp_buf *buf) {
    if (!buf) return;
    buf->len = 0;
    if (buf->data) {
        buf->data[0] = '\0';
    }
}

GP_INTERNAL gp_error_t gp_buf_reserve(gp_buf *buf, size_t additional) {
    size_t needed;
    size_t new_cap;
    char *new_data;

    if (!buf) return gp_set_error(GP_ERR_INVALID_ARG, "buf is NULL");
    if (additional > ((size_t)-1) - buf->len - 1) {
        return gp_set_error(GP_ERR_NOMEM, "buffer size overflow");
    }
    needed = buf->len + additional + 1;
    if (needed <= buf->cap) {
        return GP_OK;
    }

    new_cap = buf->cap ? buf->cap : 64;
    while (new_cap < needed) {
        if (new_cap > ((size_t)-1) / 2) {
            new_cap = needed;
            break;
        }
        new_cap *= 2;
    }

    new_data = (char *)realloc(buf->data, new_cap);
    if (!new_data) {
        return gp_set_error(GP_ERR_NOMEM, "out of memory allocating %zu bytes", new_cap);
    }

    buf->data = new_data;
    buf->cap = new_cap;
    return GP_OK;
}

GP_INTERNAL gp_error_t gp_buf_put(gp_buf *buf, const void *data, size_t len) {
    gp_error_t err;
    if (!buf) return gp_set_error(GP_ERR_INVALID_ARG, "buf is NULL");
    if (len == 0) {
        if (!buf->data) {
            err = gp_buf_reserve(buf, 0);
            if (err != GP_OK) return err;
            buf->data[0] = '\0';
        }
        return GP_OK;
    }
    if (!data) return gp_set_error(GP_ERR_INVALID_ARG, "data is NULL");

    err = gp_buf_reserve(buf, len);
    if (err != GP_OK) return err;

    memcpy(buf->data + buf->len, data, len);
    buf->len += len;
    buf->data[buf->len] = '\0';
    return GP_OK;
}

GP_INTERNAL gp_error_t gp_buf_puts(gp_buf *buf, const char *str) {
    if (!str) return gp_set_error(GP_ERR_INVALID_ARG, "str is NULL");
    return gp_buf_put(buf, str, strlen(str));
}

GP_INTERNAL gp_error_t gp_buf_putc(gp_buf *buf, char c) {
    return gp_buf_put(buf, &c, 1);
}

GP_INTERNAL gp_error_t gp_buf_printf(gp_buf *buf, const char *fmt, ...) {
    va_list args, args_copy;
    int needed;
    gp_error_t err;

    if (!buf || !fmt) return gp_set_error(GP_ERR_INVALID_ARG, "invalid printf args");

    va_start(args, fmt);
    va_copy(args_copy, args);
    needed = vsnprintf(NULL, 0, fmt, args);
    va_end(args);

    if (needed < 0) {
        va_end(args_copy);
        return gp_set_error(GP_ERR_GENERIC, "vsnprintf formatting error");
    }

    err = gp_buf_reserve(buf, (size_t)needed);
    if (err != GP_OK) {
        va_end(args_copy);
        return err;
    }

    vsnprintf(buf->data + buf->len, (size_t)needed + 1, fmt, args_copy);
    va_end(args_copy);
    buf->len += (size_t)needed;
    return GP_OK;
}

GP_INTERNAL char *gp_buf_detach(gp_buf *buf, size_t *out_len) {
    char *ptr;
    if (!buf) return NULL;
    if (!buf->data) {
        if (gp_buf_reserve(buf, 0) != GP_OK) return NULL;
        buf->data[0] = '\0';
    }
    ptr = buf->data;
    if (out_len) *out_len = buf->len;
    buf->data = NULL;
    buf->len = 0;
    buf->cap = 0;
    return ptr;
}

static int gp_is_sep(char c) {
    return c == '/' || c == '\\';
}

GP_INTERNAL gp_error_t gp_path_join(gp_buf *out, const char *a, const char *b) {
    gp_error_t err;
    size_t alen;

    if (!out || !a || !b) {
        return gp_set_error(GP_ERR_INVALID_ARG, "invalid path_join arguments");
    }

    gp_buf_clear(out);
    alen = strlen(a);

    if (alen == 0) {
        return gp_buf_puts(out, b);
    }

    while (alen > 1 && gp_is_sep(a[alen - 1])) {
        alen--;
    }

    err = gp_buf_put(out, a, alen);
    if (err != GP_OK) return err;

    while (*b && gp_is_sep(*b)) {
        b++;
    }

    if (*b) {
        if (!gp_is_sep(out->data[out->len - 1])) {
            err = gp_buf_putc(out, '/');
            if (err != GP_OK) return err;
        }
        err = gp_buf_puts(out, b);
        if (err != GP_OK) return err;
    }

    return GP_OK;
}

GP_INTERNAL gp_error_t gp_path_normalize(gp_buf *out, const char *path) {
    const char *p;
    int is_abs = 0;
    size_t *seg_starts = NULL;
    size_t seg_count = 0;
    size_t seg_cap = 0;
    gp_error_t err = GP_OK;

    if (!out || !path) {
        return gp_set_error(GP_ERR_INVALID_ARG, "invalid path_normalize arguments");
    }

    gp_buf_clear(out);
    if (path[0] == '\0') {
        return gp_buf_puts(out, ".");
    }

    p = path;
    if (gp_is_sep(*p)) {
        is_abs = 1;
        while (gp_is_sep(*p)) p++;
    }

    if (is_abs) {
        err = gp_buf_putc(out, '/');
        if (err != GP_OK) return err;
    }

    while (*p) {
        const char *start = p;
        size_t len;

        while (*p && !gp_is_sep(*p)) p++;
        len = (size_t)(p - start);
        while (*p && gp_is_sep(*p)) p++;

        if (len == 0 || (len == 1 && start[0] == '.')) {
            continue;
        }

        if (len == 2 && start[0] == '.' && start[1] == '.') {
            if (seg_count > 0) {
                size_t prev_start = seg_starts[seg_count - 1];
                size_t prev_len = out->len - prev_start;
                if (!(prev_len == 2 && out->data[prev_start] == '.' && out->data[prev_start + 1] == '.')) {
                    seg_count--;
                    if (prev_start > (size_t)(is_abs ? 1 : 0)) {
                        out->len = prev_start - 1; /* remove preceding '/' */
                    } else {
                        out->len = prev_start;
                    }
                    out->data[out->len] = '\0';
                    continue;
                }
            } else if (is_abs) {
                continue; /* cannot go above root */
            }
        }

        if (seg_count == seg_cap) {
            size_t new_cap = seg_cap ? seg_cap * 2 : 16;
            size_t *tmp = (size_t *)realloc(seg_starts, new_cap * sizeof(size_t));
            if (!tmp) {
                free(seg_starts);
                return gp_set_error(GP_ERR_NOMEM, "out of memory normalizing path");
            }
            seg_starts = tmp;
            seg_cap = new_cap;
        }

        if (out->len > 0 && out->data[out->len - 1] != '/') {
            err = gp_buf_putc(out, '/');
            if (err != GP_OK) {
                free(seg_starts);
                return err;
            }
        }

        seg_starts[seg_count++] = out->len;
        err = gp_buf_put(out, start, len);
        if (err != GP_OK) {
            free(seg_starts);
            return err;
        }
    }

    free(seg_starts);

    if (out->len == 0) {
        return gp_buf_puts(out, ".");
    }
    return GP_OK;
}

GP_INTERNAL gp_error_t gp_path_dirname(gp_buf *out, const char *path) {
    size_t len;

    if (!out || !path) {
        return gp_set_error(GP_ERR_INVALID_ARG, "invalid path_dirname arguments");
    }

    gp_buf_clear(out);
    len = strlen(path);
    while (len > 1 && gp_is_sep(path[len - 1])) {
        len--;
    }
    while (len > 0 && !gp_is_sep(path[len - 1])) {
        len--;
    }
    if (len == 0) {
        return gp_buf_puts(out, ".");
    }
    while (len > 1 && gp_is_sep(path[len - 1])) {
        len--;
    }
    return gp_buf_put(out, path, len);
}

GP_INTERNAL const char *gp_path_basename(const char *path) {
    const char *last = path;
    if (!path) return "";
    for (const char *p = path; *p; p++) {
        if (gp_is_sep(*p) && *(p + 1) != '\0') {
            last = p + 1;
        }
    }
    return last;
}
/* --- END src/buf.c --- */

/* --- BEGIN src/platform.c --- */
#if !defined(_WIN32) && !defined(_POSIX_C_SOURCE) && !defined(__APPLE__)
#  define _POSIX_C_SOURCE 200809L
#endif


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
/* --- END src/platform.c --- */

/* --- BEGIN src/sha1.c --- */
#include <string.h>

static uint32_t gp_rol32(uint32_t v, unsigned int bits) {
    return (v << bits) | (v >> (32u - bits));
}

static void gp_sha1_transform(uint32_t state[5], const uint8_t block[64]) {
    uint32_t w[80];
    uint32_t a, b, c, d, e;
    int i;

    for (i = 0; i < 16; i++) {
        w[i] = ((uint32_t)block[i * 4 + 0] << 24) |
               ((uint32_t)block[i * 4 + 1] << 16) |
               ((uint32_t)block[i * 4 + 2] <<  8) |
               ((uint32_t)block[i * 4 + 3]);
    }
    for (i = 16; i < 80; i++) {
        w[i] = gp_rol32(w[i - 3] ^ w[i - 8] ^ w[i - 14] ^ w[i - 16], 1);
    }

    a = state[0];
    b = state[1];
    c = state[2];
    d = state[3];
    e = state[4];

    for (i = 0; i < 80; i++) {
        uint32_t f, k, temp;
        if (i < 20) {
            f = (b & c) | ((~b) & d);
            k = 0x5A827999u;
        } else if (i < 40) {
            f = b ^ c ^ d;
            k = 0x6ED9EBA1u;
        } else if (i < 60) {
            f = (b & c) | (b & d) | (c & d);
            k = 0x8F1BBCDCu;
        } else {
            f = b ^ c ^ d;
            k = 0xCA62C1D6u;
        }
        temp = gp_rol32(a, 5) + f + e + k + w[i];
        e = d;
        d = c;
        c = gp_rol32(b, 30);
        b = a;
        a = temp;
    }

    state[0] += a;
    state[1] += b;
    state[2] += c;
    state[3] += d;
    state[4] += e;
}

GP_INTERNAL void gp_sha1_init(gp_sha1_ctx *ctx) {
    ctx->state[0] = 0x67452301u;
    ctx->state[1] = 0xEFCDAB89u;
    ctx->state[2] = 0x98BADCFEu;
    ctx->state[3] = 0x10325476u;
    ctx->state[4] = 0xC3D2E1F0u;
    ctx->bit_count = 0;
    ctx->buf_len = 0;
}

GP_INTERNAL void gp_sha1_update(gp_sha1_ctx *ctx, const void *data, size_t len) {
    const uint8_t *p = (const uint8_t *)data;
    if (len == 0) return;

    ctx->bit_count += (uint64_t)len * 8u;

    if (ctx->buf_len > 0) {
        size_t take = 64u - ctx->buf_len;
        if (take > len) take = len;
        memcpy(ctx->buffer + ctx->buf_len, p, take);
        ctx->buf_len += take;
        p += take;
        len -= take;
        if (ctx->buf_len == 64u) {
            gp_sha1_transform(ctx->state, ctx->buffer);
            ctx->buf_len = 0;
        }
    }

    while (len >= 64u) {
        gp_sha1_transform(ctx->state, p);
        p += 64u;
        len -= 64u;
    }

    if (len > 0) {
        memcpy(ctx->buffer, p, len);
        ctx->buf_len = len;
    }
}

GP_INTERNAL void gp_sha1_final(gp_sha1_ctx *ctx, uint8_t digest[GP_OID_RAW_SIZE]) {
    uint64_t bits = ctx->bit_count;
    uint8_t pad = 0x80u;
    uint8_t zero = 0x00u;
    uint8_t len_be[8];
    int i;

    gp_sha1_update(ctx, &pad, 1);
    while (ctx->buf_len != 56u) {
        gp_sha1_update(ctx, &zero, 1);
    }

    for (i = 0; i < 8; i++) {
        len_be[i] = (uint8_t)((bits >> (56 - i * 8)) & 0xFFu);
    }
    gp_sha1_update(ctx, len_be, 8);

    for (i = 0; i < 5; i++) {
        digest[i * 4 + 0] = (uint8_t)((ctx->state[i] >> 24) & 0xFFu);
        digest[i * 4 + 1] = (uint8_t)((ctx->state[i] >> 16) & 0xFFu);
        digest[i * 4 + 2] = (uint8_t)((ctx->state[i] >>  8) & 0xFFu);
        digest[i * 4 + 3] = (uint8_t)( ctx->state[i]        & 0xFFu);
    }
}

GP_INTERNAL void gp_sha1_compute(const void *data, size_t len, gp_oid *out) {
    gp_sha1_ctx ctx;
    gp_sha1_init(&ctx);
    gp_sha1_update(&ctx, data, len);
    gp_sha1_final(&ctx, out->raw);
}

/* --- Public OID API --- */

static int gp_hex_val(char c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return -1;
}

GP_API gp_error_t gp_oid_from_hex(gp_oid *out, const char *hex) {
    int i;
    if (!out || !hex) {
        return gp_set_error(GP_ERR_INVALID_ARG, "invalid oid_from_hex arguments");
    }
    for (i = 0; i < GP_OID_RAW_SIZE; i++) {
        int hi = gp_hex_val(hex[i * 2]);
        int lo = gp_hex_val(hex[i * 2 + 1]);
        if (hi < 0 || lo < 0) {
            return gp_set_error(GP_ERR_INVALID_ARG, "invalid hex character in OID");
        }
        out->raw[i] = (uint8_t)((hi << 4) | lo);
    }
    if (hex[40] != '\0') {
        return gp_set_error(GP_ERR_INVALID_ARG, "OID hex string must be 40 characters");
    }
    return GP_OK;
}

GP_API void gp_oid_to_hex(const gp_oid *oid, char out_hex[GP_OID_HEX_SIZE]) {
    static const char digits[] = "0123456789abcdef";
    int i;
    if (!oid || !out_hex) return;
    for (i = 0; i < GP_OID_RAW_SIZE; i++) {
        out_hex[i * 2 + 0] = digits[(oid->raw[i] >> 4) & 0x0Fu];
        out_hex[i * 2 + 1] = digits[ oid->raw[i]       & 0x0Fu];
    }
    out_hex[40] = '\0';
}

GP_API int gp_oid_cmp(const gp_oid *a, const gp_oid *b) {
    if (!a && !b) return 0;
    if (!a) return -1;
    if (!b) return 1;
    return memcmp(a->raw, b->raw, GP_OID_RAW_SIZE);
}

GP_API bool gp_oid_equal(const gp_oid *a, const gp_oid *b) {
    return gp_oid_cmp(a, b) == 0;
}

GP_API bool gp_oid_is_zero(const gp_oid *oid) {
    int i;
    if (!oid) return true;
    for (i = 0; i < GP_OID_RAW_SIZE; i++) {
        if (oid->raw[i] != 0) return false;
    }
    return true;
}
/* --- END src/sha1.c --- */

/* --- BEGIN src/zlib.c --- */
#include <stdlib.h>
#include <string.h>

/* ============================================================================
 * Adler-32 (RFC 1950)
 * ============================================================================ */

GP_INTERNAL uint32_t gp_adler32(const void *data, size_t len) {
    const uint8_t *p = (const uint8_t *)data;
    uint32_t s1 = 1u;
    uint32_t s2 = 0u;
    size_t i;

    for (i = 0; i < len; i++) {
        s1 = (s1 + p[i]) % 65521u;
        s2 = (s2 + s1) % 65521u;
    }
    return (s2 << 16) | s1;
}

/* ============================================================================
 * Shared DEFLATE Tables (RFC 1951)
 * ============================================================================ */

static const uint16_t gp_len_base[29] = {
    3, 4, 5, 6, 7, 8, 9, 10,
    11, 13, 15, 17, 19, 23, 27, 31,
    35, 43, 51, 59, 67, 83, 99, 115,
    131, 163, 195, 227, 258
};

static const uint8_t gp_len_extra[29] = {
    0, 0, 0, 0, 0, 0, 0, 0,
    1, 1, 1, 1, 2, 2, 2, 2,
    3, 3, 3, 3, 4, 4, 4, 4,
    5, 5, 5, 5, 0
};

static const uint16_t gp_dist_base[30] = {
    1, 2, 3, 4, 5, 7, 9, 13,
    17, 25, 33, 49, 65, 97, 129, 193,
    257, 385, 513, 769, 1025, 1537, 2049, 3073,
    4097, 6145, 8193, 12289, 16385, 24577
};

static const uint8_t gp_dist_extra[30] = {
    0, 0, 0, 0, 1, 1, 2, 2,
    3, 3, 4, 4, 5, 5, 6, 6,
    7, 7, 8, 8, 9, 9, 10, 10,
    11, 11, 12, 12, 13, 13
};

static const uint8_t gp_cl_order[19] = {
    16, 17, 18, 0, 8, 7, 9, 6, 10, 5, 11, 4, 12, 3, 13, 2, 14, 1, 15
};

/* ============================================================================
 * INFLATE (Decompression)
 * ============================================================================ */

#define GP_HUFF_MAX_BITS 15
#define GP_HUFF_MAX_SYMS 288

typedef struct gp_huff_tree {
    uint16_t count[GP_HUFF_MAX_BITS + 1];
    uint16_t symbols[GP_HUFF_MAX_SYMS];
} gp_huff_tree;

typedef struct gp_bit_reader {
    const uint8_t *data;
    size_t         len;
    size_t         pos;
    uint32_t       bit_buf;
    int            bit_count;
} gp_bit_reader;

static int gp_br_read_bits(gp_bit_reader *br, int n, uint32_t *out) {
    while (br->bit_count < n) {
        if (br->pos >= br->len) {
            return -1;
        }
        br->bit_buf |= ((uint32_t)br->data[br->pos++]) << br->bit_count;
        br->bit_count += 8;
    }
    *out = br->bit_buf & ((1u << n) - 1u);
    br->bit_buf >>= n;
    br->bit_count -= n;
    return 0;
}

static void gp_br_align_byte(gp_bit_reader *br) {
    int drop = br->bit_count & 7;
    br->bit_buf >>= drop;
    br->bit_count -= drop;
    /* Push back any whole buffered bytes into pos */
    while (br->bit_count >= 8) {
        br->pos--;
        br->bit_count -= 8;
    }
    br->bit_buf = 0;
    br->bit_count = 0;
}

static int gp_huff_build(gp_huff_tree *tree, const uint8_t *lengths, int num_syms) {
    uint16_t offs[GP_HUFF_MAX_BITS + 1];
    int i, left;

    memset(tree->count, 0, sizeof(tree->count));
    for (i = 0; i < num_syms; i++) {
        if (lengths[i] > GP_HUFF_MAX_BITS) return -1;
        tree->count[lengths[i]]++;
    }

    if (tree->count[0] == num_syms) {
        return 0; /* empty tree */
    }

    left = 1;
    for (i = 1; i <= GP_HUFF_MAX_BITS; i++) {
        left <<= 1;
        left -= (int)tree->count[i];
        if (left < 0) return -1; /* oversubscribed */
    }

    offs[1] = 0;
    for (i = 1; i < GP_HUFF_MAX_BITS; i++) {
        offs[i + 1] = (uint16_t)(offs[i] + tree->count[i]);
    }

    for (i = 0; i < num_syms; i++) {
        if (lengths[i] != 0) {
            tree->symbols[offs[lengths[i]]++] = (uint16_t)i;
        }
    }
    return 0;
}

static int gp_huff_decode(gp_bit_reader *br, const gp_huff_tree *tree, uint16_t *out_sym) {
    int code = 0;
    int first = 0;
    int index = 0;
    int len;

    for (len = 1; len <= GP_HUFF_MAX_BITS; len++) {
        uint32_t bit;
        int count;
        if (gp_br_read_bits(br, 1, &bit) != 0) return -1;
        code |= (int)bit;
        count = (int)tree->count[len];
        if (code - count < first) {
            *out_sym = tree->symbols[index + (code - first)];
            return 0;
        }
        index += count;
        first += count;
        first <<= 1;
        code <<= 1;
    }
    return -1;
}

static gp_error_t gp_inflate_block_huff(
    gp_bit_reader *br,
    const gp_huff_tree *lit_tree,
    const gp_huff_tree *dist_tree,
    gp_buf *out
) {
    for (;;) {
        uint16_t sym = 0;
        if (gp_huff_decode(br, lit_tree, &sym) != 0) {
            return gp_set_error(GP_ERR_ZLIB, "corrupt huffman symbol");
        }
        if (sym < 256) {
            gp_error_t err = gp_buf_putc(out, (char)(uint8_t)sym);
            if (err != GP_OK) return err;
        } else if (sym == 256) {
            return GP_OK; /* end of block */
        } else {
            int len_idx = (int)sym - 257;
            uint32_t extra = 0;
            size_t match_len, match_dist, i;
            uint16_t dist_sym = 0;
            gp_error_t err;

            if (len_idx < 0 || len_idx >= 29) {
                return gp_set_error(GP_ERR_ZLIB, "invalid length symbol %u", (unsigned)sym);
            }
            if (gp_len_extra[len_idx] > 0) {
                if (gp_br_read_bits(br, gp_len_extra[len_idx], &extra) != 0) {
                    return gp_set_error(GP_ERR_ZLIB, "truncated length extra bits");
                }
            }
            match_len = (size_t)gp_len_base[len_idx] + (size_t)extra;

            if (gp_huff_decode(br, dist_tree, &dist_sym) != 0) {
                return gp_set_error(GP_ERR_ZLIB, "corrupt distance symbol");
            }
            if (dist_sym >= 30) {
                return gp_set_error(GP_ERR_ZLIB, "invalid distance symbol %u", (unsigned)dist_sym);
            }
            extra = 0;
            if (gp_dist_extra[dist_sym] > 0) {
                if (gp_br_read_bits(br, gp_dist_extra[dist_sym], &extra) != 0) {
                    return gp_set_error(GP_ERR_ZLIB, "truncated distance extra bits");
                }
            }
            match_dist = (size_t)gp_dist_base[dist_sym] + (size_t)extra;
            if (match_dist == 0 || match_dist > out->len) {
                return gp_set_error(GP_ERR_ZLIB, "invalid LZ77 back-reference distance");
            }

            err = gp_buf_reserve(out, match_len);
            if (err != GP_OK) return err;

            /* Byte-by-byte copy handles overlapping match_len > match_dist */
            for (i = 0; i < match_len; i++) {
                out->data[out->len] = out->data[out->len - match_dist];
                out->len++;
            }
            out->data[out->len] = '\0';
        }
    }
}

GP_INTERNAL gp_error_t gp_zlib_inflate(
    const void *in,
    size_t      in_len,
    gp_buf     *out,
    size_t     *out_consumed
) {
    const uint8_t *bytes = (const uint8_t *)in;
    gp_bit_reader br;
    uint8_t cmf, flg;
    uint32_t bfinal = 0;
    uint32_t expected_adler, actual_adler;
    gp_error_t err;

    if (!in || !out) {
        return gp_set_error(GP_ERR_INVALID_ARG, "invalid zlib_inflate arguments");
    }
    if (in_len < 6) {
        return gp_set_error(GP_ERR_ZLIB, "zlib stream too short (%zu bytes)", in_len);
    }

    cmf = bytes[0];
    flg = bytes[1];
    if ((cmf & 0x0Fu) != 8u || (cmf >> 4) > 7u) {
        return gp_set_error(GP_ERR_ZLIB, "unsupported zlib compression method/window");
    }
    if ((((unsigned)cmf * 256u + (unsigned)flg) % 31u) != 0u) {
        return gp_set_error(GP_ERR_ZLIB, "invalid zlib header checksum");
    }
    if (flg & 0x20u) {
        return gp_set_error(GP_ERR_ZLIB, "preset zlib dictionary not supported");
    }

    gp_buf_clear(out);
    err = gp_buf_put(out, "", 0);
    if (err != GP_OK) return err;

    br.data = bytes;
    br.len = in_len;
    br.pos = 2;
    br.bit_buf = 0;
    br.bit_count = 0;

    do {
        uint32_t btype = 0;
        if (gp_br_read_bits(&br, 1, &bfinal) != 0 ||
            gp_br_read_bits(&br, 2, &btype) != 0) {
            return gp_set_error(GP_ERR_ZLIB, "truncated deflate block header");
        }

        if (btype == 0) {
            /* Stored (uncompressed) block */
            uint16_t len, nlen;
            gp_br_align_byte(&br);
            if (br.pos + 4 > br.len) {
                return gp_set_error(GP_ERR_ZLIB, "truncated stored block header");
            }
            len  = (uint16_t)(br.data[br.pos] | ((uint16_t)br.data[br.pos + 1] << 8));
            nlen = (uint16_t)(br.data[br.pos + 2] | ((uint16_t)br.data[br.pos + 3] << 8));
            br.pos += 4;
            if ((uint16_t)(len ^ 0xFFFFu) != nlen) {
                return gp_set_error(GP_ERR_ZLIB, "corrupt stored block length");
            }
            if (br.pos + len > br.len) {
                return gp_set_error(GP_ERR_ZLIB, "truncated stored block payload");
            }
            err = gp_buf_put(out, br.data + br.pos, len);
            if (err != GP_OK) return err;
            br.pos += len;
        } else if (btype == 1) {
            /* Fixed Huffman block */
            uint8_t lit_lens[288];
            uint8_t dist_lens[32];
            gp_huff_tree lit_tree, dist_tree;
            int i;

            for (i = 0; i <= 143; i++) lit_lens[i] = 8;
            for (i = 144; i <= 255; i++) lit_lens[i] = 9;
            for (i = 256; i <= 279; i++) lit_lens[i] = 7;
            for (i = 280; i <= 287; i++) lit_lens[i] = 8;
            for (i = 0; i < 32; i++) dist_lens[i] = 5;

            gp_huff_build(&lit_tree, lit_lens, 288);
            gp_huff_build(&dist_tree, dist_lens, 32);

            err = gp_inflate_block_huff(&br, &lit_tree, &dist_tree, out);
            if (err != GP_OK) return err;
        } else if (btype == 2) {
            /* Dynamic Huffman block */
            uint32_t hlit_r = 0, hdist_r = 0, hclen_r = 0;
            int hlit, hdist, hclen, i, total;
            uint8_t cl_lens[19];
            uint8_t all_lens[288 + 32];
            gp_huff_tree cl_tree, lit_tree, dist_tree;

            if (gp_br_read_bits(&br, 5, &hlit_r) != 0 ||
                gp_br_read_bits(&br, 5, &hdist_r) != 0 ||
                gp_br_read_bits(&br, 4, &hclen_r) != 0) {
                return gp_set_error(GP_ERR_ZLIB, "truncated dynamic huffman header");
            }

            hlit  = (int)hlit_r + 257;
            hdist = (int)hdist_r + 1;
            hclen = (int)hclen_r + 4;
            if (hlit > 286 || hdist > 30) {
                return gp_set_error(GP_ERR_ZLIB, "invalid dynamic huffman counts");
            }

            memset(cl_lens, 0, sizeof(cl_lens));
            for (i = 0; i < hclen; i++) {
                uint32_t v = 0;
                if (gp_br_read_bits(&br, 3, &v) != 0) {
                    return gp_set_error(GP_ERR_ZLIB, "truncated code-length table");
                }
                cl_lens[gp_cl_order[i]] = (uint8_t)v;
            }
            if (gp_huff_build(&cl_tree, cl_lens, 19) != 0) {
                return gp_set_error(GP_ERR_ZLIB, "corrupt code-length huffman tree");
            }

            total = hlit + hdist;
            i = 0;
            while (i < total) {
                uint16_t sym = 0;
                if (gp_huff_decode(&br, &cl_tree, &sym) != 0) {
                    return gp_set_error(GP_ERR_ZLIB, "corrupt dynamic code length");
                }
                if (sym < 16) {
                    all_lens[i++] = (uint8_t)sym;
                } else {
                    uint8_t repeat_val = 0;
                    uint32_t extra = 0;
                    int repeat_count = 0;
                    if (sym == 16) {
                        if (i == 0 || gp_br_read_bits(&br, 2, &extra) != 0) {
                            return gp_set_error(GP_ERR_ZLIB, "invalid RLE 16 in dynamic tree");
                        }
                        repeat_val = all_lens[i - 1];
                        repeat_count = 3 + (int)extra;
                    } else if (sym == 17) {
                        if (gp_br_read_bits(&br, 3, &extra) != 0) {
                            return gp_set_error(GP_ERR_ZLIB, "invalid RLE 17 in dynamic tree");
                        }
                        repeat_val = 0;
                        repeat_count = 3 + (int)extra;
                    } else if (sym == 18) {
                        if (gp_br_read_bits(&br, 7, &extra) != 0) {
                            return gp_set_error(GP_ERR_ZLIB, "invalid RLE 18 in dynamic tree");
                        }
                        repeat_val = 0;
                        repeat_count = 11 + (int)extra;
                    } else {
                        return gp_set_error(GP_ERR_ZLIB, "invalid RLE symbol %u", (unsigned)sym);
                    }
                    if (i + repeat_count > total) {
                        return gp_set_error(GP_ERR_ZLIB, "RLE overflow in dynamic tree");
                    }
                    while (repeat_count-- > 0) {
                        all_lens[i++] = repeat_val;
                    }
                }
            }

            if (gp_huff_build(&lit_tree, all_lens, hlit) != 0 ||
                gp_huff_build(&dist_tree, all_lens + hlit, hdist) != 0) {
                return gp_set_error(GP_ERR_ZLIB, "corrupt dynamic lit/dist huffman trees");
            }

            err = gp_inflate_block_huff(&br, &lit_tree, &dist_tree, out);
            if (err != GP_OK) return err;
        } else {
            return gp_set_error(GP_ERR_ZLIB, "invalid deflate block type 3");
        }
    } while (!bfinal);

    gp_br_align_byte(&br);
    if (br.pos + 4 > br.len) {
        return gp_set_error(GP_ERR_ZLIB, "truncated zlib Adler-32 trailer");
    }

    expected_adler = ((uint32_t)br.data[br.pos + 0] << 24) |
                     ((uint32_t)br.data[br.pos + 1] << 16) |
                     ((uint32_t)br.data[br.pos + 2] <<  8) |
                     ((uint32_t)br.data[br.pos + 3]);
    br.pos += 4;

    actual_adler = gp_adler32(out->data, out->len);
    if (actual_adler != expected_adler) {
        return gp_set_error(GP_ERR_ZLIB, "zlib Adler-32 checksum mismatch");
    }

    if (out_consumed) {
        *out_consumed = br.pos;
    }
    return GP_OK;
}

/* ============================================================================
 * DEFLATE (Compression using LZ77 + Fixed Huffman, RFC 1950/1951)
 * ============================================================================ */

typedef struct gp_bit_writer {
    gp_buf  *out;
    uint32_t bit_buf;
    int      bit_count;
} gp_bit_writer;

static gp_error_t gp_bw_write_bits(gp_bit_writer *bw, uint32_t val, int n) {
    bw->bit_buf |= (val << bw->bit_count);
    bw->bit_count += n;
    while (bw->bit_count >= 8) {
        gp_error_t err = gp_buf_putc(bw->out, (char)(uint8_t)(bw->bit_buf & 0xFFu));
        if (err != GP_OK) return err;
        bw->bit_buf >>= 8;
        bw->bit_count -= 8;
    }
    return GP_OK;
}

static gp_error_t gp_bw_flush(gp_bit_writer *bw) {
    if (bw->bit_count > 0) {
        gp_error_t err = gp_buf_putc(bw->out, (char)(uint8_t)(bw->bit_buf & 0xFFu));
        if (err != GP_OK) return err;
        bw->bit_buf = 0;
        bw->bit_count = 0;
    }
    return GP_OK;
}

static uint32_t gp_bit_reverse(uint32_t v, int bits) {
    uint32_t r = 0;
    int i;
    for (i = 0; i < bits; i++) {
        r = (r << 1) | (v & 1u);
        v >>= 1;
    }
    return r;
}

static gp_error_t gp_bw_write_fixed_lit(gp_bit_writer *bw, uint32_t sym) {
    uint32_t code;
    int bits;
    if (sym <= 143) {
        code = 0x30u + sym;
        bits = 8;
    } else if (sym <= 255) {
        code = 0x190u + (sym - 144u);
        bits = 9;
    } else if (sym <= 279) {
        code = sym - 256u;
        bits = 7;
    } else {
        code = 0xC0u + (sym - 280u);
        bits = 8;
    }
    return gp_bw_write_bits(bw, gp_bit_reverse(code, bits), bits);
}

static gp_error_t gp_bw_write_match(gp_bit_writer *bw, size_t len, size_t dist) {
    int li, di;
    gp_error_t err;

    for (li = 0; li < 28; li++) {
        if (len < gp_len_base[li + 1]) break;
    }
    err = gp_bw_write_fixed_lit(bw, (uint32_t)(257 + li));
    if (err != GP_OK) return err;
    if (gp_len_extra[li] > 0) {
        err = gp_bw_write_bits(bw, (uint32_t)(len - gp_len_base[li]), gp_len_extra[li]);
        if (err != GP_OK) return err;
    }

    for (di = 0; di < 29; di++) {
        if (dist < gp_dist_base[di + 1]) break;
    }
    err = gp_bw_write_bits(bw, gp_bit_reverse((uint32_t)di, 5), 5);
    if (err != GP_OK) return err;
    if (gp_dist_extra[di] > 0) {
        err = gp_bw_write_bits(bw, (uint32_t)(dist - gp_dist_base[di]), gp_dist_extra[di]);
        if (err != GP_OK) return err;
    }
    return GP_OK;
}

#define GP_LZ_HASH_BITS 14
#define GP_LZ_HASH_SIZE (1 << GP_LZ_HASH_BITS)
#define GP_LZ_WINDOW    32768u

static uint32_t gp_lz_hash3(const uint8_t *p) {
    uint32_t v = ((uint32_t)p[0] << 16) | ((uint32_t)p[1] << 8) | (uint32_t)p[2];
    return ((v * 2654435761u) >> (32 - GP_LZ_HASH_BITS)) & (GP_LZ_HASH_SIZE - 1u);
}

GP_INTERNAL gp_error_t gp_zlib_deflate(
    const void *in,
    size_t      in_len,
    gp_buf     *out
) {
    const uint8_t *src = (const uint8_t *)in;
    gp_bit_writer bw;
    int32_t *head = NULL;
    uint32_t adler;
    uint8_t trailer[4];
    size_t pos = 0;
    gp_error_t err;

    if (!out || (in_len > 0 && !in)) {
        return gp_set_error(GP_ERR_INVALID_ARG, "invalid zlib_deflate arguments");
    }

    gp_buf_clear(out);

    /* RFC 1950 zlib header: CMF=0x78 (deflate, 32K), FLG=0x9C (default) */
    err = gp_buf_putc(out, (char)0x78);
    if (err != GP_OK) return err;
    err = gp_buf_putc(out, (char)0x9C);
    if (err != GP_OK) return err;

    bw.out = out;
    bw.bit_buf = 0;
    bw.bit_count = 0;

    /* Single final block with Fixed Huffman (BFINAL=1, BTYPE=01) */
    err = gp_bw_write_bits(&bw, 1u, 1);
    if (err != GP_OK) return err;
    err = gp_bw_write_bits(&bw, 1u, 2);
    if (err != GP_OK) return err;

    if (in_len >= 3) {
        size_t i;
        head = (int32_t *)malloc(GP_LZ_HASH_SIZE * sizeof(int32_t));
        if (!head) {
            return gp_set_error(GP_ERR_NOMEM, "out of memory for deflate hash table");
        }
        for (i = 0; i < GP_LZ_HASH_SIZE; i++) {
            head[i] = -1;
        }
    }

    while (pos < in_len) {
        size_t best_len = 0;
        size_t best_dist = 0;

        if (head && pos + 3 <= in_len) {
            uint32_t h = gp_lz_hash3(src + pos);
            int32_t prev = head[h];
            head[h] = (int32_t)pos;

            if (prev >= 0 && (pos - (size_t)prev) <= GP_LZ_WINDOW) {
                size_t dist = pos - (size_t)prev;
                size_t max_len = in_len - pos;
                size_t mlen = 0;
                if (max_len > 258) max_len = 258;
                while (mlen < max_len && src[(size_t)prev + mlen] == src[pos + mlen]) {
                    mlen++;
                }
                if (mlen >= 3) {
                    best_len = mlen;
                    best_dist = dist;
                }
            }
        }

        if (best_len >= 3) {
            size_t k;
            err = gp_bw_write_match(&bw, best_len, best_dist);
            if (err != GP_OK) {
                free(head);
                return err;
            }
            /* Update hash entries for intermediate positions */
            for (k = 1; k < best_len && pos + k + 3 <= in_len; k++) {
                head[gp_lz_hash3(src + pos + k)] = (int32_t)(pos + k);
            }
            pos += best_len;
        } else {
            err = gp_bw_write_fixed_lit(&bw, src[pos]);
            if (err != GP_OK) {
                free(head);
                return err;
            }
            pos++;
        }
    }

    free(head);

    /* End-of-block symbol 256 */
    err = gp_bw_write_fixed_lit(&bw, 256);
    if (err != GP_OK) return err;
    err = gp_bw_flush(&bw);
    if (err != GP_OK) return err;

    /* Adler-32 trailer (big-endian) */
    adler = gp_adler32(in, in_len);
    trailer[0] = (uint8_t)((adler >> 24) & 0xFFu);
    trailer[1] = (uint8_t)((adler >> 16) & 0xFFu);
    trailer[2] = (uint8_t)((adler >>  8) & 0xFFu);
    trailer[3] = (uint8_t)( adler        & 0xFFu);
    return gp_buf_put(out, trailer, 4);
}
/* --- END src/zlib.c --- */

/* --- BEGIN src/pack.c --- */
#include <stdlib.h>
#include <string.h>

#define GP_PACK_OBJ_OFS_DELTA 6
#define GP_PACK_OBJ_REF_DELTA 7
#define GP_PACK_MAX_DELTA_DEPTH 64

static uint32_t gp_read_be32(const uint8_t *p) {
    return ((uint32_t)p[0] << 24) |
           ((uint32_t)p[1] << 16) |
           ((uint32_t)p[2] <<  8) |
           ((uint32_t)p[3]);
}

static uint64_t gp_read_be64(const uint8_t *p) {
    return ((uint64_t)gp_read_be32(p) << 32) | (uint64_t)gp_read_be32(p + 4);
}

/* Look up `oid` in a pack index v2 buffer. Returns true + *out_offset if found. */
static bool gp_idx_v2_find(const uint8_t *idx, size_t idx_len, const gp_oid *oid, uint64_t *out_offset) {
    uint32_t total;
    uint32_t lo, hi;
    size_t oid_table_off;
    size_t off32_table_off;
    size_t off64_table_off;

    /* Header (8) + fanout (256*4 = 1024) + trailers (40) */
    if (idx_len < 8 + 1024 + 40) return false;
    if (idx[0] != 0xFFu || idx[1] != 't' || idx[2] != 'O' || idx[3] != 'c') return false;
    if (gp_read_be32(idx + 4) != 2u) return false;

    total = gp_read_be32(idx + 8 + 255 * 4);
    oid_table_off = 8 + 256 * 4;
    off32_table_off = oid_table_off + (size_t)total * 20 + (size_t)total * 4;
    off64_table_off = off32_table_off + (size_t)total * 4;

    if (off64_table_off + 40 > idx_len) return false;

    lo = (oid->raw[0] == 0) ? 0u : gp_read_be32(idx + 8 + ((size_t)oid->raw[0] - 1) * 4);
    hi = gp_read_be32(idx + 8 + (size_t)oid->raw[0] * 4);
    if (lo > hi || hi > total) return false;

    while (lo < hi) {
        uint32_t mid = lo + (hi - lo) / 2;
        const uint8_t *cand = idx + oid_table_off + (size_t)mid * 20;
        int cmp = memcmp(oid->raw, cand, 20);
        if (cmp == 0) {
            uint32_t off32 = gp_read_be32(idx + off32_table_off + (size_t)mid * 4);
            if (off32 & 0x80000000u) {
                uint32_t idx64 = off32 & 0x7FFFFFFFu;
                size_t pos64 = off64_table_off + (size_t)idx64 * 8;
                if (pos64 + 8 > idx_len) return false;
                *out_offset = gp_read_be64(idx + pos64);
            } else {
                *out_offset = (uint64_t)off32;
            }
            return true;
        }
        if (cmp < 0) {
            hi = mid;
        } else {
            lo = mid + 1;
        }
    }
    return false;
}

static bool gp_read_delta_varint(const uint8_t **p, const uint8_t *end, size_t *out) {
    size_t val = 0;
    unsigned int shift = 0;
    while (*p < end) {
        uint8_t b = *(*p)++;
        val |= ((size_t)(b & 0x7Fu)) << shift;
        if ((b & 0x80u) == 0) {
            *out = val;
            return true;
        }
        shift += 7;
        if (shift >= sizeof(size_t) * 8) return false;
    }
    return false;
}

static gp_error_t gp_apply_delta(
    const uint8_t *base,
    size_t         base_len,
    const uint8_t *delta,
    size_t         delta_len,
    uint8_t      **out_data,
    size_t        *out_len
) {
    const uint8_t *p = delta;
    const uint8_t *end = delta + delta_len;
    size_t src_size = 0, dst_size = 0;
    uint8_t *dst = NULL;
    size_t dst_pos = 0;

    if (!gp_read_delta_varint(&p, end, &src_size) ||
        !gp_read_delta_varint(&p, end, &dst_size)) {
        return gp_set_error(GP_ERR_CORRUPT, "truncated delta header");
    }

    if (src_size != base_len) {
        return gp_set_error(GP_ERR_CORRUPT, "delta base size mismatch (%zu != %zu)", src_size, base_len);
    }

    dst = (uint8_t *)malloc(dst_size + 1);
    if (!dst) {
        return gp_set_error(GP_ERR_NOMEM, "out of memory allocating delta result (%zu bytes)", dst_size);
    }

    while (p < end) {
        uint8_t cmd = *p++;
        if (cmd & 0x80u) {
            /* Copy from base */
            size_t cp_off = 0;
            size_t cp_size = 0;
            if (cmd & 0x01u) { if (p >= end) goto corrupt; cp_off  |= ((size_t)*p++); }
            if (cmd & 0x02u) { if (p >= end) goto corrupt; cp_off  |= ((size_t)*p++) << 8; }
            if (cmd & 0x04u) { if (p >= end) goto corrupt; cp_off  |= ((size_t)*p++) << 16; }
            if (cmd & 0x08u) { if (p >= end) goto corrupt; cp_off  |= ((size_t)*p++) << 24; }
            if (cmd & 0x10u) { if (p >= end) goto corrupt; cp_size |= ((size_t)*p++); }
            if (cmd & 0x20u) { if (p >= end) goto corrupt; cp_size |= ((size_t)*p++) << 8; }
            if (cmd & 0x40u) { if (p >= end) goto corrupt; cp_size |= ((size_t)*p++) << 16; }
            if (cp_size == 0) cp_size = 0x10000u;

            if (cp_off > base_len || cp_size > base_len - cp_off || cp_size > dst_size - dst_pos) {
                goto corrupt;
            }
            memcpy(dst + dst_pos, base + cp_off, cp_size);
            dst_pos += cp_size;
        } else if (cmd > 0) {
            /* Insert literal bytes */
            if ((size_t)(end - p) < cmd || cmd > dst_size - dst_pos) {
                goto corrupt;
            }
            memcpy(dst + dst_pos, p, cmd);
            p += cmd;
            dst_pos += cmd;
        } else {
            goto corrupt;
        }
    }

    if (dst_pos != dst_size) {
        goto corrupt;
    }

    dst[dst_size] = '\0';
    *out_data = dst;
    *out_len = dst_size;
    return GP_OK;

corrupt:
    free(dst);
    return gp_set_error(GP_ERR_CORRUPT, "corrupt packfile delta stream");
}

static gp_error_t gp_pack_decode_at(
    const char    *objects_dir,
    const uint8_t *pack,
    size_t         pack_len,
    uint64_t       offset,
    int            depth,
    gp_raw_object *out
) {
    const uint8_t *p;
    const uint8_t *end;
    uint8_t b;
    unsigned int obj_type;
    uint64_t obj_size;
    unsigned int shift;
    gp_buf inflated = GP_BUF_INIT;
    gp_error_t err;

    if (depth > GP_PACK_MAX_DELTA_DEPTH) {
        return gp_set_error(GP_ERR_CORRUPT, "packfile delta chain too deep");
    }
    if (offset >= pack_len || pack_len < 12) {
        return gp_set_error(GP_ERR_CORRUPT, "packfile offset out of bounds");
    }
    if (memcmp(pack, "PACK", 4) != 0 || gp_read_be32(pack + 4) != 2u) {
        return gp_set_error(GP_ERR_CORRUPT, "invalid packfile header");
    }

    p = pack + (size_t)offset;
    end = pack + pack_len;

    b = *p++;
    obj_type = (b >> 4) & 0x07u;
    obj_size = (uint64_t)(b & 0x0Fu);
    shift = 4;
    while (b & 0x80u) {
        if (p >= end) return gp_set_error(GP_ERR_CORRUPT, "truncated pack entry header");
        b = *p++;
        obj_size |= ((uint64_t)(b & 0x7Fu)) << shift;
        shift += 7;
    }

    if (obj_type >= GP_OBJ_COMMIT && obj_type <= GP_OBJ_TAG) {
        uint8_t *payload;
        err = gp_zlib_inflate(p, (size_t)(end - p), &inflated, NULL);
        if (err != GP_OK) {
            gp_buf_free(&inflated);
            return err;
        }
        if (inflated.len != (size_t)obj_size) {
            gp_buf_free(&inflated);
            return gp_set_error(GP_ERR_CORRUPT, "pack entry inflated size mismatch");
        }
        payload = (uint8_t *)gp_buf_detach(&inflated, &out->size);
        if (!payload) {
            return gp_set_error(GP_ERR_NOMEM, "out of memory detaching pack payload");
        }
        out->type = (gp_object_type_t)obj_type;
        out->data = payload;
        return GP_OK;
    }

    if (obj_type == GP_PACK_OBJ_OFS_DELTA) {
        uint64_t neg_off;
        gp_raw_object base_obj;
        uint8_t *resolved = NULL;
        size_t resolved_len = 0;

        if (p >= end) return gp_set_error(GP_ERR_CORRUPT, "truncated OFS_DELTA offset");
        b = *p++;
        neg_off = (uint64_t)(b & 0x7Fu);
        while (b & 0x80u) {
            if (p >= end) return gp_set_error(GP_ERR_CORRUPT, "truncated OFS_DELTA varint");
            b = *p++;
            neg_off = ((neg_off + 1u) << 7) | (uint64_t)(b & 0x7Fu);
        }
        if (neg_off == 0 || neg_off > offset) {
            return gp_set_error(GP_ERR_CORRUPT, "invalid OFS_DELTA negative offset");
        }

        err = gp_zlib_inflate(p, (size_t)(end - p), &inflated, NULL);
        if (err != GP_OK) {
            gp_buf_free(&inflated);
            return err;
        }

        memset(&base_obj, 0, sizeof(base_obj));
        err = gp_pack_decode_at(objects_dir, pack, pack_len, offset - neg_off, depth + 1, &base_obj);
        if (err != GP_OK) {
            gp_buf_free(&inflated);
            return err;
        }

        err = gp_apply_delta(base_obj.data, base_obj.size,
                             (const uint8_t *)inflated.data, inflated.len,
                             &resolved, &resolved_len);
        gp_buf_free(&inflated);
        if (err != GP_OK) {
            gp_raw_object_free(&base_obj);
            return err;
        }

        out->type = base_obj.type;
        out->data = resolved;
        out->size = resolved_len;
        gp_raw_object_free(&base_obj);
        return GP_OK;
    }

    if (obj_type == GP_PACK_OBJ_REF_DELTA) {
        gp_oid base_oid;
        gp_raw_object base_obj;
        uint8_t *resolved = NULL;
        size_t resolved_len = 0;

        if ((size_t)(end - p) < GP_OID_RAW_SIZE) {
            return gp_set_error(GP_ERR_CORRUPT, "truncated REF_DELTA base OID");
        }
        memcpy(base_oid.raw, p, GP_OID_RAW_SIZE);
        p += GP_OID_RAW_SIZE;

        err = gp_zlib_inflate(p, (size_t)(end - p), &inflated, NULL);
        if (err != GP_OK) {
            gp_buf_free(&inflated);
            return err;
        }

        memset(&base_obj, 0, sizeof(base_obj));
        err = gp_odb_read(objects_dir, &base_oid, &base_obj);
        if (err != GP_OK) {
            gp_buf_free(&inflated);
            return err;
        }

        err = gp_apply_delta(base_obj.data, base_obj.size,
                             (const uint8_t *)inflated.data, inflated.len,
                             &resolved, &resolved_len);
        gp_buf_free(&inflated);
        if (err != GP_OK) {
            gp_raw_object_free(&base_obj);
            return err;
        }

        out->type = base_obj.type;
        out->data = resolved;
        out->size = resolved_len;
        gp_raw_object_free(&base_obj);
        return GP_OK;
    }

    return gp_set_error(GP_ERR_CORRUPT, "unknown packfile object type %u", obj_type);
}

typedef struct gp_pack_search_ctx {
    const char    *objects_dir;
    const char    *pack_dir;
    const gp_oid  *oid;
    gp_raw_object *out; /* NULL for exists-only check */
    bool           found;
    gp_error_t     err;
} gp_pack_search_ctx;

static gp_error_t gp_pack_scan_cb(const char *name, bool is_dir, void *payload) {
    gp_pack_search_ctx *ctx = (gp_pack_search_ctx *)payload;
    size_t nlen = strlen(name);
    gp_buf idx_path = GP_BUF_INIT;
    gp_buf idx_buf = GP_BUF_INIT;
    gp_buf pack_path = GP_BUF_INIT;
    gp_buf pack_buf = GP_BUF_INIT;
    uint64_t offset = 0;
    gp_error_t err;

    if (ctx->found || is_dir) return GP_OK;
    if (nlen <= 4 || strcmp(name + nlen - 4, ".idx") != 0) return GP_OK;

    err = gp_path_join(&idx_path, ctx->pack_dir, name);
    if (err != GP_OK) goto cleanup;

    if (gp_fs_read_file(idx_path.data, &idx_buf) != GP_OK) {
        goto cleanup;
    }

    if (!gp_idx_v2_find((const uint8_t *)idx_buf.data, idx_buf.len, ctx->oid, &offset)) {
        goto cleanup;
    }

    ctx->found = true;
    if (ctx->out) {
        /* Build matching .pack path */
        err = gp_buf_put(&pack_path, idx_path.data, idx_path.len - 4);
        if (err == GP_OK) err = gp_buf_puts(&pack_path, ".pack");
        if (err == GP_OK) err = gp_fs_read_file(pack_path.data, &pack_buf);
        if (err == GP_OK) {
            err = gp_pack_decode_at(ctx->objects_dir,
                                    (const uint8_t *)pack_buf.data, pack_buf.len,
                                    offset, 0, ctx->out);
        }
        ctx->err = err;
    }

cleanup:
    gp_buf_free(&idx_path);
    gp_buf_free(&idx_buf);
    gp_buf_free(&pack_path);
    gp_buf_free(&pack_buf);
    return GP_OK;
}

GP_INTERNAL bool gp_pack_exists(const char *objects_dir, const gp_oid *oid) {
    gp_buf pack_dir = GP_BUF_INIT;
    gp_pack_search_ctx ctx;

    if (!objects_dir || !oid) return false;
    if (gp_path_join(&pack_dir, objects_dir, "pack") != GP_OK) {
        gp_buf_free(&pack_dir);
        return false;
    }
    if (!gp_fs_is_dir(pack_dir.data)) {
        gp_buf_free(&pack_dir);
        return false;
    }

    memset(&ctx, 0, sizeof(ctx));
    ctx.objects_dir = objects_dir;
    ctx.pack_dir = pack_dir.data;
    ctx.oid = oid;
    ctx.out = NULL;
    (void)gp_fs_listdir(pack_dir.data, gp_pack_scan_cb, &ctx);

    gp_buf_free(&pack_dir);
    return ctx.found;
}

GP_INTERNAL gp_error_t gp_pack_read(
    const char    *objects_dir,
    const gp_oid  *oid,
    gp_raw_object *out
) {
    gp_buf pack_dir = GP_BUF_INIT;
    gp_pack_search_ctx ctx;
    gp_error_t err;

    if (!objects_dir || !oid || !out) {
        return gp_set_error(GP_ERR_INVALID_ARG, "invalid pack_read arguments");
    }

    err = gp_path_join(&pack_dir, objects_dir, "pack");
    if (err != GP_OK) {
        gp_buf_free(&pack_dir);
        return err;
    }
    if (!gp_fs_is_dir(pack_dir.data)) {
        gp_buf_free(&pack_dir);
        return GP_ERR_NOT_FOUND;
    }

    memset(&ctx, 0, sizeof(ctx));
    ctx.objects_dir = objects_dir;
    ctx.pack_dir = pack_dir.data;
    ctx.oid = oid;
    ctx.out = out;
    ctx.err = GP_OK;

    (void)gp_fs_listdir(pack_dir.data, gp_pack_scan_cb, &ctx);
    gp_buf_free(&pack_dir);

    if (!ctx.found) {
        return GP_ERR_NOT_FOUND;
    }
    return ctx.err;
}
/* --- END src/pack.c --- */

/* --- BEGIN src/odb.c --- */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

GP_API const char *gp_object_type_name(gp_object_type_t type) {
    switch (type) {
        case GP_OBJ_COMMIT: return "commit";
        case GP_OBJ_TREE:   return "tree";
        case GP_OBJ_BLOB:   return "blob";
        case GP_OBJ_TAG:    return "tag";
        default:            return "invalid";
    }
}

GP_API gp_object_type_t gp_object_type_from_name(const char *name) {
    if (!name) return GP_OBJ_INVALID;
    if (strcmp(name, "commit") == 0) return GP_OBJ_COMMIT;
    if (strcmp(name, "tree") == 0)   return GP_OBJ_TREE;
    if (strcmp(name, "blob") == 0)   return GP_OBJ_BLOB;
    if (strcmp(name, "tag") == 0)    return GP_OBJ_TAG;
    return GP_OBJ_INVALID;
}

static gp_error_t gp_odb_loose_path(gp_buf *out, const char *objects_dir, const gp_oid *oid) {
    char hex[GP_OID_HEX_SIZE];
    char sub[3];
    gp_buf dir = GP_BUF_INIT;
    gp_error_t err;

    gp_oid_to_hex(oid, hex);
    sub[0] = hex[0];
    sub[1] = hex[1];
    sub[2] = '\0';

    err = gp_path_join(&dir, objects_dir, sub);
    if (err != GP_OK) {
        gp_buf_free(&dir);
        return err;
    }
    err = gp_path_join(out, dir.data, hex + 2);
    gp_buf_free(&dir);
    return err;
}

GP_API gp_error_t gp_odb_hash(
    gp_object_type_t type,
    const void      *data,
    size_t           size,
    gp_oid          *out_oid
) {
    const char *type_name;
    char hdr[64];
    int hdr_len;
    gp_sha1_ctx ctx;

    if (!out_oid || (size > 0 && !data)) {
        return gp_set_error(GP_ERR_INVALID_ARG, "invalid odb_hash arguments");
    }
    type_name = gp_object_type_name(type);
    if (type == GP_OBJ_INVALID) {
        return gp_set_error(GP_ERR_INVALID_ARG, "invalid object type");
    }

    hdr_len = snprintf(hdr, sizeof(hdr), "%s %lu", type_name, (unsigned long)size);
    if (hdr_len < 0 || (size_t)hdr_len >= sizeof(hdr)) {
        return gp_set_error(GP_ERR_GENERIC, "failed to format object header");
    }

    gp_sha1_init(&ctx);
    gp_sha1_update(&ctx, hdr, (size_t)hdr_len + 1); /* includes trailing NUL */
    if (size > 0) {
        gp_sha1_update(&ctx, data, size);
    }
    gp_sha1_final(&ctx, out_oid->raw);
    return GP_OK;
}

GP_API bool gp_odb_exists(const char *objects_dir, const gp_oid *oid) {
    gp_buf path = GP_BUF_INIT;
    bool exists = false;

    if (!objects_dir || !oid) return false;
    if (gp_odb_loose_path(&path, objects_dir, oid) == GP_OK) {
        exists = gp_fs_is_file(path.data);
    }
    gp_buf_free(&path);
    if (!exists) {
        exists = gp_pack_exists(objects_dir, oid);
    }
    return exists;
}

GP_API gp_error_t gp_odb_write(
    const char      *objects_dir,
    gp_object_type_t type,
    const void      *data,
    size_t           size,
    gp_oid          *out_oid
) {
    gp_oid oid;
    gp_buf path = GP_BUF_INIT;
    gp_buf raw = GP_BUF_INIT;
    gp_buf compressed = GP_BUF_INIT;
    gp_lockfile lock = GP_LOCKFILE_INIT;
    const char *type_name;
    gp_error_t err;

    if (!objects_dir || (size > 0 && !data)) {
        return gp_set_error(GP_ERR_INVALID_ARG, "invalid odb_write arguments");
    }

    err = gp_odb_hash(type, data, size, &oid);
    if (err != GP_OK) return err;

    if (out_oid) *out_oid = oid;

    err = gp_odb_loose_path(&path, objects_dir, &oid);
    if (err != GP_OK) goto cleanup;

    /* Content-addressed: if object already exists, no need to rewrite */
    if (gp_fs_is_file(path.data)) {
        err = GP_OK;
        goto cleanup;
    }

    type_name = gp_object_type_name(type);
    err = gp_buf_printf(&raw, "%s %lu", type_name, (unsigned long)size);
    if (err != GP_OK) goto cleanup;
    err = gp_buf_putc(&raw, '\0');
    if (err != GP_OK) goto cleanup;
    if (size > 0) {
        err = gp_buf_put(&raw, data, size);
        if (err != GP_OK) goto cleanup;
    }

    err = gp_zlib_deflate(raw.data, raw.len, &compressed);
    if (err != GP_OK) goto cleanup;

    err = gp_lockfile_acquire(&lock, path.data);
    if (err == GP_ERR_LOCKED && gp_fs_is_file(path.data)) {
        err = GP_OK;
        goto cleanup;
    }
    if (err != GP_OK) goto cleanup;

    err = gp_lockfile_write(&lock, compressed.data, compressed.len);
    if (err != GP_OK) {
        gp_lockfile_rollback(&lock);
        goto cleanup;
    }
    err = gp_lockfile_commit(&lock);

cleanup:
    gp_buf_free(&path);
    gp_buf_free(&raw);
    gp_buf_free(&compressed);
    return err;
}

GP_API gp_error_t gp_odb_read(
    const char    *objects_dir,
    const gp_oid  *oid,
    gp_raw_object *out
) {
    gp_buf path = GP_BUF_INIT;
    gp_buf compressed = GP_BUF_INIT;
    gp_buf raw = GP_BUF_INIT;
    const char *nul;
    const char *space;
    char type_str[16];
    size_t type_len, hdr_len, expected_size, payload_len;
    gp_object_type_t type;
    uint8_t *payload = NULL;
    gp_error_t err;

    if (!objects_dir || !oid || !out) {
        return gp_set_error(GP_ERR_INVALID_ARG, "invalid odb_read arguments");
    }

    memset(out, 0, sizeof(*out));

    err = gp_odb_loose_path(&path, objects_dir, oid);
    if (err != GP_OK) goto cleanup;

    if (!gp_fs_is_file(path.data)) {
        err = gp_pack_read(objects_dir, oid, out);
        if (err == GP_ERR_NOT_FOUND) {
            char hex[GP_OID_HEX_SIZE];
            gp_oid_to_hex(oid, hex);
            err = gp_set_error(GP_ERR_NOT_FOUND, "object not found: %s", hex);
        }
        goto cleanup;
    }

    err = gp_fs_read_file(path.data, &compressed);
    if (err != GP_OK) goto cleanup;

    err = gp_zlib_inflate(compressed.data, compressed.len, &raw, NULL);
    if (err != GP_OK) goto cleanup;

    nul = (const char *)memchr(raw.data, '\0', raw.len);
    if (!nul) {
        err = gp_set_error(GP_ERR_CORRUPT, "object missing header NUL terminator");
        goto cleanup;
    }

    hdr_len = (size_t)(nul - raw.data);
    space = (const char *)memchr(raw.data, ' ', hdr_len);
    if (!space) {
        err = gp_set_error(GP_ERR_CORRUPT, "object header missing space separator");
        goto cleanup;
    }

    type_len = (size_t)(space - raw.data);
    if (type_len == 0 || type_len >= sizeof(type_str)) {
        err = gp_set_error(GP_ERR_CORRUPT, "invalid object type length");
        goto cleanup;
    }
    memcpy(type_str, raw.data, type_len);
    type_str[type_len] = '\0';

    type = gp_object_type_from_name(type_str);
    if (type == GP_OBJ_INVALID) {
        err = gp_set_error(GP_ERR_CORRUPT, "unknown object type '%s'", type_str);
        goto cleanup;
    }

    {
        char *endptr = NULL;
        unsigned long parsed = strtoul(space + 1, &endptr, 10);
        if (!endptr || endptr != nul) {
            err = gp_set_error(GP_ERR_CORRUPT, "invalid object size in header");
            goto cleanup;
        }
        expected_size = (size_t)parsed;
    }

    payload_len = raw.len - (hdr_len + 1);
    if (payload_len != expected_size) {
        err = gp_set_error(GP_ERR_CORRUPT, "object size mismatch: header=%zu actual=%zu",
                           expected_size, payload_len);
        goto cleanup;
    }

    payload = (uint8_t *)malloc(payload_len + 1);
    if (!payload) {
        err = gp_set_error(GP_ERR_NOMEM, "out of memory allocating object payload");
        goto cleanup;
    }
    if (payload_len > 0) {
        memcpy(payload, nul + 1, payload_len);
    }
    payload[payload_len] = '\0';

    out->type = type;
    out->data = payload;
    out->size = payload_len;
    err = GP_OK;

cleanup:
    gp_buf_free(&path);
    gp_buf_free(&compressed);
    gp_buf_free(&raw);
    return err;
}

GP_API void gp_raw_object_free(gp_raw_object *obj) {
    if (!obj) return;
    free(obj->data);
    obj->data = NULL;
    obj->size = 0;
    obj->type = GP_OBJ_INVALID;
}
/* --- END src/odb.c --- */

/* --- BEGIN src/object.c --- */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static char *gp_strndup_local(const char *s, size_t n) {
    char *copy = (char *)malloc(n + 1);
    if (!copy) return NULL;
    if (n > 0) memcpy(copy, s, n);
    copy[n] = '\0';
    return copy;
}

GP_API void gp_signature_free(gp_signature *sig) {
    if (!sig) return;
    free(sig->name);
    free(sig->email);
    sig->name = NULL;
    sig->email = NULL;
    sig->time = 0;
    sig->tz_offset_minutes = 0;
}

static gp_error_t gp_parse_signature(const char *line, size_t len, gp_signature *out) {
    const char *lt = NULL;
    const char *gt = NULL;
    const char *p;
    size_t name_len, email_len;
    const char *ts_start;
    char *endptr = NULL;
    long long ts_val;
    int tz_sign = 1;
    int tz_hh = 0, tz_mm = 0;

    memset(out, 0, sizeof(*out));

    /* Find '<' and '>' delimiting email */
    for (p = line; p < line + len; p++) {
        if (*p == '<' && !lt) {
            lt = p;
        } else if (*p == '>' && lt) {
            gt = p;
            break;
        }
    }
    if (!lt || !gt || gt <= lt) {
        return gp_set_error(GP_ERR_CORRUPT, "malformed signature: missing <email>");
    }

    name_len = (size_t)(lt - line);
    while (name_len > 0 && line[name_len - 1] == ' ') {
        name_len--;
    }
    email_len = (size_t)(gt - lt - 1);

    out->name = gp_strndup_local(line, name_len);
    out->email = gp_strndup_local(lt + 1, email_len);
    if (!out->name || !out->email) {
        gp_signature_free(out);
        return gp_set_error(GP_ERR_NOMEM, "out of memory parsing signature");
    }

    /* Parse timestamp and timezone after '>' */
    ts_start = gt + 1;
    while (ts_start < line + len && *ts_start == ' ') {
        ts_start++;
    }
    if (ts_start >= line + len) {
        gp_signature_free(out);
        return gp_set_error(GP_ERR_CORRUPT, "malformed signature: missing timestamp");
    }

    {
        char tmp[64];
        size_t rem = (size_t)((line + len) - ts_start);
        if (rem >= sizeof(tmp)) rem = sizeof(tmp) - 1;
        memcpy(tmp, ts_start, rem);
        tmp[rem] = '\0';

        ts_val = strtoll(tmp, &endptr, 10);
        if (!endptr || endptr == tmp) {
            gp_signature_free(out);
            return gp_set_error(GP_ERR_CORRUPT, "malformed signature: invalid timestamp");
        }
        out->time = (int64_t)ts_val;

        while (*endptr == ' ') endptr++;
        if (*endptr == '+' || *endptr == '-') {
            tz_sign = (*endptr == '-') ? -1 : 1;
            endptr++;
            if (strlen(endptr) >= 4 &&
                endptr[0] >= '0' && endptr[0] <= '9' &&
                endptr[1] >= '0' && endptr[1] <= '9' &&
                endptr[2] >= '0' && endptr[2] <= '9' &&
                endptr[3] >= '0' && endptr[3] <= '9') {
                tz_hh = (endptr[0] - '0') * 10 + (endptr[1] - '0');
                tz_mm = (endptr[2] - '0') * 10 + (endptr[3] - '0');
                out->tz_offset_minutes = tz_sign * (tz_hh * 60 + tz_mm);
            }
        }
    }

    return GP_OK;
}

static gp_error_t gp_format_signature(gp_buf *buf, const gp_signature *sig) {
    int32_t offset = sig->tz_offset_minutes;
    char sign = '+';
    int hh, mm;

    if (!sig->name || !sig->email) {
        return gp_set_error(GP_ERR_INVALID_ARG, "signature name and email are required");
    }
    if (offset < 0) {
        sign = '-';
        offset = -offset;
    }
    hh = (int)(offset / 60);
    mm = (int)(offset % 60);

    return gp_buf_printf(buf, "%s <%s> %lld %c%02d%02d",
                         sig->name, sig->email, (long long)sig->time, sign, hh, mm);
}

/* ============================================================================
 * Tree Objects
 * ============================================================================ */

GP_API gp_error_t gp_tree_parse(const void *data, size_t size, gp_tree *out) {
    const uint8_t *p = (const uint8_t *)data;
    const uint8_t *end = p + size;
    gp_tree_entry *entries = NULL;
    size_t count = 0;
    size_t cap = 0;

    if (!out || (size > 0 && !data)) {
        return gp_set_error(GP_ERR_INVALID_ARG, "invalid tree_parse arguments");
    }
    memset(out, 0, sizeof(*out));

    while (p < end) {
        uint32_t mode = 0;
        const uint8_t *name_start;
        const uint8_t *nul;
        size_t name_len;
        char *name_copy;

        /* Parse octal mode until space */
        if (*p < '0' || *p > '7') {
            goto corrupt;
        }
        while (p < end && *p != ' ') {
            if (*p < '0' || *p > '7') goto corrupt;
            mode = (mode << 3) | (uint32_t)(*p - '0');
            p++;
        }
        if (p >= end || *p != ' ') goto corrupt;
        p++; /* skip ' ' */

        name_start = p;
        nul = (const uint8_t *)memchr(name_start, '\0', (size_t)(end - name_start));
        if (!nul) goto corrupt;
        name_len = (size_t)(nul - name_start);
        if (name_len == 0) goto corrupt;

        p = nul + 1;
        if ((size_t)(end - p) < GP_OID_RAW_SIZE) goto corrupt;

        if (count == cap) {
            size_t new_cap = cap ? cap * 2 : 16;
            gp_tree_entry *tmp = (gp_tree_entry *)realloc(entries, new_cap * sizeof(gp_tree_entry));
            if (!tmp) {
                out->entries = entries;
                out->count = count;
                gp_tree_free(out);
                return gp_set_error(GP_ERR_NOMEM, "out of memory parsing tree");
            }
            entries = tmp;
            cap = new_cap;
        }

        name_copy = gp_strndup_local((const char *)name_start, name_len);
        if (!name_copy) {
            out->entries = entries;
            out->count = count;
            gp_tree_free(out);
            return gp_set_error(GP_ERR_NOMEM, "out of memory copying tree entry name");
        }

        entries[count].mode = mode;
        entries[count].name = name_copy;
        memcpy(entries[count].oid.raw, p, GP_OID_RAW_SIZE);
        count++;
        p += GP_OID_RAW_SIZE;
    }

    out->entries = entries;
    out->count = count;
    return GP_OK;

corrupt:
    out->entries = entries;
    out->count = count;
    gp_tree_free(out);
    return gp_set_error(GP_ERR_CORRUPT, "corrupt tree object");
}

/* Git's canonical tree entry comparator: directories compare with virtual trailing '/' */
static int gp_tree_entry_cmp(const void *va, const void *vb) {
    const gp_tree_entry *a = (const gp_tree_entry *)va;
    const gp_tree_entry *b = (const gp_tree_entry *)vb;
    size_t la = strlen(a->name);
    size_t lb = strlen(b->name);
    size_t min_len = la < lb ? la : lb;
    int cmp = memcmp(a->name, b->name, min_len);
    unsigned char ca, cb;

    if (cmp != 0) return cmp;
    ca = (la > min_len) ? (unsigned char)a->name[min_len]
                        : ((a->mode == GP_MODE_TREE) ? (unsigned char)'/' : 0);
    cb = (lb > min_len) ? (unsigned char)b->name[min_len]
                        : ((b->mode == GP_MODE_TREE) ? (unsigned char)'/' : 0);
    if (ca < cb) return -1;
    if (ca > cb) return 1;
    return 0;
}

GP_API gp_error_t gp_tree_serialize(const gp_tree *tree, uint8_t **out_data, size_t *out_size) {
    gp_tree_entry *sorted = NULL;
    gp_buf buf = GP_BUF_INIT;
    size_t i;
    gp_error_t err;

    if (!tree || !out_data || !out_size) {
        return gp_set_error(GP_ERR_INVALID_ARG, "invalid tree_serialize arguments");
    }

    if (tree->count > 0) {
        sorted = (gp_tree_entry *)malloc(tree->count * sizeof(gp_tree_entry));
        if (!sorted) {
            return gp_set_error(GP_ERR_NOMEM, "out of memory sorting tree");
        }
        memcpy(sorted, tree->entries, tree->count * sizeof(gp_tree_entry));
        qsort(sorted, tree->count, sizeof(gp_tree_entry), gp_tree_entry_cmp);
    }

    for (i = 0; i < tree->count; i++) {
        if (!sorted[i].name || sorted[i].name[0] == '\0') {
            free(sorted);
            gp_buf_free(&buf);
            return gp_set_error(GP_ERR_INVALID_ARG, "tree entry has empty name");
        }
        err = gp_buf_printf(&buf, "%o %s", (unsigned)sorted[i].mode, sorted[i].name);
        if (err != GP_OK) goto fail;
        err = gp_buf_putc(&buf, '\0');
        if (err != GP_OK) goto fail;
        err = gp_buf_put(&buf, sorted[i].oid.raw, GP_OID_RAW_SIZE);
        if (err != GP_OK) goto fail;
    }

    free(sorted);
    *out_data = (uint8_t *)gp_buf_detach(&buf, out_size);
    if (!*out_data) {
        return gp_set_error(GP_ERR_NOMEM, "out of memory finalizing tree");
    }
    return GP_OK;

fail:
    free(sorted);
    gp_buf_free(&buf);
    return err;
}

GP_API const gp_tree_entry *gp_tree_find(const gp_tree *tree, const char *name) {
    size_t i;
    if (!tree || !name) return NULL;
    for (i = 0; i < tree->count; i++) {
        if (strcmp(tree->entries[i].name, name) == 0) {
            return &tree->entries[i];
        }
    }
    return NULL;
}

GP_API void gp_tree_free(gp_tree *tree) {
    size_t i;
    if (!tree) return;
    for (i = 0; i < tree->count; i++) {
        free(tree->entries[i].name);
    }
    free(tree->entries);
    tree->entries = NULL;
    tree->count = 0;
}

/* ============================================================================
 * Commit Objects
 * ============================================================================ */

GP_API gp_error_t gp_commit_parse(const void *data, size_t size, gp_commit_obj *out) {
    const char *p = (const char *)data;
    const char *end = p + size;
    bool has_tree = false, has_author = false, has_committer = false;
    size_t parent_cap = 0;
    gp_error_t err;

    if (!out || (size > 0 && !data)) {
        return gp_set_error(GP_ERR_INVALID_ARG, "invalid commit_parse arguments");
    }
    memset(out, 0, sizeof(*out));

    while (p < end) {
        const char *nl = (const char *)memchr(p, '\n', (size_t)(end - p));
        size_t line_len = nl ? (size_t)(nl - p) : (size_t)(end - p);

        /* Blank line separates headers from commit message */
        if (line_len == 0) {
            p = nl ? nl + 1 : end;
            break;
        }

        if (line_len == 45 && memcmp(p, "tree ", 5) == 0) {
            char hex[41];
            memcpy(hex, p + 5, 40);
            hex[40] = '\0';
            err = gp_oid_from_hex(&out->tree, hex);
            if (err != GP_OK) goto fail;
            has_tree = true;
        } else if (line_len == 47 && memcmp(p, "parent ", 7) == 0) {
            char hex[41];
            gp_oid parent_oid;
            memcpy(hex, p + 7, 40);
            hex[40] = '\0';
            err = gp_oid_from_hex(&parent_oid, hex);
            if (err != GP_OK) goto fail;

            if (out->parent_count == parent_cap) {
                size_t new_cap = parent_cap ? parent_cap * 2 : 4;
                gp_oid *tmp = (gp_oid *)realloc(out->parents, new_cap * sizeof(gp_oid));
                if (!tmp) {
                    err = gp_set_error(GP_ERR_NOMEM, "out of memory parsing commit parents");
                    goto fail;
                }
                out->parents = tmp;
                parent_cap = new_cap;
            }
            out->parents[out->parent_count++] = parent_oid;
        } else if (line_len > 7 && memcmp(p, "author ", 7) == 0) {
            gp_signature_free(&out->author);
            err = gp_parse_signature(p + 7, line_len - 7, &out->author);
            if (err != GP_OK) goto fail;
            has_author = true;
        } else if (line_len > 10 && memcmp(p, "committer ", 10) == 0) {
            gp_signature_free(&out->committer);
            err = gp_parse_signature(p + 10, line_len - 10, &out->committer);
            if (err != GP_OK) goto fail;
            has_committer = true;
        }
        /* Other headers (e.g., gpgsig, encoding) are safely ignored */

        p = nl ? nl + 1 : end;
    }

    if (!has_tree || !has_author || !has_committer) {
        err = gp_set_error(GP_ERR_CORRUPT, "commit missing required header(s)");
        goto fail;
    }

    out->message = gp_strndup_local(p, (size_t)(end - p));
    if (!out->message) {
        err = gp_set_error(GP_ERR_NOMEM, "out of memory copying commit message");
        goto fail;
    }
    return GP_OK;

fail:
    gp_commit_free(out);
    return err;
}

GP_API gp_error_t gp_commit_serialize(const gp_commit_obj *commit, uint8_t **out_data, size_t *out_size) {
    gp_buf buf = GP_BUF_INIT;
    char hex[GP_OID_HEX_SIZE];
    size_t i;
    gp_error_t err;

    if (!commit || !out_data || !out_size) {
        return gp_set_error(GP_ERR_INVALID_ARG, "invalid commit_serialize arguments");
    }

    gp_oid_to_hex(&commit->tree, hex);
    err = gp_buf_printf(&buf, "tree %s\n", hex);
    if (err != GP_OK) goto fail;

    for (i = 0; i < commit->parent_count; i++) {
        gp_oid_to_hex(&commit->parents[i], hex);
        err = gp_buf_printf(&buf, "parent %s\n", hex);
        if (err != GP_OK) goto fail;
    }

    err = gp_buf_puts(&buf, "author ");
    if (err != GP_OK) goto fail;
    err = gp_format_signature(&buf, &commit->author);
    if (err != GP_OK) goto fail;
    err = gp_buf_putc(&buf, '\n');
    if (err != GP_OK) goto fail;

    err = gp_buf_puts(&buf, "committer ");
    if (err != GP_OK) goto fail;
    err = gp_format_signature(&buf, &commit->committer);
    if (err != GP_OK) goto fail;
    err = gp_buf_puts(&buf, "\n\n");
    if (err != GP_OK) goto fail;

    if (commit->message) {
        err = gp_buf_puts(&buf, commit->message);
        if (err != GP_OK) goto fail;
    }

    *out_data = (uint8_t *)gp_buf_detach(&buf, out_size);
    if (!*out_data) {
        return gp_set_error(GP_ERR_NOMEM, "out of memory finalizing commit");
    }
    return GP_OK;

fail:
    gp_buf_free(&buf);
    return err;
}

GP_API void gp_commit_free(gp_commit_obj *commit) {
    if (!commit) return;
    free(commit->parents);
    commit->parents = NULL;
    commit->parent_count = 0;
    gp_signature_free(&commit->author);
    gp_signature_free(&commit->committer);
    free(commit->message);
    commit->message = NULL;
}

/* ============================================================================
 * Annotated Tag Objects
 * ============================================================================ */

GP_API gp_error_t gp_tag_parse(const void *data, size_t size, gp_tag_obj *out) {
    const char *p = (const char *)data;
    const char *end = p + size;
    bool has_object = false, has_type = false, has_tag = false;
    gp_error_t err;

    if (!out || (size > 0 && !data)) {
        return gp_set_error(GP_ERR_INVALID_ARG, "invalid tag_parse arguments");
    }
    memset(out, 0, sizeof(*out));

    while (p < end) {
        const char *nl = (const char *)memchr(p, '\n', (size_t)(end - p));
        size_t line_len = nl ? (size_t)(nl - p) : (size_t)(end - p);

        if (line_len == 0) {
            p = nl ? nl + 1 : end;
            break;
        }

        if (line_len == 47 && memcmp(p, "object ", 7) == 0) {
            char hex[41];
            memcpy(hex, p + 7, 40);
            hex[40] = '\0';
            err = gp_oid_from_hex(&out->target, hex);
            if (err != GP_OK) goto fail;
            has_object = true;
        } else if (line_len > 5 && memcmp(p, "type ", 5) == 0) {
            char tname[16];
            size_t tlen = line_len - 5;
            if (tlen >= sizeof(tname)) {
                err = gp_set_error(GP_ERR_CORRUPT, "invalid tag target type");
                goto fail;
            }
            memcpy(tname, p + 5, tlen);
            tname[tlen] = '\0';
            out->target_type = gp_object_type_from_name(tname);
            if (out->target_type == GP_OBJ_INVALID) {
                err = gp_set_error(GP_ERR_CORRUPT, "unknown tag target type '%s'", tname);
                goto fail;
            }
            has_type = true;
        } else if (line_len > 4 && memcmp(p, "tag ", 4) == 0) {
            free(out->name);
            out->name = gp_strndup_local(p + 4, line_len - 4);
            if (!out->name) {
                err = gp_set_error(GP_ERR_NOMEM, "out of memory copying tag name");
                goto fail;
            }
            has_tag = true;
        } else if (line_len > 7 && memcmp(p, "tagger ", 7) == 0) {
            gp_signature_free(&out->tagger);
            err = gp_parse_signature(p + 7, line_len - 7, &out->tagger);
            if (err != GP_OK) goto fail;
            out->has_tagger = true;
        }

        p = nl ? nl + 1 : end;
    }

    if (!has_object || !has_type || !has_tag) {
        err = gp_set_error(GP_ERR_CORRUPT, "tag missing required header(s)");
        goto fail;
    }

    out->message = gp_strndup_local(p, (size_t)(end - p));
    if (!out->message) {
        err = gp_set_error(GP_ERR_NOMEM, "out of memory copying tag message");
        goto fail;
    }
    return GP_OK;

fail:
    gp_tag_free(out);
    return err;
}

GP_API gp_error_t gp_tag_serialize(const gp_tag_obj *tag, uint8_t **out_data, size_t *out_size) {
    gp_buf buf = GP_BUF_INIT;
    char hex[GP_OID_HEX_SIZE];
    gp_error_t err;

    if (!tag || !tag->name || tag->target_type == GP_OBJ_INVALID || !out_data || !out_size) {
        return gp_set_error(GP_ERR_INVALID_ARG, "invalid tag_serialize arguments");
    }

    gp_oid_to_hex(&tag->target, hex);
    err = gp_buf_printf(&buf, "object %s\ntype %s\ntag %s\n",
                        hex, gp_object_type_name(tag->target_type), tag->name);
    if (err != GP_OK) goto fail;

    if (tag->has_tagger) {
        err = gp_buf_puts(&buf, "tagger ");
        if (err != GP_OK) goto fail;
        err = gp_format_signature(&buf, &tag->tagger);
        if (err != GP_OK) goto fail;
        err = gp_buf_putc(&buf, '\n');
        if (err != GP_OK) goto fail;
    }

    err = gp_buf_putc(&buf, '\n');
    if (err != GP_OK) goto fail;
    if (tag->message) {
        err = gp_buf_puts(&buf, tag->message);
        if (err != GP_OK) goto fail;
    }

    *out_data = (uint8_t *)gp_buf_detach(&buf, out_size);
    if (!*out_data) {
        return gp_set_error(GP_ERR_NOMEM, "out of memory finalizing tag");
    }
    return GP_OK;

fail:
    gp_buf_free(&buf);
    return err;
}

GP_API void gp_tag_free(gp_tag_obj *tag) {
    if (!tag) return;
    free(tag->name);
    tag->name = NULL;
    gp_signature_free(&tag->tagger);
    tag->has_tagger = false;
    free(tag->message);
    tag->message = NULL;
}
/* --- END src/object.c --- */

/* --- BEGIN src/config.c --- */
#include <ctype.h>
#include <stdlib.h>
#include <string.h>

static char *gp_cfg_strdup(const char *s) {
    size_t n;
    char *copy;
    if (!s) return NULL;
    n = strlen(s);
    copy = (char *)malloc(n + 1);
    if (!copy) return NULL;
    memcpy(copy, s, n + 1);
    return copy;
}

static char *gp_cfg_strdup_lower(const char *s, size_t n) {
    char *copy = (char *)malloc(n + 1);
    size_t i;
    if (!copy) return NULL;
    for (i = 0; i < n; i++) {
        copy[i] = (char)tolower((unsigned char)s[i]);
    }
    copy[n] = '\0';
    return copy;
}

static int gp_strcasecmp_local(const char *a, const char *b) {
    while (*a && *b) {
        int ca = tolower((unsigned char)*a);
        int cb = tolower((unsigned char)*b);
        if (ca != cb) return ca - cb;
        a++;
        b++;
    }
    return tolower((unsigned char)*a) - tolower((unsigned char)*b);
}

static bool gp_cfg_entry_matches(
    const gp_config_entry *e,
    const char *section,
    const char *subsection,
    const char *key
) {
    if (gp_strcasecmp_local(e->section, section) != 0) return false;
    if (gp_strcasecmp_local(e->key, key) != 0) return false;
    if (!e->subsection && !subsection) return true;
    if (!e->subsection || !subsection) return false;
    return strcmp(e->subsection, subsection) == 0;
}

GP_API void gp_config_init(gp_config *cfg) {
    if (!cfg) return;
    cfg->entries = NULL;
    cfg->count = 0;
    cfg->cap = 0;
}

GP_API void gp_config_free(gp_config *cfg) {
    size_t i;
    if (!cfg) return;
    for (i = 0; i < cfg->count; i++) {
        free(cfg->entries[i].section);
        free(cfg->entries[i].subsection);
        free(cfg->entries[i].key);
        free(cfg->entries[i].value);
    }
    free(cfg->entries);
    cfg->entries = NULL;
    cfg->count = 0;
    cfg->cap = 0;
}

static gp_error_t gp_cfg_append_raw(
    gp_config  *cfg,
    const char *section,
    const char *subsection,
    const char *key,
    const char *value
) {
    gp_config_entry *e;
    if (cfg->count == cfg->cap) {
        size_t new_cap = cfg->cap ? cfg->cap * 2 : 16;
        gp_config_entry *tmp = (gp_config_entry *)realloc(cfg->entries, new_cap * sizeof(gp_config_entry));
        if (!tmp) {
            return gp_set_error(GP_ERR_NOMEM, "out of memory growing config");
        }
        cfg->entries = tmp;
        cfg->cap = new_cap;
    }

    e = &cfg->entries[cfg->count];
    e->section = gp_cfg_strdup_lower(section, strlen(section));
    e->subsection = subsection ? gp_cfg_strdup(subsection) : NULL;
    e->key = gp_cfg_strdup_lower(key, strlen(key));
    e->value = gp_cfg_strdup(value ? value : "");

    if (!e->section || (subsection && !e->subsection) || !e->key || !e->value) {
        free(e->section);
        free(e->subsection);
        free(e->key);
        free(e->value);
        return gp_set_error(GP_ERR_NOMEM, "out of memory copying config entry");
    }

    cfg->count++;
    return GP_OK;
}

GP_API gp_error_t gp_config_parse(const char *text, size_t len, gp_config *cfg) {
    const char *p = text;
    const char *end = text + len;
    char *cur_section = NULL;
    char *cur_subsection = NULL;
    gp_error_t err = GP_OK;

    if (!cfg || (len > 0 && !text)) {
        return gp_set_error(GP_ERR_INVALID_ARG, "invalid config_parse arguments");
    }

    while (p < end) {
        const char *nl = (const char *)memchr(p, '\n', (size_t)(end - p));
        const char *line_end = nl ? nl : end;
        const char *s = p;

        if (line_end > s && *(line_end - 1) == '\r') {
            line_end--;
        }
        while (s < line_end && (*s == ' ' || *s == '\t')) s++;

        if (s == line_end || *s == '#' || *s == ';') {
            p = nl ? nl + 1 : end;
            continue;
        }

        if (*s == '[') {
            /* Section header: [section] or [section "subsection"] */
            const char *close = (const char *)memchr(s + 1, ']', (size_t)(line_end - (s + 1)));
            const char *sec_start = s + 1;
            const char *sec_end;
            const char *quote;

            if (!close) {
                err = gp_set_error(GP_ERR_CORRUPT, "unterminated config section header");
                goto cleanup;
            }

            free(cur_section);
            free(cur_subsection);
            cur_section = NULL;
            cur_subsection = NULL;

            quote = (const char *)memchr(sec_start, '"', (size_t)(close - sec_start));
            if (quote) {
                gp_buf sub = GP_BUF_INIT;
                const char *q = quote + 1;
                sec_end = quote;
                while (sec_end > sec_start && (sec_end[-1] == ' ' || sec_end[-1] == '\t')) {
                    sec_end--;
                }
                while (q < close && *q != '"') {
                    if (*q == '\\' && q + 1 < close) {
                        q++;
                    }
                    err = gp_buf_putc(&sub, *q++);
                    if (err != GP_OK) {
                        gp_buf_free(&sub);
                        goto cleanup;
                    }
                }
                cur_subsection = gp_buf_detach(&sub, NULL);
            } else {
                sec_end = close;
                while (sec_end > sec_start && (sec_end[-1] == ' ' || sec_end[-1] == '\t')) {
                    sec_end--;
                }
            }

            cur_section = gp_cfg_strdup_lower(sec_start, (size_t)(sec_end - sec_start));
            if (!cur_section) {
                err = gp_set_error(GP_ERR_NOMEM, "out of memory parsing section");
                goto cleanup;
            }
        } else if (cur_section) {
            /* key = value  OR  boolean key without '=' */
            const char *eq = (const char *)memchr(s, '=', (size_t)(line_end - s));
            const char *key_end;
            char *key = NULL;
            gp_buf val = GP_BUF_INIT;

            if (eq) {
                const char *v = eq + 1;
                bool in_quotes = false;
                key_end = eq;
                while (key_end > s && (key_end[-1] == ' ' || key_end[-1] == '\t')) {
                    key_end--;
                }
                key = gp_cfg_strdup_lower(s, (size_t)(key_end - s));
                if (!key) {
                    err = gp_set_error(GP_ERR_NOMEM, "out of memory parsing key");
                    goto cleanup;
                }

                while (v < line_end && (*v == ' ' || *v == '\t')) v++;
                while (v < line_end) {
                    if (!in_quotes && (*v == '#' || *v == ';')) {
                        break;
                    }
                    if (*v == '"') {
                        in_quotes = !in_quotes;
                        v++;
                        continue;
                    }
                    if (*v == '\\' && v + 1 < line_end) {
                        v++;
                        switch (*v) {
                            case 'n':  err = gp_buf_putc(&val, '\n'); break;
                            case 't':  err = gp_buf_putc(&val, '\t'); break;
                            case 'b':  err = gp_buf_putc(&val, '\b'); break;
                            default:   err = gp_buf_putc(&val, *v);   break;
                        }
                        if (err != GP_OK) { free(key); gp_buf_free(&val); goto cleanup; }
                        v++;
                        continue;
                    }
                    err = gp_buf_putc(&val, *v++);
                    if (err != GP_OK) { free(key); gp_buf_free(&val); goto cleanup; }
                }

                /* Trim trailing unquoted whitespace */
                while (val.len > 0 && (val.data[val.len - 1] == ' ' || val.data[val.len - 1] == '\t')) {
                    val.data[--val.len] = '\0';
                }

                err = gp_cfg_append_raw(cfg, cur_section, cur_subsection, key, val.data ? val.data : "");
                free(key);
                gp_buf_free(&val);
                if (err != GP_OK) goto cleanup;
            } else {
                /* Implicit boolean true */
                key_end = line_end;
                while (key_end > s && (key_end[-1] == ' ' || key_end[-1] == '\t')) {
                    key_end--;
                }
                key = gp_cfg_strdup_lower(s, (size_t)(key_end - s));
                if (!key) {
                    err = gp_set_error(GP_ERR_NOMEM, "out of memory parsing boolean key");
                    goto cleanup;
                }
                err = gp_cfg_append_raw(cfg, cur_section, cur_subsection, key, "true");
                free(key);
                if (err != GP_OK) goto cleanup;
            }
        }

        p = nl ? nl + 1 : end;
    }

cleanup:
    free(cur_section);
    free(cur_subsection);
    return err;
}

GP_API gp_error_t gp_config_load(const char *path, gp_config *cfg) {
    gp_buf raw = GP_BUF_INIT;
    gp_error_t err;

    if (!path || !cfg) {
        return gp_set_error(GP_ERR_INVALID_ARG, "invalid config_load arguments");
    }

    gp_config_init(cfg);
    err = gp_fs_read_file(path, &raw);
    if (err != GP_OK) {
        gp_buf_free(&raw);
        return err;
    }

    err = gp_config_parse(raw.data, raw.len, cfg);
    gp_buf_free(&raw);
    if (err != GP_OK) {
        gp_config_free(cfg);
    }
    return err;
}

GP_API gp_error_t gp_config_save(const char *path, const gp_config *cfg) {
    gp_buf out = GP_BUF_INIT;
    gp_lockfile lock = GP_LOCKFILE_INIT;
    bool *written = NULL;
    size_t i, j;
    gp_error_t err = GP_OK;

    if (!path || !cfg) {
        return gp_set_error(GP_ERR_INVALID_ARG, "invalid config_save arguments");
    }

    if (cfg->count > 0) {
        written = (bool *)calloc(cfg->count, sizeof(bool));
        if (!written) {
            return gp_set_error(GP_ERR_NOMEM, "out of memory saving config");
        }
    }

    for (i = 0; i < cfg->count; i++) {
        const gp_config_entry *sec = &cfg->entries[i];
        if (written[i]) continue;

        if (sec->subsection) {
            err = gp_buf_printf(&out, "[%s \"%s\"]\n", sec->section, sec->subsection);
        } else {
            err = gp_buf_printf(&out, "[%s]\n", sec->section);
        }
        if (err != GP_OK) goto cleanup;

        for (j = i; j < cfg->count; j++) {
            const gp_config_entry *e = &cfg->entries[j];
            if (written[j]) continue;
            if (strcmp(e->section, sec->section) != 0) continue;
            if ((e->subsection == NULL) != (sec->subsection == NULL)) continue;
            if (e->subsection && strcmp(e->subsection, sec->subsection) != 0) continue;

            err = gp_buf_printf(&out, "\t%s = %s\n", e->key, e->value);
            if (err != GP_OK) goto cleanup;
            written[j] = true;
        }
    }

    err = gp_lockfile_acquire(&lock, path);
    if (err != GP_OK) goto cleanup;
    err = gp_lockfile_write(&lock, out.data ? out.data : "", out.len);
    if (err != GP_OK) {
        gp_lockfile_rollback(&lock);
        goto cleanup;
    }
    err = gp_lockfile_commit(&lock);

cleanup:
    free(written);
    gp_buf_free(&out);
    return err;
}

GP_API const char *gp_config_get(
    const gp_config *cfg,
    const char      *section,
    const char      *subsection,
    const char      *key
) {
    const char *result = NULL;
    size_t i;
    if (!cfg || !section || !key) return NULL;
    for (i = 0; i < cfg->count; i++) {
        if (gp_cfg_entry_matches(&cfg->entries[i], section, subsection, key)) {
            result = cfg->entries[i].value;
        }
    }
    return result;
}

GP_API bool gp_config_get_bool(
    const gp_config *cfg,
    const char      *section,
    const char      *subsection,
    const char      *key,
    bool             default_val
) {
    const char *val = gp_config_get(cfg, section, subsection, key);
    if (!val) return default_val;
    if (gp_strcasecmp_local(val, "true") == 0 ||
        gp_strcasecmp_local(val, "yes") == 0 ||
        gp_strcasecmp_local(val, "on") == 0 ||
        strcmp(val, "1") == 0) {
        return true;
    }
    if (gp_strcasecmp_local(val, "false") == 0 ||
        gp_strcasecmp_local(val, "no") == 0 ||
        gp_strcasecmp_local(val, "off") == 0 ||
        strcmp(val, "0") == 0) {
        return false;
    }
    return default_val;
}

GP_API gp_error_t gp_config_set(
    gp_config  *cfg,
    const char *section,
    const char *subsection,
    const char *key,
    const char *value
) {
    size_t i;
    if (!cfg || !section || !key || !value) {
        return gp_set_error(GP_ERR_INVALID_ARG, "invalid config_set arguments");
    }

    for (i = 0; i < cfg->count; i++) {
        if (gp_cfg_entry_matches(&cfg->entries[i], section, subsection, key)) {
            char *copy = gp_cfg_strdup(value);
            if (!copy) return gp_set_error(GP_ERR_NOMEM, "out of memory updating config value");
            free(cfg->entries[i].value);
            cfg->entries[i].value = copy;
            return GP_OK;
        }
    }

    return gp_cfg_append_raw(cfg, section, subsection, key, value);
}

GP_API gp_error_t gp_config_unset(
    gp_config  *cfg,
    const char *section,
    const char *subsection,
    const char *key
) {
    size_t i;
    bool removed = false;
    if (!cfg || !section || !key) {
        return gp_set_error(GP_ERR_INVALID_ARG, "invalid config_unset arguments");
    }

    for (i = 0; i < cfg->count; ) {
        if (gp_cfg_entry_matches(&cfg->entries[i], section, subsection, key)) {
            free(cfg->entries[i].section);
            free(cfg->entries[i].subsection);
            free(cfg->entries[i].key);
            free(cfg->entries[i].value);
            if (i + 1 < cfg->count) {
                memmove(&cfg->entries[i], &cfg->entries[i + 1],
                        (cfg->count - i - 1) * sizeof(gp_config_entry));
            }
            cfg->count--;
            removed = true;
        } else {
            i++;
        }
    }
    return removed ? GP_OK : GP_ERR_NOT_FOUND;
}
/* --- END src/config.c --- */

/* --- BEGIN src/repo.c --- */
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
/* --- END src/repo.c --- */

/* --- BEGIN src/ref.c --- */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static char *gp_ref_strdup(const char *s) {
    size_t n;
    char *copy;
    if (!s) return NULL;
    n = strlen(s);
    copy = (char *)malloc(n + 1);
    if (!copy) return NULL;
    memcpy(copy, s, n + 1);
    return copy;
}

GP_API void gp_ref_free(gp_ref *ref) {
    if (!ref) return;
    free(ref->name);
    free(ref->symref_target);
    memset(ref, 0, sizeof(*ref));
}

GP_API void gp_ref_list_free(char **names, size_t count) {
    size_t i;
    if (!names) return;
    for (i = 0; i < count; i++) {
        free(names[i]);
    }
    free(names);
}

static gp_error_t gp_ref_lookup_packed(const gp_repo *repo, const char *name, gp_oid *out_oid) {
    gp_buf path = GP_BUF_INIT;
    gp_buf content = GP_BUF_INIT;
    const char *p, *end;
    gp_error_t err;

    err = gp_path_join(&path, repo->git_dir, "packed-refs");
    if (err != GP_OK) goto cleanup;

    if (!gp_fs_is_file(path.data)) {
        err = GP_ERR_NOT_FOUND;
        goto cleanup;
    }

    err = gp_fs_read_file(path.data, &content);
    if (err != GP_OK) goto cleanup;

    p = content.data;
    end = content.data + content.len;
    err = GP_ERR_NOT_FOUND;

    while (p < end) {
        const char *nl = (const char *)memchr(p, '\n', (size_t)(end - p));
        const char *line_end = nl ? nl : end;
        size_t line_len;

        if (line_end > p && *(line_end - 1) == '\r') line_end--;
        line_len = (size_t)(line_end - p);

        if (line_len > 41 && p[0] != '#' && p[0] != '^' && p[40] == ' ') {
            size_t ref_len = line_len - 41;
            if (ref_len == strlen(name) && memcmp(p + 41, name, ref_len) == 0) {
                char hex[41];
                memcpy(hex, p, 40);
                hex[40] = '\0';
                err = gp_oid_from_hex(out_oid, hex);
                break;
            }
        }
        p = nl ? nl + 1 : end;
    }

cleanup:
    gp_buf_free(&path);
    gp_buf_free(&content);
    return err;
}

GP_API gp_error_t gp_ref_lookup(const gp_repo *repo, const char *name, gp_ref *out) {
    gp_buf path = GP_BUF_INIT;
    gp_buf content = GP_BUF_INIT;
    gp_error_t err;

    if (!repo || !name || name[0] == '\0' || !out) {
        return gp_set_error(GP_ERR_INVALID_ARG, "invalid ref_lookup arguments");
    }
    memset(out, 0, sizeof(*out));

    err = gp_path_join(&path, repo->git_dir, name);
    if (err != GP_OK) goto cleanup;

    if (gp_fs_is_file(path.data)) {
        size_t len;
        err = gp_fs_read_file(path.data, &content);
        if (err != GP_OK) goto cleanup;

        len = content.len;
        while (len > 0 && (content.data[len - 1] == '\n' ||
                           content.data[len - 1] == '\r' ||
                           content.data[len - 1] == ' ')) {
            content.data[--len] = '\0';
        }

        out->name = gp_ref_strdup(name);
        if (!out->name) {
            err = gp_set_error(GP_ERR_NOMEM, "out of memory copying ref name");
            goto cleanup;
        }

        if (len >= 5 && memcmp(content.data, "ref:", 4) == 0) {
            const char *t = content.data + 4;
            while (*t == ' ' || *t == '\t') t++;
            out->type = GP_REF_SYMBOLIC;
            out->symref_target = gp_ref_strdup(t);
            if (!out->symref_target) {
                gp_ref_free(out);
                err = gp_set_error(GP_ERR_NOMEM, "out of memory copying symref target");
                goto cleanup;
            }
            err = GP_OK;
        } else if (len == 40) {
            out->type = GP_REF_DIRECT;
            err = gp_oid_from_hex(&out->oid, content.data);
            if (err != GP_OK) {
                gp_ref_free(out);
                goto cleanup;
            }
        } else {
            gp_ref_free(out);
            err = gp_set_error(GP_ERR_CORRUPT, "corrupt ref '%s'", name);
        }
        goto cleanup;
    }

    /* Fall back to packed-refs */
    err = gp_ref_lookup_packed(repo, name, &out->oid);
    if (err == GP_OK) {
        out->name = gp_ref_strdup(name);
        if (!out->name) {
            err = gp_set_error(GP_ERR_NOMEM, "out of memory copying packed ref name");
            goto cleanup;
        }
        out->type = GP_REF_DIRECT;
    } else if (err == GP_ERR_NOT_FOUND) {
        err = gp_set_error(GP_ERR_NOT_FOUND, "reference not found: %s", name);
    }

cleanup:
    gp_buf_free(&path);
    gp_buf_free(&content);
    return err;
}

GP_API gp_error_t gp_ref_resolve(const gp_repo *repo, const char *name, gp_oid *out_oid) {
    gp_buf current = GP_BUF_INIT;
    gp_error_t err;
    int depth;

    if (!repo || !name || !out_oid) {
        return gp_set_error(GP_ERR_INVALID_ARG, "invalid ref_resolve arguments");
    }

    err = gp_buf_puts(&current, name);
    if (err != GP_OK) return err;

    for (depth = 0; depth < 16; depth++) {
        gp_ref ref;
        err = gp_ref_lookup(repo, current.data, &ref);
        if (err != GP_OK) {
            gp_buf_free(&current);
            return err;
        }
        if (ref.type == GP_REF_DIRECT) {
            *out_oid = ref.oid;
            gp_ref_free(&ref);
            gp_buf_free(&current);
            return GP_OK;
        }
        gp_buf_clear(&current);
        err = gp_buf_puts(&current, ref.symref_target);
        gp_ref_free(&ref);
        if (err != GP_OK) {
            gp_buf_free(&current);
            return err;
        }
    }

    gp_buf_free(&current);
    return gp_set_error(GP_ERR_CORRUPT, "symbolic ref loop detected for '%s'", name);
}

/* Peel annotated tags to reach the underlying commit */
static gp_error_t gp_peel_to_commit(const gp_repo *repo, gp_oid *oid) {
    int depth;
    for (depth = 0; depth < 16; depth++) {
        gp_raw_object raw;
        gp_error_t err = gp_odb_read(repo->objects_dir, oid, &raw);
        if (err != GP_OK) return err;

        if (raw.type == GP_OBJ_COMMIT) {
            gp_raw_object_free(&raw);
            return GP_OK;
        }
        if (raw.type == GP_OBJ_TAG) {
            gp_tag_obj tag;
            err = gp_tag_parse(raw.data, raw.size, &tag);
            gp_raw_object_free(&raw);
            if (err != GP_OK) return err;
            *oid = tag.target;
            gp_tag_free(&tag);
            continue;
        }
        gp_raw_object_free(&raw);
        return gp_set_error(GP_ERR_INVALID_ARG, "object is not a commit or tag");
    }
    return gp_set_error(GP_ERR_CORRUPT, "tag peeling loop detected");
}

static gp_error_t gp_step_parent(const gp_repo *repo, gp_oid *oid, size_t parent_index) {
    gp_raw_object raw;
    gp_commit_obj commit;
    gp_error_t err;

    err = gp_peel_to_commit(repo, oid);
    if (err != GP_OK) return err;

    err = gp_odb_read(repo->objects_dir, oid, &raw);
    if (err != GP_OK) return err;

    err = gp_commit_parse(raw.data, raw.size, &commit);
    gp_raw_object_free(&raw);
    if (err != GP_OK) return err;

    if (parent_index >= commit.parent_count) {
        gp_commit_free(&commit);
        return gp_set_error(GP_ERR_NOT_FOUND, "commit has no parent #%zu", parent_index + 1);
    }

    *oid = commit.parents[parent_index];
    gp_commit_free(&commit);
    return GP_OK;
}

GP_API gp_error_t gp_ref_dwim(const gp_repo *repo, const char *spec, gp_oid *out_oid) {
    const char *suffix;
    gp_buf base = GP_BUF_INIT;
    gp_buf candidate = GP_BUF_INIT;
    gp_oid oid;
    gp_error_t err;

    if (!repo || !spec || spec[0] == '\0' || !out_oid) {
        return gp_set_error(GP_ERR_INVALID_ARG, "invalid ref_dwim arguments");
    }

    /* Split base from ~N / ^ suffixes */
    suffix = spec;
    while (*suffix && *suffix != '~' && *suffix != '^') {
        suffix++;
    }

    err = gp_buf_put(&base, spec, (size_t)(suffix - spec));
    if (err != GP_OK) goto cleanup;

    /* 1. Direct 40-hex OID */
    if (base.len == 40 && gp_oid_from_hex(&oid, base.data) == GP_OK) {
        err = GP_OK;
    } else {
        /* 2. Try standard Git ref lookup order */
        static const char *const prefixes[] = {
            "",
            "refs/",
            "refs/tags/",
            "refs/heads/",
            "refs/remotes/"
        };
        size_t i;
        err = GP_ERR_NOT_FOUND;
        for (i = 0; i < sizeof(prefixes) / sizeof(prefixes[0]); i++) {
            gp_buf_clear(&candidate);
            err = gp_buf_printf(&candidate, "%s%s", prefixes[i], base.data);
            if (err != GP_OK) goto cleanup;
            if (gp_ref_resolve(repo, candidate.data, &oid) == GP_OK) {
                err = GP_OK;
                break;
            }
            err = GP_ERR_NOT_FOUND;
        }
    }

    if (err != GP_OK) {
        err = gp_set_error(GP_ERR_NOT_FOUND, "cannot resolve revision '%s'", spec);
        goto cleanup;
    }

    /* Apply ~N and ^ parent modifiers */
    while (*suffix) {
        if (*suffix == '~') {
            unsigned long steps = 1;
            suffix++;
            if (*suffix >= '0' && *suffix <= '9') {
                char *endptr = NULL;
                steps = strtoul(suffix, &endptr, 10);
                suffix = endptr;
            }
            while (steps-- > 0) {
                err = gp_step_parent(repo, &oid, 0);
                if (err != GP_OK) goto cleanup;
            }
        } else if (*suffix == '^') {
            unsigned long pnum = 1;
            suffix++;
            if (*suffix >= '0' && *suffix <= '9') {
                char *endptr = NULL;
                pnum = strtoul(suffix, &endptr, 10);
                suffix = endptr;
            }
            if (pnum == 0) {
                err = gp_peel_to_commit(repo, &oid);
                if (err != GP_OK) goto cleanup;
            } else {
                err = gp_step_parent(repo, &oid, (size_t)(pnum - 1));
                if (err != GP_OK) goto cleanup;
            }
        } else {
            err = gp_set_error(GP_ERR_INVALID_ARG, "invalid revision suffix in '%s'", spec);
            goto cleanup;
        }
    }

    *out_oid = oid;
    err = GP_OK;

cleanup:
    gp_buf_free(&base);
    gp_buf_free(&candidate);
    return err;
}

static gp_error_t gp_append_reflog(
    const gp_repo      *repo,
    const char         *ref_name,
    const gp_oid       *old_oid,
    const gp_oid       *new_oid,
    const char         *msg,
    const gp_signature *sig
) {
    gp_buf logs_dir = GP_BUF_INIT;
    gp_buf log_path = GP_BUF_INIT;
    gp_buf dir = GP_BUF_INIT;
    gp_buf line = GP_BUF_INIT;
    char old_hex[GP_OID_HEX_SIZE];
    char new_hex[GP_OID_HEX_SIZE];
    const char *name = (sig && sig->name) ? sig->name : "gitport";
    const char *email = (sig && sig->email) ? sig->email : "gitport@localhost";
    int64_t ts = (sig && sig->time != 0) ? sig->time : gp_time_now_utc();
    int32_t tz = sig ? sig->tz_offset_minutes : 0;
    char sign = '+';
    int hh, mm;
    FILE *fp = NULL;
    gp_error_t err;

    if (tz < 0) {
        sign = '-';
        tz = -tz;
    }
    hh = (int)(tz / 60);
    mm = (int)(tz % 60);

    gp_oid_to_hex(old_oid, old_hex);
    gp_oid_to_hex(new_oid, new_hex);

    err = gp_path_join(&logs_dir, repo->git_dir, "logs");
    if (err != GP_OK) goto cleanup;
    err = gp_path_join(&log_path, logs_dir.data, ref_name);
    if (err != GP_OK) goto cleanup;
    err = gp_path_dirname(&dir, log_path.data);
    if (err != GP_OK) goto cleanup;
    err = gp_fs_mkdir_p(dir.data);
    if (err != GP_OK) goto cleanup;

    err = gp_buf_printf(&line, "%s %s %s <%s> %lld %c%02d%02d\t%s\n",
                        old_hex, new_hex, name, email, (long long)ts, sign, hh, mm, msg);
    if (err != GP_OK) goto cleanup;

    fp = fopen(log_path.data, "ab");
    if (!fp) {
        err = gp_set_error(GP_ERR_IO, "cannot open reflog %s", log_path.data);
        goto cleanup;
    }
    if (fwrite(line.data, 1, line.len, fp) != line.len) {
        fclose(fp);
        err = gp_set_error(GP_ERR_IO, "failed writing reflog %s", log_path.data);
        goto cleanup;
    }
    fclose(fp);
    err = GP_OK;

cleanup:
    gp_buf_free(&logs_dir);
    gp_buf_free(&log_path);
    gp_buf_free(&dir);
    gp_buf_free(&line);
    return err;
}

GP_API gp_error_t gp_ref_write_direct(
    const gp_repo      *repo,
    const char         *name,
    const gp_oid       *oid,
    const char         *reflog_msg,
    const gp_signature *sig
) {
    gp_buf path = GP_BUF_INIT;
    gp_lockfile lock = GP_LOCKFILE_INIT;
    gp_oid old_oid;
    char hex_line[GP_OID_HEX_SIZE + 1];
    gp_error_t err;

    if (!repo || !name || name[0] == '\0' || !oid) {
        return gp_set_error(GP_ERR_INVALID_ARG, "invalid ref_write_direct arguments");
    }

    memset(&old_oid, 0, sizeof(old_oid));
    (void)gp_ref_resolve(repo, name, &old_oid);

    err = gp_path_join(&path, repo->git_dir, name);
    if (err != GP_OK) goto cleanup;

    gp_oid_to_hex(oid, hex_line);
    hex_line[40] = '\n';
    hex_line[41] = '\0';

    err = gp_lockfile_acquire(&lock, path.data);
    if (err != GP_OK) goto cleanup;
    err = gp_lockfile_write(&lock, hex_line, 41);
    if (err != GP_OK) {
        gp_lockfile_rollback(&lock);
        goto cleanup;
    }
    err = gp_lockfile_commit(&lock);
    if (err != GP_OK) goto cleanup;

    if (reflog_msg) {
        err = gp_append_reflog(repo, name, &old_oid, oid, reflog_msg, sig);
    }

cleanup:
    gp_buf_free(&path);
    return err;
}

GP_API gp_error_t gp_ref_write_symbolic(
    const gp_repo *repo,
    const char    *name,
    const char    *target
) {
    gp_buf path = GP_BUF_INIT;
    gp_buf content = GP_BUF_INIT;
    gp_lockfile lock = GP_LOCKFILE_INIT;
    gp_error_t err;

    if (!repo || !name || name[0] == '\0' || !target || target[0] == '\0') {
        return gp_set_error(GP_ERR_INVALID_ARG, "invalid ref_write_symbolic arguments");
    }

    err = gp_path_join(&path, repo->git_dir, name);
    if (err != GP_OK) goto cleanup;
    err = gp_buf_printf(&content, "ref: %s\n", target);
    if (err != GP_OK) goto cleanup;

    err = gp_lockfile_acquire(&lock, path.data);
    if (err != GP_OK) goto cleanup;
    err = gp_lockfile_write(&lock, content.data, content.len);
    if (err != GP_OK) {
        gp_lockfile_rollback(&lock);
        goto cleanup;
    }
    err = gp_lockfile_commit(&lock);

cleanup:
    gp_buf_free(&path);
    gp_buf_free(&content);
    return err;
}

GP_API gp_error_t gp_ref_delete(const gp_repo *repo, const char *name) {
    gp_buf path = GP_BUF_INIT;
    gp_buf packed_path = GP_BUF_INIT;
    gp_buf packed_in = GP_BUF_INIT;
    gp_buf packed_out = GP_BUF_INIT;
    bool deleted = false;
    gp_error_t err = GP_OK;

    if (!repo || !name || name[0] == '\0') {
        return gp_set_error(GP_ERR_INVALID_ARG, "invalid ref_delete arguments");
    }

    err = gp_path_join(&path, repo->git_dir, name);
    if (err != GP_OK) goto cleanup;

    if (gp_fs_is_file(path.data)) {
        err = gp_fs_remove(path.data);
        if (err != GP_OK) goto cleanup;
        deleted = true;
    }

    /* Also remove from packed-refs if present */
    err = gp_path_join(&packed_path, repo->git_dir, "packed-refs");
    if (err != GP_OK) goto cleanup;

    if (gp_fs_is_file(packed_path.data)) {
        bool found_in_packed = false;
        bool skip_peeled = false;
        const char *p, *end;

        err = gp_fs_read_file(packed_path.data, &packed_in);
        if (err != GP_OK) goto cleanup;

        p = packed_in.data;
        end = packed_in.data + packed_in.len;
        while (p < end) {
            const char *nl = (const char *)memchr(p, '\n', (size_t)(end - p));
            const char *line_end = nl ? nl : end;
            size_t line_len = (size_t)(line_end - p);
            size_t trimmed_len = line_len;
            if (trimmed_len > 0 && p[trimmed_len - 1] == '\r') trimmed_len--;

            if (skip_peeled && trimmed_len > 0 && p[0] == '^') {
                skip_peeled = false;
                p = nl ? nl + 1 : end;
                continue;
            }
            skip_peeled = false;

            if (trimmed_len > 41 && p[0] != '#' && p[0] != '^' && p[40] == ' ') {
                size_t rlen = trimmed_len - 41;
                if (rlen == strlen(name) && memcmp(p + 41, name, rlen) == 0) {
                    found_in_packed = true;
                    skip_peeled = true;
                    p = nl ? nl + 1 : end;
                    continue;
                }
            }

            err = gp_buf_put(&packed_out, p, nl ? (size_t)(nl - p + 1) : line_len);
            if (err != GP_OK) goto cleanup;
            p = nl ? nl + 1 : end;
        }

        if (found_in_packed) {
            gp_lockfile lock = GP_LOCKFILE_INIT;
            err = gp_lockfile_acquire(&lock, packed_path.data);
            if (err != GP_OK) goto cleanup;
            err = gp_lockfile_write(&lock, packed_out.data ? packed_out.data : "", packed_out.len);
            if (err != GP_OK) {
                gp_lockfile_rollback(&lock);
                goto cleanup;
            }
            err = gp_lockfile_commit(&lock);
            if (err != GP_OK) goto cleanup;
            deleted = true;
        }
    }

    err = deleted ? GP_OK : gp_set_error(GP_ERR_NOT_FOUND, "reference not found: %s", name);

cleanup:
    gp_buf_free(&path);
    gp_buf_free(&packed_path);
    gp_buf_free(&packed_in);
    gp_buf_free(&packed_out);
    return err;
}

/* --- Reference Listing --- */

typedef struct gp_ref_list_ctx {
    char **items;
    size_t count;
    size_t cap;
    const char *prefix;
    size_t prefix_len;
} gp_ref_list_ctx;

static gp_error_t gp_ref_list_add_unique(gp_ref_list_ctx *ctx, const char *name) {
    size_t i;
    if (ctx->prefix_len > 0 && strncmp(name, ctx->prefix, ctx->prefix_len) != 0) {
        return GP_OK;
    }
    for (i = 0; i < ctx->count; i++) {
        if (strcmp(ctx->items[i], name) == 0) return GP_OK;
    }
    if (ctx->count == ctx->cap) {
        size_t new_cap = ctx->cap ? ctx->cap * 2 : 16;
        char **tmp = (char **)realloc(ctx->items, new_cap * sizeof(char *));
        if (!tmp) return gp_set_error(GP_ERR_NOMEM, "out of memory listing refs");
        ctx->items = tmp;
        ctx->cap = new_cap;
    }
    ctx->items[ctx->count] = gp_ref_strdup(name);
    if (!ctx->items[ctx->count]) {
        return gp_set_error(GP_ERR_NOMEM, "out of memory copying ref name");
    }
    ctx->count++;
    return GP_OK;
}

typedef struct gp_walk_refs_state {
    gp_ref_list_ctx *list;
    const char      *fs_dir;
    const char      *ref_prefix;
} gp_walk_refs_state;

static gp_error_t gp_walk_refs_dir(gp_ref_list_ctx *list, const char *fs_dir, const char *ref_prefix);

static gp_error_t gp_walk_refs_cb(const char *name, bool is_dir, void *payload) {
    gp_walk_refs_state *st = (gp_walk_refs_state *)payload;
    gp_buf child_fs = GP_BUF_INIT;
    gp_buf child_ref = GP_BUF_INIT;
    gp_error_t err;

    /* Skip lockfiles */
    size_t nlen = strlen(name);
    if (nlen > 5 && strcmp(name + nlen - 5, ".lock") == 0) {
        return GP_OK;
    }

    err = gp_path_join(&child_fs, st->fs_dir, name);
    if (err != GP_OK) goto cleanup;
    err = gp_buf_printf(&child_ref, "%s/%s", st->ref_prefix, name);
    if (err != GP_OK) goto cleanup;

    if (is_dir) {
        err = gp_walk_refs_dir(st->list, child_fs.data, child_ref.data);
    } else {
        err = gp_ref_list_add_unique(st->list, child_ref.data);
    }

cleanup:
    gp_buf_free(&child_fs);
    gp_buf_free(&child_ref);
    return err;
}

static gp_error_t gp_walk_refs_dir(gp_ref_list_ctx *list, const char *fs_dir, const char *ref_prefix) {
    gp_walk_refs_state st;
    if (!gp_fs_is_dir(fs_dir)) return GP_OK;
    st.list = list;
    st.fs_dir = fs_dir;
    st.ref_prefix = ref_prefix;
    return gp_fs_listdir(fs_dir, gp_walk_refs_cb, &st);
}

static int gp_str_ptr_cmp(const void *a, const void *b) {
    const char *sa = *(const char *const *)a;
    const char *sb = *(const char *const *)b;
    return strcmp(sa, sb);
}

GP_API gp_error_t gp_ref_list(
    const gp_repo *repo,
    const char    *prefix,
    char        ***out_names,
    size_t        *out_count
) {
    gp_ref_list_ctx ctx;
    gp_buf refs_dir = GP_BUF_INIT;
    gp_buf packed_path = GP_BUF_INIT;
    gp_buf packed_content = GP_BUF_INIT;
    gp_error_t err;

    if (!repo || !out_names || !out_count) {
        return gp_set_error(GP_ERR_INVALID_ARG, "invalid ref_list arguments");
    }

    memset(&ctx, 0, sizeof(ctx));
    ctx.prefix = prefix ? prefix : "refs/";
    ctx.prefix_len = strlen(ctx.prefix);

    /* 1. Walk loose refs under <git_dir>/refs */
    err = gp_path_join(&refs_dir, repo->git_dir, "refs");
    if (err != GP_OK) goto fail;
    err = gp_walk_refs_dir(&ctx, refs_dir.data, "refs");
    if (err != GP_OK) goto fail;

    /* 2. Scan packed-refs */
    err = gp_path_join(&packed_path, repo->git_dir, "packed-refs");
    if (err != GP_OK) goto fail;
    if (gp_fs_is_file(packed_path.data)) {
        const char *p, *end;
        err = gp_fs_read_file(packed_path.data, &packed_content);
        if (err != GP_OK) goto fail;

        p = packed_content.data;
        end = packed_content.data + packed_content.len;
        while (p < end) {
            const char *nl = (const char *)memchr(p, '\n', (size_t)(end - p));
            const char *line_end = nl ? nl : end;
            size_t line_len;
            if (line_end > p && *(line_end - 1) == '\r') line_end--;
            line_len = (size_t)(line_end - p);
            if (line_len > 41 && p[0] != '#' && p[0] != '^' && p[40] == ' ') {
                gp_buf rname = GP_BUF_INIT;
                err = gp_buf_put(&rname, p + 41, line_len - 41);
                if (err == GP_OK) err = gp_ref_list_add_unique(&ctx, rname.data);
                gp_buf_free(&rname);
                if (err != GP_OK) goto fail;
            }
            p = nl ? nl + 1 : end;
        }
    }

    if (ctx.count > 1) {
        qsort(ctx.items, ctx.count, sizeof(char *), gp_str_ptr_cmp);
    }

    gp_buf_free(&refs_dir);
    gp_buf_free(&packed_path);
    gp_buf_free(&packed_content);
    *out_names = ctx.items;
    *out_count = ctx.count;
    return GP_OK;

fail:
    gp_ref_list_free(ctx.items, ctx.count);
    gp_buf_free(&refs_dir);
    gp_buf_free(&packed_path);
    gp_buf_free(&packed_content);
    return err;
}
/* --- END src/ref.c --- */

/* --- BEGIN src/ignore.c --- */
#include <stdlib.h>
#include <string.h>

GP_INTERNAL void gp_ignore_init(gp_ignore_list *list) {
    if (!list) return;
    list->rules = NULL;
    list->count = 0;
    list->cap = 0;
}

GP_INTERNAL void gp_ignore_free(gp_ignore_list *list) {
    size_t i;
    if (!list) return;
    for (i = 0; i < list->count; i++) {
        free(list->rules[i].pattern);
    }
    free(list->rules);
    list->rules = NULL;
    list->count = 0;
    list->cap = 0;
}

/* Glob matcher supporting *, ?, **, and [abc] character classes */
static bool gp_glob_match(const char *pat, const char *str) {
    while (*pat) {
        if (pat[0] == '*' && pat[1] == '*') {
            while (pat[0] == '*') pat++;
            if (*pat == '/') pat++;
            if (*pat == '\0') return true;
            while (*str) {
                if (gp_glob_match(pat, str)) return true;
                str++;
            }
            return gp_glob_match(pat, str);
        }
        if (*pat == '*') {
            pat++;
            while (*str && *str != '/') {
                if (gp_glob_match(pat, str)) return true;
                str++;
            }
            return gp_glob_match(pat, str);
        }
        if (*pat == '?') {
            if (*str == '\0' || *str == '/') return false;
            pat++;
            str++;
            continue;
        }
        if (*pat == '[') {
            const char *p = pat + 1;
            bool invert = false;
            bool matched = false;
            if (*str == '\0' || *str == '/') return false;
            if (*p == '!' || *p == '^') {
                invert = true;
                p++;
            }
            while (*p && *p != ']') {
                if (p[1] == '-' && p[2] && p[2] != ']') {
                    if ((unsigned char)*str >= (unsigned char)p[0] &&
                        (unsigned char)*str <= (unsigned char)p[2]) {
                        matched = true;
                    }
                    p += 3;
                } else {
                    if (*str == *p) matched = true;
                    p++;
                }
            }
            if (*p != ']') return false;
            if (invert) matched = !matched;
            if (!matched) return false;
            pat = p + 1;
            str++;
            continue;
        }
        if (*pat == '\\' && pat[1] != '\0') {
            pat++;
        }
        if (*pat != *str) return false;
        pat++;
        str++;
    }
    return *str == '\0';
}

GP_INTERNAL gp_error_t gp_ignore_add_text(gp_ignore_list *list, const char *text, size_t len) {
    const char *p = text;
    const char *end = text + len;

    if (!list || (len > 0 && !text)) {
        return gp_set_error(GP_ERR_INVALID_ARG, "invalid ignore_add_text arguments");
    }

    while (p < end) {
        const char *nl = (const char *)memchr(p, '\n', (size_t)(end - p));
        const char *line_end = nl ? nl : end;
        const char *s = p;
        size_t rlen;
        bool negated = false;
        bool dir_only = false;
        bool anchored = false;
        char *pat;

        if (line_end > s && *(line_end - 1) == '\r') line_end--;
        while (line_end > s && *(line_end - 1) == ' ') {
            if (line_end - 2 >= s && *(line_end - 2) == '\\') break;
            line_end--;
        }

        if (s == line_end || *s == '#') {
            p = nl ? nl + 1 : end;
            continue;
        }

        if (*s == '!') {
            negated = true;
            s++;
        }
        if (s < line_end && *s == '\\' && (s[1] == '#' || s[1] == '!')) {
            s++;
        }
        if (line_end > s && *(line_end - 1) == '/') {
            dir_only = true;
            line_end--;
        }
        if (s < line_end && *s == '/') {
            anchored = true;
            s++;
        }

        rlen = (size_t)(line_end - s);
        if (rlen == 0) {
            p = nl ? nl + 1 : end;
            continue;
        }

        /* Any pattern containing an internal '/' is anchored to repo root */
        if (!anchored && memchr(s, '/', rlen) != NULL) {
            anchored = true;
        }

        if (list->count == list->cap) {
            size_t new_cap = list->cap ? list->cap * 2 : 16;
            gp_ignore_rule *tmp = (gp_ignore_rule *)realloc(list->rules, new_cap * sizeof(gp_ignore_rule));
            if (!tmp) return gp_set_error(GP_ERR_NOMEM, "out of memory growing ignore rules");
            list->rules = tmp;
            list->cap = new_cap;
        }

        pat = (char *)malloc(rlen + 1);
        if (!pat) return gp_set_error(GP_ERR_NOMEM, "out of memory copying ignore pattern");
        memcpy(pat, s, rlen);
        pat[rlen] = '\0';

        list->rules[list->count].pattern = pat;
        list->rules[list->count].negated = negated;
        list->rules[list->count].dir_only = dir_only;
        list->rules[list->count].anchored = anchored;
        list->count++;

        p = nl ? nl + 1 : end;
    }

    return GP_OK;
}

GP_INTERNAL gp_error_t gp_ignore_load_repo(const gp_repo *repo, gp_ignore_list *list) {
    gp_buf path = GP_BUF_INIT;
    gp_buf content = GP_BUF_INIT;
    gp_error_t err = GP_OK;

    if (!repo || !list) {
        return gp_set_error(GP_ERR_INVALID_ARG, "invalid ignore_load_repo arguments");
    }

    /* 1. .git/info/exclude */
    err = gp_path_join(&path, repo->git_dir, "info/exclude");
    if (err == GP_OK && gp_fs_is_file(path.data)) {
        if (gp_fs_read_file(path.data, &content) == GP_OK) {
            err = gp_ignore_add_text(list, content.data, content.len);
        }
    }
    if (err != GP_OK) goto cleanup;

    /* 2. <workdir>/.gitignore */
    if (repo->workdir) {
        err = gp_path_join(&path, repo->workdir, ".gitignore");
        if (err == GP_OK && gp_fs_is_file(path.data)) {
            if (gp_fs_read_file(path.data, &content) == GP_OK) {
                err = gp_ignore_add_text(list, content.data, content.len);
            }
        }
    }

cleanup:
    gp_buf_free(&path);
    gp_buf_free(&content);
    return err;
}

static bool gp_ignore_rule_matches_path(const gp_ignore_rule *r, const char *rel_path, bool is_dir) {
    if (r->dir_only && !is_dir) {
        return false;
    }
    if (r->anchored) {
        return gp_glob_match(r->pattern, rel_path);
    }
    /* Match against basename OR full path */
    if (gp_glob_match(r->pattern, gp_path_basename(rel_path))) {
        return true;
    }
    return gp_glob_match(r->pattern, rel_path);
}

GP_INTERNAL bool gp_ignore_match(const gp_ignore_list *list, const char *rel_path, bool is_dir) {
    bool ignored = false;
    size_t i;

    if (!rel_path || rel_path[0] == '\0') return false;
    if (strcmp(rel_path, ".git") == 0 || strncmp(rel_path, ".git/", 5) == 0) {
        return true;
    }
    if (!list || list->count == 0) return false;

    /* Also check if any parent directory is ignored */
    {
        const char *slash = strchr(rel_path, '/');
        while (slash) {
            gp_buf parent = GP_BUF_INIT;
            if (gp_buf_put(&parent, rel_path, (size_t)(slash - rel_path)) == GP_OK) {
                if (gp_ignore_match(list, parent.data, true)) {
                    gp_buf_free(&parent);
                    return true;
                }
            }
            gp_buf_free(&parent);
            slash = strchr(slash + 1, '/');
        }
    }

    for (i = 0; i < list->count; i++) {
        if (gp_ignore_rule_matches_path(&list->rules[i], rel_path, is_dir)) {
            ignored = !list->rules[i].negated;
        }
    }
    return ignored;
}
/* --- END src/ignore.c --- */

/* --- BEGIN src/index.c --- */
#include <stdlib.h>
#include <string.h>

static uint16_t gp_idx_be16(const uint8_t *p) {
    return (uint16_t)(((uint16_t)p[0] << 8) | (uint16_t)p[1]);
}

static uint32_t gp_idx_be32(const uint8_t *p) {
    return ((uint32_t)p[0] << 24) |
           ((uint32_t)p[1] << 16) |
           ((uint32_t)p[2] <<  8) |
           ((uint32_t)p[3]);
}

static void gp_idx_put_be16(uint8_t *p, uint16_t v) {
    p[0] = (uint8_t)((v >> 8) & 0xFFu);
    p[1] = (uint8_t)( v       & 0xFFu);
}

static void gp_idx_put_be32(uint8_t *p, uint32_t v) {
    p[0] = (uint8_t)((v >> 24) & 0xFFu);
    p[1] = (uint8_t)((v >> 16) & 0xFFu);
    p[2] = (uint8_t)((v >>  8) & 0xFFu);
    p[3] = (uint8_t)( v        & 0xFFu);
}

static char *gp_idx_strdup(const char *s) {
    size_t n = strlen(s);
    char *copy = (char *)malloc(n + 1);
    if (!copy) return NULL;
    memcpy(copy, s, n + 1);
    return copy;
}

static int gp_idx_entry_cmp(const void *va, const void *vb) {
    const gp_index_entry *a = (const gp_index_entry *)va;
    const gp_index_entry *b = (const gp_index_entry *)vb;
    int cmp = strcmp(a->path, b->path);
    if (cmp != 0) return cmp;
    return (int)GP_INDEX_STAGE(a) - (int)GP_INDEX_STAGE(b);
}

GP_API void gp_index_init(gp_index *idx) {
    if (!idx) return;
    idx->entries = NULL;
    idx->count = 0;
    idx->cap = 0;
}

GP_API void gp_index_free(gp_index *idx) {
    size_t i;
    if (!idx) return;
    for (i = 0; i < idx->count; i++) {
        free(idx->entries[i].path);
    }
    free(idx->entries);
    idx->entries = NULL;
    idx->count = 0;
    idx->cap = 0;
}

GP_API gp_error_t gp_index_read(const gp_repo *repo, gp_index *idx) {
    gp_buf path = GP_BUF_INIT;
    gp_buf raw = GP_BUF_INIT;
    const uint8_t *data;
    size_t len, pos;
    uint32_t version, count, i;
    gp_oid computed_sha;
    gp_error_t err = GP_OK;

    if (!repo || !idx) {
        return gp_set_error(GP_ERR_INVALID_ARG, "invalid index_read arguments");
    }

    gp_index_init(idx);
    err = gp_path_join(&path, repo->git_dir, "index");
    if (err != GP_OK) goto cleanup;

    if (!gp_fs_is_file(path.data)) {
        err = GP_OK;
        goto cleanup;
    }

    err = gp_fs_read_file(path.data, &raw);
    if (err != GP_OK) goto cleanup;

    data = (const uint8_t *)raw.data;
    len = raw.len;

    /* Minimum size: 12-byte header + 20-byte SHA-1 trailer */
    if (len < 32 || memcmp(data, "DIRC", 4) != 0) {
        err = gp_set_error(GP_ERR_CORRUPT, "invalid git index header");
        goto cleanup;
    }

    /* Verify trailing SHA-1 checksum */
    gp_sha1_compute(data, len - 20, &computed_sha);
    if (memcmp(computed_sha.raw, data + len - 20, 20) != 0) {
        err = gp_set_error(GP_ERR_CORRUPT, "git index SHA-1 checksum mismatch");
        goto cleanup;
    }

    version = gp_idx_be32(data + 4);
    if (version != 2u && version != 3u) {
        err = gp_set_error(GP_ERR_UNSUPPORTED, "unsupported git index version %u", version);
        goto cleanup;
    }

    count = gp_idx_be32(data + 8);
    pos = 12;

    if (count > 0) {
        idx->entries = (gp_index_entry *)calloc(count, sizeof(gp_index_entry));
        if (!idx->entries) {
            err = gp_set_error(GP_ERR_NOMEM, "out of memory allocating index entries");
            goto cleanup;
        }
        idx->cap = count;
    }

    for (i = 0; i < count; i++) {
        size_t entry_start = pos;
        gp_index_entry *e = &idx->entries[i];
        const uint8_t *nul;
        size_t name_len;
        size_t entry_len;

        if (pos + 62 > len - 20) {
            err = gp_set_error(GP_ERR_CORRUPT, "truncated git index entry");
            gp_index_free(idx);
            goto cleanup;
        }

        e->ctime_sec  = gp_idx_be32(data + pos + 0);
        e->ctime_nsec = gp_idx_be32(data + pos + 4);
        e->mtime_sec  = gp_idx_be32(data + pos + 8);
        e->mtime_nsec = gp_idx_be32(data + pos + 12);
        e->dev        = gp_idx_be32(data + pos + 16);
        e->ino        = gp_idx_be32(data + pos + 20);
        e->mode       = gp_idx_be32(data + pos + 24);
        e->uid        = gp_idx_be32(data + pos + 28);
        e->gid        = gp_idx_be32(data + pos + 32);
        e->file_size  = gp_idx_be32(data + pos + 36);
        memcpy(e->oid.raw, data + pos + 40, GP_OID_RAW_SIZE);
        e->flags      = gp_idx_be16(data + pos + 60);
        pos += 62;

        /* Version 3 extended flags */
        if (version >= 3u && (e->flags & 0x4000u)) {
            if (pos + 2 > len - 20) {
                err = gp_set_error(GP_ERR_CORRUPT, "truncated v3 extended flags");
                gp_index_free(idx);
                goto cleanup;
            }
            pos += 2;
        }

        nul = (const uint8_t *)memchr(data + pos, '\0', (len - 20) - pos);
        if (!nul) {
            err = gp_set_error(GP_ERR_CORRUPT, "unterminated path in git index");
            gp_index_free(idx);
            goto cleanup;
        }
        name_len = (size_t)(nul - (data + pos));
        e->path = (char *)malloc(name_len + 1);
        if (!e->path) {
            err = gp_set_error(GP_ERR_NOMEM, "out of memory copying index path");
            gp_index_free(idx);
            goto cleanup;
        }
        memcpy(e->path, data + pos, name_len);
        e->path[name_len] = '\0';
        idx->count++;

        /* Advance past NUL + 8-byte alignment padding */
        entry_len = (size_t)((nul + 1) - (data + entry_start));
        while ((entry_len & 7u) != 0) {
            entry_len++;
        }
        pos = entry_start + entry_len;
        if (pos > len - 20) {
            err = gp_set_error(GP_ERR_CORRUPT, "index entry padding overflows file");
            gp_index_free(idx);
            goto cleanup;
        }
    }

cleanup:
    gp_buf_free(&path);
    gp_buf_free(&raw);
    return err;
}

GP_API gp_error_t gp_index_write(const gp_repo *repo, const gp_index *idx) {
    gp_buf path = GP_BUF_INIT;
    gp_buf out = GP_BUF_INIT;
    gp_lockfile lock = GP_LOCKFILE_INIT;
    uint8_t hdr[12];
    gp_oid sha;
    size_t i;
    gp_error_t err;

    if (!repo || !idx) {
        return gp_set_error(GP_ERR_INVALID_ARG, "invalid index_write arguments");
    }

    memcpy(hdr, "DIRC", 4);
    gp_idx_put_be32(hdr + 4, 2u); /* version 2 */
    gp_idx_put_be32(hdr + 8, (uint32_t)idx->count);
    err = gp_buf_put(&out, hdr, 12);
    if (err != GP_OK) goto cleanup;

    for (i = 0; i < idx->count; i++) {
        const gp_index_entry *e = &idx->entries[i];
        uint8_t fixed[62];
        size_t name_len = strlen(e->path);
        uint16_t name_flags = (name_len < 0x0FFFu) ? (uint16_t)name_len : 0x0FFFu;
        uint16_t stage_flags = (uint16_t)(e->flags & 0x3000u);
        uint16_t flags = (uint16_t)(stage_flags | name_flags);
        size_t raw_len = 62 + name_len + 1;
        size_t pad = (8u - (raw_len & 7u)) & 7u;
        uint8_t zeros[8] = { 0, 0, 0, 0, 0, 0, 0, 0 };

        gp_idx_put_be32(fixed + 0,  e->ctime_sec);
        gp_idx_put_be32(fixed + 4,  e->ctime_nsec);
        gp_idx_put_be32(fixed + 8,  e->mtime_sec);
        gp_idx_put_be32(fixed + 12, e->mtime_nsec);
        gp_idx_put_be32(fixed + 16, e->dev);
        gp_idx_put_be32(fixed + 20, e->ino);
        gp_idx_put_be32(fixed + 24, e->mode);
        gp_idx_put_be32(fixed + 28, e->uid);
        gp_idx_put_be32(fixed + 32, e->gid);
        gp_idx_put_be32(fixed + 36, e->file_size);
        memcpy(fixed + 40, e->oid.raw, GP_OID_RAW_SIZE);
        gp_idx_put_be16(fixed + 60, flags);

        err = gp_buf_put(&out, fixed, 62);
        if (err != GP_OK) goto cleanup;
        err = gp_buf_put(&out, e->path, name_len);
        if (err != GP_OK) goto cleanup;
        err = gp_buf_put(&out, zeros, 1 + pad);
        if (err != GP_OK) goto cleanup;
    }

    gp_sha1_compute(out.data, out.len, &sha);
    err = gp_buf_put(&out, sha.raw, GP_OID_RAW_SIZE);
    if (err != GP_OK) goto cleanup;

    err = gp_path_join(&path, repo->git_dir, "index");
    if (err != GP_OK) goto cleanup;

    err = gp_lockfile_acquire(&lock, path.data);
    if (err != GP_OK) goto cleanup;
    err = gp_lockfile_write(&lock, out.data, out.len);
    if (err != GP_OK) {
        gp_lockfile_rollback(&lock);
        goto cleanup;
    }
    err = gp_lockfile_commit(&lock);

cleanup:
    gp_buf_free(&path);
    gp_buf_free(&out);
    return err;
}

GP_API const gp_index_entry *gp_index_find(const gp_index *idx, const char *path, uint8_t stage) {
    size_t i;
    if (!idx || !path) return NULL;
    for (i = 0; i < idx->count; i++) {
        if (strcmp(idx->entries[i].path, path) == 0 && GP_INDEX_STAGE(&idx->entries[i]) == stage) {
            return &idx->entries[i];
        }
    }
    return NULL;
}

GP_API gp_error_t gp_index_add_entry(gp_index *idx, const gp_index_entry *entry) {
    size_t i;
    uint8_t stage;
    char *path_copy;

    if (!idx || !entry || !entry->path || entry->path[0] == '\0') {
        return gp_set_error(GP_ERR_INVALID_ARG, "invalid index_add_entry arguments");
    }

    stage = (uint8_t)GP_INDEX_STAGE(entry);

    /* If adding a stage-0 entry, clear any conflict stages (1..3) for the same path */
    if (stage == 0) {
        for (i = 0; i < idx->count; ) {
            if (strcmp(idx->entries[i].path, entry->path) == 0 && GP_INDEX_STAGE(&idx->entries[i]) != 0) {
                free(idx->entries[i].path);
                if (i + 1 < idx->count) {
                    memmove(&idx->entries[i], &idx->entries[i + 1],
                            (idx->count - i - 1) * sizeof(gp_index_entry));
                }
                idx->count--;
            } else {
                i++;
            }
        }
    }

    /* Replace existing entry with same (path, stage) */
    for (i = 0; i < idx->count; i++) {
        if (strcmp(idx->entries[i].path, entry->path) == 0 && GP_INDEX_STAGE(&idx->entries[i]) == stage) {
            char *old_path = idx->entries[i].path;
            idx->entries[i] = *entry;
            idx->entries[i].path = old_path;
            return GP_OK;
        }
    }

    if (idx->count == idx->cap) {
        size_t new_cap = idx->cap ? idx->cap * 2 : 32;
        gp_index_entry *tmp = (gp_index_entry *)realloc(idx->entries, new_cap * sizeof(gp_index_entry));
        if (!tmp) return gp_set_error(GP_ERR_NOMEM, "out of memory growing index");
        idx->entries = tmp;
        idx->cap = new_cap;
    }

    path_copy = gp_idx_strdup(entry->path);
    if (!path_copy) return gp_set_error(GP_ERR_NOMEM, "out of memory copying index path");

    idx->entries[idx->count] = *entry;
    idx->entries[idx->count].path = path_copy;
    idx->count++;

    qsort(idx->entries, idx->count, sizeof(gp_index_entry), gp_idx_entry_cmp);
    return GP_OK;
}

GP_API gp_error_t gp_index_remove(gp_index *idx, const char *path) {
    size_t i;
    bool removed = false;
    if (!idx || !path) {
        return gp_set_error(GP_ERR_INVALID_ARG, "invalid index_remove arguments");
    }

    for (i = 0; i < idx->count; ) {
        if (strcmp(idx->entries[i].path, path) == 0) {
            free(idx->entries[i].path);
            if (i + 1 < idx->count) {
                memmove(&idx->entries[i], &idx->entries[i + 1],
                        (idx->count - i - 1) * sizeof(gp_index_entry));
            }
            idx->count--;
            removed = true;
        } else {
            i++;
        }
    }
    return removed ? GP_OK : GP_ERR_NOT_FOUND;
}

GP_API bool gp_index_has_conflicts(const gp_index *idx) {
    size_t i;
    if (!idx) return false;
    for (i = 0; i < idx->count; i++) {
        if (GP_INDEX_STAGE(&idx->entries[i]) != 0) return true;
    }
    return false;
}

/* Recursively build a Git tree from sorted index entries sharing `prefix` */
static gp_error_t gp_build_tree_recursive(
    const gp_repo  *repo,
    const gp_index *idx,
    size_t         *cursor,
    const char     *prefix,
    size_t          prefix_len,
    gp_oid         *out_tree_oid
) {
    gp_tree tree;
    size_t cap = 0;
    uint8_t *raw = NULL;
    size_t raw_len = 0;
    gp_error_t err = GP_OK;

    memset(&tree, 0, sizeof(tree));

    while (*cursor < idx->count) {
        const gp_index_entry *e = &idx->entries[*cursor];
        const char *rel;
        const char *slash;
        gp_tree_entry te;

        if (prefix_len > 0) {
            if (strncmp(e->path, prefix, prefix_len) != 0) {
                break;
            }
        }
        rel = e->path + prefix_len;
        slash = strchr(rel, '/');

        if (tree.count == cap) {
            size_t new_cap = cap ? cap * 2 : 16;
            gp_tree_entry *tmp = (gp_tree_entry *)realloc(tree.entries, new_cap * sizeof(gp_tree_entry));
            if (!tmp) {
                err = gp_set_error(GP_ERR_NOMEM, "out of memory building tree");
                goto cleanup;
            }
            tree.entries = tmp;
            cap = new_cap;
        }

        if (!slash) {
            /* Direct file entry */
            te.mode = e->mode;
            te.name = gp_idx_strdup(rel);
            te.oid = e->oid;
            if (!te.name) {
                err = gp_set_error(GP_ERR_NOMEM, "out of memory copying tree entry");
                goto cleanup;
            }
            tree.entries[tree.count++] = te;
            (*cursor)++;
        } else {
            /* Subdirectory: build subtree recursively */
            size_t dir_len = (size_t)(slash - rel);
            gp_buf sub_prefix = GP_BUF_INIT;
            gp_oid sub_oid;

            err = gp_buf_put(&sub_prefix, e->path, prefix_len + dir_len + 1);
            if (err != GP_OK) {
                gp_buf_free(&sub_prefix);
                goto cleanup;
            }

            err = gp_build_tree_recursive(repo, idx, cursor, sub_prefix.data, sub_prefix.len, &sub_oid);
            gp_buf_free(&sub_prefix);
            if (err != GP_OK) goto cleanup;

            te.mode = GP_MODE_TREE;
            te.name = (char *)malloc(dir_len + 1);
            if (!te.name) {
                err = gp_set_error(GP_ERR_NOMEM, "out of memory copying dir name");
                goto cleanup;
            }
            memcpy(te.name, rel, dir_len);
            te.name[dir_len] = '\0';
            te.oid = sub_oid;
            tree.entries[tree.count++] = te;
        }
    }

    err = gp_tree_serialize(&tree, &raw, &raw_len);
    if (err != GP_OK) goto cleanup;
    err = gp_odb_write(repo->objects_dir, GP_OBJ_TREE, raw, raw_len, out_tree_oid);

cleanup:
    free(raw);
    gp_tree_free(&tree);
    return err;
}

GP_API gp_error_t gp_index_write_tree(const gp_repo *repo, const gp_index *idx, gp_oid *out_tree_oid) {
    size_t cursor = 0;
    if (!repo || !idx || !out_tree_oid) {
        return gp_set_error(GP_ERR_INVALID_ARG, "invalid index_write_tree arguments");
    }
    if (gp_index_has_conflicts(idx)) {
        return gp_set_error(GP_ERR_CONFLICT, "cannot write tree while index has unresolved conflicts");
    }
    return gp_build_tree_recursive(repo, idx, &cursor, "", 0, out_tree_oid);
}

static gp_error_t gp_read_tree_recursive(
    const gp_repo *repo,
    const gp_oid  *tree_oid,
    const char    *prefix,
    gp_index      *idx
) {
    gp_raw_object raw;
    gp_tree tree;
    size_t i;
    gp_error_t err;

    err = gp_odb_read(repo->objects_dir, tree_oid, &raw);
    if (err != GP_OK) return err;
    if (raw.type != GP_OBJ_TREE) {
        gp_raw_object_free(&raw);
        return gp_set_error(GP_ERR_INVALID_ARG, "object is not a tree");
    }

    err = gp_tree_parse(raw.data, raw.size, &tree);
    gp_raw_object_free(&raw);
    if (err != GP_OK) return err;

    for (i = 0; i < tree.count; i++) {
        const gp_tree_entry *te = &tree.entries[i];
        gp_buf full = GP_BUF_INIT;
        if (prefix && prefix[0] != '\0') {
            err = gp_buf_printf(&full, "%s/%s", prefix, te->name);
        } else {
            err = gp_buf_puts(&full, te->name);
        }
        if (err != GP_OK) {
            gp_buf_free(&full);
            break;
        }

        if (te->mode == GP_MODE_TREE) {
            err = gp_read_tree_recursive(repo, &te->oid, full.data, idx);
        } else {
            gp_index_entry ie;
            memset(&ie, 0, sizeof(ie));
            ie.mode = te->mode;
            ie.oid = te->oid;
            ie.path = full.data;
            err = gp_index_add_entry(idx, &ie);
        }
        gp_buf_free(&full);
        if (err != GP_OK) break;
    }

    gp_tree_free(&tree);
    return err;
}

GP_API gp_error_t gp_index_read_tree(const gp_repo *repo, const gp_oid *tree_oid, gp_index *idx) {
    if (!repo || !tree_oid || !idx) {
        return gp_set_error(GP_ERR_INVALID_ARG, "invalid index_read_tree arguments");
    }
    gp_index_free(idx);
    gp_index_init(idx);
    return gp_read_tree_recursive(repo, tree_oid, "", idx);
}
/* --- END src/index.c --- */

/* --- BEGIN src/status.c --- */
#include <stdlib.h>
#include <string.h>

static char *gp_status_strdup(const char *s) {
    size_t n = strlen(s);
    char *copy = (char *)malloc(n + 1);
    if (!copy) return NULL;
    memcpy(copy, s, n + 1);
    return copy;
}

GP_API void gp_status_list_free(gp_status_list *list) {
    size_t i;
    if (!list) return;
    for (i = 0; i < list->count; i++) {
        free(list->entries[i].path);
    }
    free(list->entries);
    list->entries = NULL;
    list->count = 0;
    list->cap = 0;
}

GP_API uint32_t gp_status_find(const gp_status_list *list, const char *path) {
    size_t i;
    if (!list || !path) return GP_STATUS_CURRENT;
    for (i = 0; i < list->count; i++) {
        if (strcmp(list->entries[i].path, path) == 0) {
            return list->entries[i].flags;
        }
    }
    return GP_STATUS_CURRENT;
}

static gp_error_t gp_status_or_flag(gp_status_list *list, const char *path, uint32_t flag) {
    size_t i;
    for (i = 0; i < list->count; i++) {
        if (strcmp(list->entries[i].path, path) == 0) {
            list->entries[i].flags |= flag;
            return GP_OK;
        }
    }
    if (list->count == list->cap) {
        size_t new_cap = list->cap ? list->cap * 2 : 32;
        gp_status_entry *tmp = (gp_status_entry *)realloc(list->entries, new_cap * sizeof(gp_status_entry));
        if (!tmp) return gp_set_error(GP_ERR_NOMEM, "out of memory growing status list");
        list->entries = tmp;
        list->cap = new_cap;
    }
    list->entries[list->count].path = gp_status_strdup(path);
    if (!list->entries[list->count].path) {
        return gp_set_error(GP_ERR_NOMEM, "out of memory copying status path");
    }
    list->entries[list->count].flags = flag;
    list->count++;
    return GP_OK;
}

static bool gp_index_has_any_stage(const gp_index *idx, const char *path) {
    size_t i;
    for (i = 0; i < idx->count; i++) {
        if (strcmp(idx->entries[i].path, path) == 0) return true;
    }
    return false;
}

typedef struct gp_wt_walk_ctx {
    const gp_repo        *repo;
    const gp_index       *idx;
    const gp_ignore_list *ignores;
    gp_status_list       *out;
    bool                  include_ignored;
    const char           *rel_prefix;
} gp_wt_walk_ctx;

static gp_error_t gp_wt_walk_dir(gp_wt_walk_ctx *ctx, const char *abs_dir, const char *rel_prefix);

static gp_error_t gp_wt_walk_cb(const char *name, bool is_dir, void *payload) {
    gp_wt_walk_ctx *ctx = (gp_wt_walk_ctx *)payload;
    gp_buf rel = GP_BUF_INIT;
    gp_buf abs_path = GP_BUF_INIT;
    bool ignored;
    gp_error_t err = GP_OK;

    if (strcmp(name, ".git") == 0) return GP_OK;

    if (ctx->rel_prefix && ctx->rel_prefix[0] != '\0') {
        err = gp_buf_printf(&rel, "%s/%s", ctx->rel_prefix, name);
    } else {
        err = gp_buf_puts(&rel, name);
    }
    if (err != GP_OK) goto cleanup;

    ignored = gp_ignore_match(ctx->ignores, rel.data, is_dir);

    if (is_dir) {
        if (ignored && !ctx->include_ignored) {
            goto cleanup;
        }
        err = gp_path_join(&abs_path, ctx->repo->workdir, rel.data);
        if (err == GP_OK) {
            err = gp_wt_walk_dir(ctx, abs_path.data, rel.data);
        }
    } else {
        if (!gp_index_has_any_stage(ctx->idx, rel.data)) {
            if (ignored) {
                if (ctx->include_ignored) {
                    err = gp_status_or_flag(ctx->out, rel.data, GP_STATUS_IGNORED);
                }
            } else {
                err = gp_status_or_flag(ctx->out, rel.data, GP_STATUS_WT_NEW);
            }
        }
    }

cleanup:
    gp_buf_free(&rel);
    gp_buf_free(&abs_path);
    return err;
}

static gp_error_t gp_wt_walk_dir(gp_wt_walk_ctx *ctx, const char *abs_dir, const char *rel_prefix) {
    gp_wt_walk_ctx sub = *ctx;
    sub.rel_prefix = rel_prefix;
    return gp_fs_listdir(abs_dir, gp_wt_walk_cb, &sub);
}

static int gp_status_entry_cmp(const void *va, const void *vb) {
    const gp_status_entry *a = (const gp_status_entry *)va;
    const gp_status_entry *b = (const gp_status_entry *)vb;
    return strcmp(a->path, b->path);
}

GP_API gp_error_t gp_status(const gp_repo *repo, bool include_ignored, gp_status_list *out_list) {
    gp_index head_idx, idx;
    gp_ignore_list ignores;
    gp_oid head_oid;
    size_t i;
    gp_error_t err = GP_OK;

    if (!repo || !out_list) {
        return gp_set_error(GP_ERR_INVALID_ARG, "invalid status arguments");
    }
    if (repo->is_bare || !repo->workdir) {
        return gp_set_error(GP_ERR_INVALID_ARG, "cannot compute status on a bare repository");
    }

    memset(out_list, 0, sizeof(*out_list));
    gp_index_init(&head_idx);
    gp_index_init(&idx);
    gp_ignore_init(&ignores);

    /* 1. Load HEAD tree if HEAD points to an existing commit */
    if (gp_ref_resolve(repo, "HEAD", &head_oid) == GP_OK) {
        gp_raw_object raw;
        gp_commit_obj commit;
        err = gp_odb_read(repo->objects_dir, &head_oid, &raw);
        if (err != GP_OK) goto cleanup;
        err = gp_commit_parse(raw.data, raw.size, &commit);
        gp_raw_object_free(&raw);
        if (err != GP_OK) goto cleanup;
        err = gp_index_read_tree(repo, &commit.tree, &head_idx);
        gp_commit_free(&commit);
        if (err != GP_OK) goto cleanup;
    }

    /* 2. Read staging index */
    err = gp_index_read(repo, &idx);
    if (err != GP_OK) goto cleanup;

    /* 3. Load ignore rules */
    err = gp_ignore_load_repo(repo, &ignores);
    if (err != GP_OK) goto cleanup;

    /* 4. Compare HEAD vs Index & Index vs Workdir */
    for (i = 0; i < idx.count; i++) {
        const gp_index_entry *ie = &idx.entries[i];
        if (GP_INDEX_STAGE(ie) != 0) {
            err = gp_status_or_flag(out_list, ie->path, GP_STATUS_CONFLICTED);
            if (err != GP_OK) goto cleanup;
            continue;
        }

        /* HEAD vs Index */
        {
            const gp_index_entry *he = gp_index_find(&head_idx, ie->path, 0);
            if (!he) {
                err = gp_status_or_flag(out_list, ie->path, GP_STATUS_INDEX_NEW);
                if (err != GP_OK) goto cleanup;
            } else if (!gp_oid_equal(&he->oid, &ie->oid) || he->mode != ie->mode) {
                err = gp_status_or_flag(out_list, ie->path, GP_STATUS_INDEX_MODIFIED);
                if (err != GP_OK) goto cleanup;
            }
        }

        /* Index vs Workdir */
        {
            gp_buf abs_path = GP_BUF_INIT;
            gp_buf content = GP_BUF_INIT;
            gp_stat_info st;

            err = gp_path_join(&abs_path, repo->workdir, ie->path);
            if (err == GP_OK) {
                if (gp_fs_stat(abs_path.data, &st) != GP_OK || (!st.is_file && !st.is_symlink)) {
                    err = gp_status_or_flag(out_list, ie->path, GP_STATUS_WT_DELETED);
                } else {
                    gp_oid wt_oid;
                    err = gp_fs_read_file(abs_path.data, &content);
                    if (err == GP_OK) {
                        err = gp_odb_hash(GP_OBJ_BLOB, content.data, content.len, &wt_oid);
                    }
                    if (err == GP_OK && !gp_oid_equal(&wt_oid, &ie->oid)) {
                        err = gp_status_or_flag(out_list, ie->path, GP_STATUS_WT_MODIFIED);
                    }
                }
            }
            gp_buf_free(&abs_path);
            gp_buf_free(&content);
            if (err != GP_OK) goto cleanup;
        }
    }

    /* Paths in HEAD but removed from Index */
    for (i = 0; i < head_idx.count; i++) {
        const gp_index_entry *he = &head_idx.entries[i];
        if (!gp_index_has_any_stage(&idx, he->path)) {
            err = gp_status_or_flag(out_list, he->path, GP_STATUS_INDEX_DELETED);
            if (err != GP_OK) goto cleanup;
        }
    }

    /* 5. Walk working tree for untracked / ignored files */
    {
        gp_wt_walk_ctx wctx;
        wctx.repo = repo;
        wctx.idx = &idx;
        wctx.ignores = &ignores;
        wctx.out = out_list;
        wctx.include_ignored = include_ignored;
        wctx.rel_prefix = "";
        err = gp_wt_walk_dir(&wctx, repo->workdir, "");
        if (err != GP_OK) goto cleanup;
    }

    if (out_list->count > 1) {
        qsort(out_list->entries, out_list->count, sizeof(gp_status_entry), gp_status_entry_cmp);
    }

cleanup:
    gp_index_free(&head_idx);
    gp_index_free(&idx);
    gp_ignore_free(&ignores);
    if (err != GP_OK) {
        gp_status_list_free(out_list);
    }
    return err;
}
/* --- END src/status.c --- */

/* --- BEGIN src/diff.c --- */
#include <stdlib.h>
#include <string.h>

typedef struct gp_line_slice {
    const char *ptr;
    size_t      len;
} gp_line_slice;

static char *gp_diff_strndup(const char *s, size_t n) {
    char *copy = (char *)malloc(n + 1);
    if (!copy) return NULL;
    if (n > 0) memcpy(copy, s, n);
    copy[n] = '\0';
    return copy;
}

static bool gp_is_binary_buf(const char *data, size_t len) {
    size_t check = len < 8000 ? len : 8000;
    return check > 0 && memchr(data, '\0', check) != NULL;
}

static gp_error_t gp_split_lines(const char *text, size_t len, gp_line_slice **out, size_t *out_count) {
    gp_line_slice *arr = NULL;
    size_t count = 0, cap = 0;
    size_t pos = 0;

    *out = NULL;
    *out_count = 0;
    if (len == 0) return GP_OK;

    while (pos < len) {
        const char *nl = (const char *)memchr(text + pos, '\n', len - pos);
        size_t line_len = nl ? (size_t)(nl - (text + pos)) : (len - pos);
        if (count == cap) {
            size_t new_cap = cap ? cap * 2 : 32;
            gp_line_slice *tmp = (gp_line_slice *)realloc(arr, new_cap * sizeof(gp_line_slice));
            if (!tmp) {
                free(arr);
                return gp_set_error(GP_ERR_NOMEM, "out of memory splitting diff lines");
            }
            arr = tmp;
            cap = new_cap;
        }
        arr[count].ptr = text + pos;
        arr[count].len = line_len;
        count++;
        pos = nl ? (size_t)((nl - text) + 1) : len;
    }

    *out = arr;
    *out_count = count;
    return GP_OK;
}

static bool gp_lines_equal(const gp_line_slice *a, const gp_line_slice *b) {
    return a->len == b->len && (a->len == 0 || memcmp(a->ptr, b->ptr, a->len) == 0);
}

GP_API void gp_diff_lines_free(gp_diff_line *lines, size_t count) {
    size_t i;
    if (!lines) return;
    for (i = 0; i < count; i++) {
        free(lines[i].text);
    }
    free(lines);
}

GP_API void gp_diff_free(gp_diff *diff) {
    size_t i;
    if (!diff) return;
    for (i = 0; i < diff->count; i++) {
        free(diff->files[i].path);
        gp_diff_lines_free(diff->files[i].lines, diff->files[i].line_count);
    }
    free(diff->files);
    diff->files = NULL;
    diff->count = 0;
    diff->cap = 0;
}

static gp_error_t gp_push_diff_line(
    gp_diff_line **arr,
    size_t        *count,
    size_t        *cap,
    gp_diff_line_origin_t origin,
    size_t         old_lineno,
    size_t         new_lineno,
    const gp_line_slice *slice
) {
    if (*count == *cap) {
        size_t new_cap = *cap ? (*cap) * 2 : 64;
        gp_diff_line *tmp = (gp_diff_line *)realloc(*arr, new_cap * sizeof(gp_diff_line));
        if (!tmp) return gp_set_error(GP_ERR_NOMEM, "out of memory growing diff lines");
        *arr = tmp;
        *cap = new_cap;
    }
    (*arr)[*count].origin = origin;
    (*arr)[*count].old_lineno = old_lineno;
    (*arr)[*count].new_lineno = new_lineno;
    (*arr)[*count].text = gp_diff_strndup(slice->ptr, slice->len);
    (*arr)[*count].len = slice->len;
    if (!(*arr)[*count].text) {
        return gp_set_error(GP_ERR_NOMEM, "out of memory copying diff line");
    }
    (*count)++;
    return GP_OK;
}

/* Myers O(ND) shortest edit script on middle slices a[0..n) and b[0..m) */
GP_API gp_error_t gp_diff_buffers(
    const char    *old_text,
    size_t         old_len,
    const char    *new_text,
    size_t         new_len,
    gp_diff_line **out_lines,
    size_t        *out_count
) {
    gp_line_slice *a = NULL, *b = NULL;
    size_t a_count = 0, b_count = 0;
    size_t prefix = 0, suffix = 0;
    gp_diff_line *res = NULL;
    size_t res_count = 0, res_cap = 0;
    size_t i;
    gp_error_t err = GP_OK;

    if (!out_lines || !out_count || (old_len > 0 && !old_text) || (new_len > 0 && !new_text)) {
        return gp_set_error(GP_ERR_INVALID_ARG, "invalid diff_buffers arguments");
    }
    *out_lines = NULL;
    *out_count = 0;

    err = gp_split_lines(old_text, old_len, &a, &a_count);
    if (err != GP_OK) goto cleanup;
    err = gp_split_lines(new_text, new_len, &b, &b_count);
    if (err != GP_OK) goto cleanup;

    /* Common prefix */
    while (prefix < a_count && prefix < b_count && gp_lines_equal(&a[prefix], &b[prefix])) {
        prefix++;
    }
    /* Common suffix */
    while (suffix < (a_count - prefix) && suffix < (b_count - prefix) &&
           gp_lines_equal(&a[a_count - 1 - suffix], &b[b_count - 1 - suffix])) {
        suffix++;
    }

    /* Emit common prefix */
    for (i = 0; i < prefix; i++) {
        err = gp_push_diff_line(&res, &res_count, &res_cap,
                                GP_DIFF_LINE_CONTEXT, i + 1, i + 1, &a[i]);
        if (err != GP_OK) goto cleanup;
    }

    /* Myers O(ND) on middle slice */
    {
        size_t n = a_count - prefix - suffix;
        size_t m = b_count - prefix - suffix;
        const gp_line_slice *am = a + prefix;
        const gp_line_slice *bm = b + prefix;

        if (n == 0) {
            for (i = 0; i < m; i++) {
                err = gp_push_diff_line(&res, &res_count, &res_cap,
                                        GP_DIFF_LINE_ADDITION, 0, prefix + i + 1, &bm[i]);
                if (err != GP_OK) goto cleanup;
            }
        } else if (m == 0) {
            for (i = 0; i < n; i++) {
                err = gp_push_diff_line(&res, &res_count, &res_cap,
                                        GP_DIFF_LINE_DELETION, prefix + i + 1, 0, &am[i]);
                if (err != GP_OK) goto cleanup;
            }
        } else {
            int max_d = (int)(n + m);
            int v_size = 2 * max_d + 1;
            int offset = max_d;
            int *v = (int *)calloc((size_t)v_size, sizeof(int));
            int **trace = (int **)calloc((size_t)(max_d + 1), sizeof(int *));
            int found_d = -1;
            int d;

            if (!v || !trace) {
                free(v);
                free(trace);
                err = gp_set_error(GP_ERR_NOMEM, "out of memory in Myers diff");
                goto cleanup;
            }

            for (d = 0; d <= max_d; d++) {
                int k;
                trace[d] = (int *)malloc((size_t)v_size * sizeof(int));
                if (!trace[d]) {
                    err = gp_set_error(GP_ERR_NOMEM, "out of memory saving Myers trace");
                    break;
                }
                memcpy(trace[d], v, (size_t)v_size * sizeof(int));

                for (k = -d; k <= d; k += 2) {
                    int x, y;
                    if (k == -d || (k != d && v[offset + k - 1] < v[offset + k + 1])) {
                        x = v[offset + k + 1]; /* down (insertion) */
                    } else {
                        x = v[offset + k - 1] + 1; /* right (deletion) */
                    }
                    y = x - k;
                    while (x < (int)n && y < (int)m && gp_lines_equal(&am[x], &bm[y])) {
                        x++;
                        y++;
                    }
                    v[offset + k] = x;
                    if (x >= (int)n && y >= (int)m) {
                        found_d = d;
                        break;
                    }
                }
                if (found_d >= 0) break;
            }

            if (err == GP_OK && found_d >= 0) {
                /* Backtrack edit steps in reverse */
                typedef struct gp_step {
                    gp_diff_line_origin_t op;
                    int x;
                    int y;
                } gp_step;

                gp_step *steps = NULL;
                size_t s_count = 0, s_cap = 0;
                int x = (int)n;
                int y = (int)m;

                for (d = found_d; d >= 0; d--) {
                    int *vd = trace[d];
                    int k = x - y;
                    int prev_k, prev_x, prev_y;

                    if (d == 0) {
                        prev_x = 0;
                        prev_y = 0;
                    } else {
                        if (k == -d || (k != d && vd[offset + k - 1] < vd[offset + k + 1])) {
                            prev_k = k + 1;
                        } else {
                            prev_k = k - 1;
                        }
                        prev_x = vd[offset + prev_k];
                        prev_y = prev_x - prev_k;
                    }

                    while (x > prev_x && y > prev_y) {
                        x--;
                        y--;
                        if (s_count == s_cap) {
                            size_t nc = s_cap ? s_cap * 2 : 64;
                            gp_step *tmp = (gp_step *)realloc(steps, nc * sizeof(gp_step));
                            if (!tmp) { err = gp_set_error(GP_ERR_NOMEM, "oom"); break; }
                            steps = tmp; s_cap = nc;
                        }
                        steps[s_count].op = GP_DIFF_LINE_CONTEXT;
                        steps[s_count].x = x;
                        steps[s_count].y = y;
                        s_count++;
                    }
                    if (err != GP_OK) break;

                    if (d > 0) {
                        if (s_count == s_cap) {
                            size_t nc = s_cap ? s_cap * 2 : 64;
                            gp_step *tmp = (gp_step *)realloc(steps, nc * sizeof(gp_step));
                            if (!tmp) { err = gp_set_error(GP_ERR_NOMEM, "oom"); break; }
                            steps = tmp; s_cap = nc;
                        }
                        if (x == prev_x) {
                            y--;
                            steps[s_count].op = GP_DIFF_LINE_ADDITION;
                            steps[s_count].x = x;
                            steps[s_count].y = y;
                        } else {
                            x--;
                            steps[s_count].op = GP_DIFF_LINE_DELETION;
                            steps[s_count].x = x;
                            steps[s_count].y = y;
                        }
                        s_count++;
                    }
                }

                if (err == GP_OK) {
                    for (i = s_count; i > 0; i--) {
                        const gp_step *st = &steps[i - 1];
                        if (st->op == GP_DIFF_LINE_CONTEXT) {
                            err = gp_push_diff_line(&res, &res_count, &res_cap,
                                                    GP_DIFF_LINE_CONTEXT,
                                                    prefix + (size_t)st->x + 1,
                                                    prefix + (size_t)st->y + 1,
                                                    &am[st->x]);
                        } else if (st->op == GP_DIFF_LINE_DELETION) {
                            err = gp_push_diff_line(&res, &res_count, &res_cap,
                                                    GP_DIFF_LINE_DELETION,
                                                    prefix + (size_t)st->x + 1, 0,
                                                    &am[st->x]);
                        } else {
                            err = gp_push_diff_line(&res, &res_count, &res_cap,
                                                    GP_DIFF_LINE_ADDITION,
                                                    0, prefix + (size_t)st->y + 1,
                                                    &bm[st->y]);
                        }
                        if (err != GP_OK) break;
                    }
                }
                free(steps);
            }

            for (d = 0; d <= max_d; d++) free(trace[d]);
            free(trace);
            free(v);
            if (err != GP_OK) goto cleanup;
        }
    }

    /* Emit common suffix */
    for (i = 0; i < suffix; i++) {
        size_t ai = a_count - suffix + i;
        size_t bi = b_count - suffix + i;
        err = gp_push_diff_line(&res, &res_count, &res_cap,
                                GP_DIFF_LINE_CONTEXT, ai + 1, bi + 1, &a[ai]);
        if (err != GP_OK) goto cleanup;
    }

    *out_lines = res;
    *out_count = res_count;
    res = NULL;

cleanup:
    free(a);
    free(b);
    if (res) gp_diff_lines_free(res, res_count);
    return err;
}

static gp_error_t gp_diff_add_file(
    gp_diff             *diff,
    const char          *path,
    gp_diff_delta_type_t type,
    const gp_oid        *old_oid,
    uint32_t             old_mode,
    const char          *old_data,
    size_t               old_len,
    const gp_oid        *new_oid,
    uint32_t             new_mode,
    const char          *new_data,
    size_t               new_len
) {
    gp_diff_file *f;
    gp_error_t err;

    if (diff->count == diff->cap) {
        size_t new_cap = diff->cap ? diff->cap * 2 : 16;
        gp_diff_file *tmp = (gp_diff_file *)realloc(diff->files, new_cap * sizeof(gp_diff_file));
        if (!tmp) return gp_set_error(GP_ERR_NOMEM, "out of memory growing diff file list");
        diff->files = tmp;
        diff->cap = new_cap;
    }

    f = &diff->files[diff->count];
    memset(f, 0, sizeof(*f));
    f->path = gp_diff_strndup(path, strlen(path));
    if (!f->path) return gp_set_error(GP_ERR_NOMEM, "out of memory copying diff path");

    f->type = type;
    if (old_oid) f->old_oid = *old_oid;
    if (new_oid) f->new_oid = *new_oid;
    f->old_mode = old_mode;
    f->new_mode = new_mode;
    f->is_binary = gp_is_binary_buf(old_data, old_len) || gp_is_binary_buf(new_data, new_len);

    if (!f->is_binary) {
        err = gp_diff_buffers(old_data, old_len, new_data, new_len, &f->lines, &f->line_count);
        if (err != GP_OK) {
            free(f->path);
            return err;
        }
    }

    diff->count++;
    return GP_OK;
}

static gp_error_t gp_diff_two_indices(
    const gp_repo  *repo,
    const gp_index *old_idx,
    const gp_index *new_idx,
    gp_diff        *out_diff
) {
    size_t i = 0, j = 0;
    gp_error_t err = GP_OK;

    memset(out_diff, 0, sizeof(*out_diff));

    while (i < old_idx->count || j < new_idx->count) {
        int cmp;
        if (i < old_idx->count && GP_INDEX_STAGE(&old_idx->entries[i]) != 0) { i++; continue; }
        if (j < new_idx->count && GP_INDEX_STAGE(&new_idx->entries[j]) != 0) { j++; continue; }

        if (i >= old_idx->count) {
            cmp = 1;
        } else if (j >= new_idx->count) {
            cmp = -1;
        } else {
            cmp = strcmp(old_idx->entries[i].path, new_idx->entries[j].path);
        }

        if (cmp < 0) {
            /* Deleted */
            const gp_index_entry *oe = &old_idx->entries[i++];
            gp_raw_object raw;
            err = gp_odb_read(repo->objects_dir, &oe->oid, &raw);
            if (err != GP_OK) break;
            err = gp_diff_add_file(out_diff, oe->path, GP_DELTA_DELETED,
                                   &oe->oid, oe->mode, (const char *)raw.data, raw.size,
                                   NULL, 0, "", 0);
            gp_raw_object_free(&raw);
            if (err != GP_OK) break;
        } else if (cmp > 0) {
            /* Added */
            const gp_index_entry *ne = &new_idx->entries[j++];
            gp_raw_object raw;
            err = gp_odb_read(repo->objects_dir, &ne->oid, &raw);
            if (err != GP_OK) break;
            err = gp_diff_add_file(out_diff, ne->path, GP_DELTA_ADDED,
                                   NULL, 0, "", 0,
                                   &ne->oid, ne->mode, (const char *)raw.data, raw.size);
            gp_raw_object_free(&raw);
            if (err != GP_OK) break;
        } else {
            /* Present in both */
            const gp_index_entry *oe = &old_idx->entries[i++];
            const gp_index_entry *ne = &new_idx->entries[j++];
            if (!gp_oid_equal(&oe->oid, &ne->oid) || oe->mode != ne->mode) {
                gp_raw_object oraw, nraw;
                err = gp_odb_read(repo->objects_dir, &oe->oid, &oraw);
                if (err != GP_OK) break;
                err = gp_odb_read(repo->objects_dir, &ne->oid, &nraw);
                if (err != GP_OK) {
                    gp_raw_object_free(&oraw);
                    break;
                }
                err = gp_diff_add_file(out_diff, oe->path, GP_DELTA_MODIFIED,
                                       &oe->oid, oe->mode, (const char *)oraw.data, oraw.size,
                                       &ne->oid, ne->mode, (const char *)nraw.data, nraw.size);
                gp_raw_object_free(&oraw);
                gp_raw_object_free(&nraw);
                if (err != GP_OK) break;
            }
        }
    }

    if (err != GP_OK) {
        gp_diff_free(out_diff);
    }
    return err;
}

GP_API gp_error_t gp_diff_trees(
    const gp_repo *repo,
    const gp_oid  *old_tree_oid,
    const gp_oid  *new_tree_oid,
    gp_diff       *out_diff
) {
    gp_index old_idx, new_idx;
    gp_error_t err = GP_OK;

    if (!repo || !out_diff) {
        return gp_set_error(GP_ERR_INVALID_ARG, "invalid diff_trees arguments");
    }

    gp_index_init(&old_idx);
    gp_index_init(&new_idx);

    if (old_tree_oid) {
        err = gp_index_read_tree(repo, old_tree_oid, &old_idx);
        if (err != GP_OK) goto cleanup;
    }
    if (new_tree_oid) {
        err = gp_index_read_tree(repo, new_tree_oid, &new_idx);
        if (err != GP_OK) goto cleanup;
    }

    err = gp_diff_two_indices(repo, &old_idx, &new_idx, out_diff);

cleanup:
    gp_index_free(&old_idx);
    gp_index_free(&new_idx);
    return err;
}

GP_API gp_error_t gp_diff_head_to_index(const gp_repo *repo, gp_diff *out_diff) {
    gp_index head_idx, idx;
    gp_oid head_oid;
    gp_error_t err = GP_OK;

    if (!repo || !out_diff) {
        return gp_set_error(GP_ERR_INVALID_ARG, "invalid diff_head_to_index arguments");
    }

    gp_index_init(&head_idx);
    gp_index_init(&idx);

    if (gp_ref_resolve(repo, "HEAD", &head_oid) == GP_OK) {
        gp_raw_object raw;
        gp_commit_obj commit;
        err = gp_odb_read(repo->objects_dir, &head_oid, &raw);
        if (err != GP_OK) goto cleanup;
        err = gp_commit_parse(raw.data, raw.size, &commit);
        gp_raw_object_free(&raw);
        if (err != GP_OK) goto cleanup;
        err = gp_index_read_tree(repo, &commit.tree, &head_idx);
        gp_commit_free(&commit);
        if (err != GP_OK) goto cleanup;
    }

    err = gp_index_read(repo, &idx);
    if (err != GP_OK) goto cleanup;

    err = gp_diff_two_indices(repo, &head_idx, &idx, out_diff);

cleanup:
    gp_index_free(&head_idx);
    gp_index_free(&idx);
    return err;
}

GP_API gp_error_t gp_diff_index_to_workdir(const gp_repo *repo, gp_diff *out_diff) {
    gp_index idx;
    size_t i;
    gp_error_t err = GP_OK;

    if (!repo || !out_diff) {
        return gp_set_error(GP_ERR_INVALID_ARG, "invalid diff_index_to_workdir arguments");
    }
    if (repo->is_bare || !repo->workdir) {
        return gp_set_error(GP_ERR_INVALID_ARG, "cannot diff workdir on a bare repository");
    }

    memset(out_diff, 0, sizeof(*out_diff));
    gp_index_init(&idx);

    err = gp_index_read(repo, &idx);
    if (err != GP_OK) goto cleanup;

    for (i = 0; i < idx.count; i++) {
        const gp_index_entry *ie = &idx.entries[i];
        gp_buf abs_path = GP_BUF_INIT;
        gp_buf wt_data = GP_BUF_INIT;
        gp_stat_info st;

        if (GP_INDEX_STAGE(ie) != 0) continue;

        err = gp_path_join(&abs_path, repo->workdir, ie->path);
        if (err != GP_OK) {
            gp_buf_free(&abs_path);
            goto cleanup;
        }

        if (gp_fs_stat(abs_path.data, &st) != GP_OK || (!st.is_file && !st.is_symlink)) {
            gp_raw_object oraw;
            err = gp_odb_read(repo->objects_dir, &ie->oid, &oraw);
            if (err == GP_OK) {
                err = gp_diff_add_file(out_diff, ie->path, GP_DELTA_DELETED,
                                       &ie->oid, ie->mode, (const char *)oraw.data, oraw.size,
                                       NULL, 0, "", 0);
                gp_raw_object_free(&oraw);
            }
        } else {
            gp_oid wt_oid;
            err = gp_fs_read_file(abs_path.data, &wt_data);
            if (err == GP_OK) {
                err = gp_odb_hash(GP_OBJ_BLOB, wt_data.data, wt_data.len, &wt_oid);
            }
            if (err == GP_OK && !gp_oid_equal(&wt_oid, &ie->oid)) {
                gp_raw_object oraw;
                err = gp_odb_read(repo->objects_dir, &ie->oid, &oraw);
                if (err == GP_OK) {
                    uint32_t new_mode = st.is_exec ? GP_MODE_EXEC : GP_MODE_BLOB;
                    err = gp_diff_add_file(out_diff, ie->path, GP_DELTA_MODIFIED,
                                           &ie->oid, ie->mode, (const char *)oraw.data, oraw.size,
                                           &wt_oid, new_mode, wt_data.data, wt_data.len);
                    gp_raw_object_free(&oraw);
                }
            }
        }

        gp_buf_free(&abs_path);
        gp_buf_free(&wt_data);
        if (err != GP_OK) goto cleanup;
    }

cleanup:
    gp_index_free(&idx);
    if (err != GP_OK) {
        gp_diff_free(out_diff);
    }
    return err;
}

GP_API gp_error_t gp_diff_format_unified(
    const gp_diff *diff,
    size_t         context_lines,
    char         **out_text
) {
    gp_buf buf = GP_BUF_INIT;
    size_t fi;
    gp_error_t err = GP_OK;

    if (!diff || !out_text) {
        return gp_set_error(GP_ERR_INVALID_ARG, "invalid diff_format_unified arguments");
    }

    for (fi = 0; fi < diff->count; fi++) {
        const gp_diff_file *f = &diff->files[fi];
        size_t i = 0;

        err = gp_buf_printf(&buf, "diff --git a/%s b/%s\n", f->path, f->path);
        if (err != GP_OK) goto fail;

        if (f->is_binary) {
            err = gp_buf_printf(&buf, "Binary files a/%s and b/%s differ\n", f->path, f->path);
            if (err != GP_OK) goto fail;
            continue;
        }

        if (f->type == GP_DELTA_ADDED) {
            err = gp_buf_printf(&buf, "--- /dev/null\n+++ b/%s\n", f->path);
        } else if (f->type == GP_DELTA_DELETED) {
            err = gp_buf_printf(&buf, "--- a/%s\n+++ /dev/null\n", f->path);
        } else {
            err = gp_buf_printf(&buf, "--- a/%s\n+++ b/%s\n", f->path, f->path);
        }
        if (err != GP_OK) goto fail;

        /* Group changed lines into unified diff hunks */
        while (i < f->line_count) {
            size_t hunk_start, hunk_end, k;
            size_t old_start = 0, old_count = 0, new_start = 0, new_count = 0;

            if (f->lines[i].origin == GP_DIFF_LINE_CONTEXT) {
                i++;
                continue;
            }

            hunk_start = (i > context_lines) ? (i - context_lines) : 0;
            hunk_end = i + 1;
            while (hunk_end < f->line_count) {
                if (f->lines[hunk_end].origin != GP_DIFF_LINE_CONTEXT) {
                    hunk_end++;
                } else {
                    /* Look ahead up to 2*context_lines for another change to merge hunks */
                    size_t look = hunk_end;
                    size_t ctx_run = 0;
                    bool another_change = false;
                    while (look < f->line_count && ctx_run < context_lines * 2) {
                        if (f->lines[look].origin != GP_DIFF_LINE_CONTEXT) {
                            another_change = true;
                            break;
                        }
                        look++;
                        ctx_run++;
                    }
                    if (another_change) {
                        hunk_end = look + 1;
                    } else {
                        size_t tail = (hunk_end + context_lines <= f->line_count)
                                      ? (hunk_end + context_lines) : f->line_count;
                        hunk_end = tail;
                        break;
                    }
                }
            }

            for (k = hunk_start; k < hunk_end; k++) {
                const gp_diff_line *ln = &f->lines[k];
                if (ln->origin != GP_DIFF_LINE_ADDITION) {
                    if (old_count == 0) old_start = ln->old_lineno;
                    old_count++;
                }
                if (ln->origin != GP_DIFF_LINE_DELETION) {
                    if (new_count == 0) new_start = ln->new_lineno;
                    new_count++;
                }
            }

            err = gp_buf_printf(&buf, "@@ -%lu,%lu +%lu,%lu @@\n",
                                (unsigned long)old_start, (unsigned long)old_count,
                                (unsigned long)new_start, (unsigned long)new_count);
            if (err != GP_OK) goto fail;

            for (k = hunk_start; k < hunk_end; k++) {
                const gp_diff_line *ln = &f->lines[k];
                err = gp_buf_putc(&buf, (char)ln->origin);
                if (err != GP_OK) goto fail;
                err = gp_buf_put(&buf, ln->text, ln->len);
                if (err != GP_OK) goto fail;
                err = gp_buf_putc(&buf, '\n');
                if (err != GP_OK) goto fail;
            }

            i = hunk_end;
        }
    }

    *out_text = gp_buf_detach(&buf, NULL);
    if (!*out_text) {
        return gp_set_error(GP_ERR_NOMEM, "out of memory finalizing unified diff");
    }
    return GP_OK;

fail:
    gp_buf_free(&buf);
    return err;
}
/* --- END src/diff.c --- */

/* --- BEGIN src/ops.c --- */
#include <stdlib.h>
#include <string.h>

static gp_error_t gp_stage_single_file(const gp_repo *repo, gp_index *idx, const char *rel_path) {
    gp_buf abs_path = GP_BUF_INIT;
    gp_buf content = GP_BUF_INIT;
    gp_stat_info st;
    gp_oid blob_oid;
    gp_index_entry entry;
    gp_error_t err;

    err = gp_path_join(&abs_path, repo->workdir, rel_path);
    if (err != GP_OK) goto cleanup;

    err = gp_fs_stat(abs_path.data, &st);
    if (err == GP_ERR_NOT_FOUND) {
        /* File deleted in workdir -> stage removal if tracked */
        err = gp_index_remove(idx, rel_path);
        goto cleanup;
    }
    if (err != GP_OK) goto cleanup;

    if (!st.is_file) {
        err = GP_OK;
        goto cleanup;
    }

    err = gp_fs_read_file(abs_path.data, &content);
    if (err != GP_OK) goto cleanup;

    err = gp_odb_write(repo->objects_dir, GP_OBJ_BLOB, content.data, content.len, &blob_oid);
    if (err != GP_OK) goto cleanup;

    memset(&entry, 0, sizeof(entry));
    entry.ctime_sec  = (uint32_t)st.ctime_sec;
    entry.ctime_nsec = st.ctime_nsec;
    entry.mtime_sec  = (uint32_t)st.mtime_sec;
    entry.mtime_nsec = st.mtime_nsec;
    entry.dev        = st.dev;
    entry.ino        = st.ino;
    entry.mode       = st.is_exec ? GP_MODE_EXEC : GP_MODE_BLOB;
    entry.uid        = st.uid;
    entry.gid        = st.gid;
    entry.file_size  = (uint32_t)st.size;
    entry.oid        = blob_oid;
    entry.flags      = 0;
    entry.path       = (char *)rel_path;

    err = gp_index_add_entry(idx, &entry);

cleanup:
    gp_buf_free(&abs_path);
    gp_buf_free(&content);
    return err;
}

typedef struct gp_add_walk_ctx {
    const gp_repo        *repo;
    gp_index             *idx;
    const gp_ignore_list *ignores;
    const char           *rel_prefix;
} gp_add_walk_ctx;

static gp_error_t gp_add_walk_dir(gp_add_walk_ctx *ctx, const char *abs_dir, const char *rel_prefix);

static gp_error_t gp_add_walk_cb(const char *name, bool is_dir, void *payload) {
    gp_add_walk_ctx *ctx = (gp_add_walk_ctx *)payload;
    gp_buf rel = GP_BUF_INIT;
    gp_buf abs_path = GP_BUF_INIT;
    gp_error_t err = GP_OK;

    if (strcmp(name, ".git") == 0) return GP_OK;

    if (ctx->rel_prefix && ctx->rel_prefix[0] != '\0') {
        err = gp_buf_printf(&rel, "%s/%s", ctx->rel_prefix, name);
    } else {
        err = gp_buf_puts(&rel, name);
    }
    if (err != GP_OK) goto cleanup;

    if (gp_ignore_match(ctx->ignores, rel.data, is_dir)) {
        goto cleanup;
    }

    if (is_dir) {
        err = gp_path_join(&abs_path, ctx->repo->workdir, rel.data);
        if (err == GP_OK) {
            err = gp_add_walk_dir(ctx, abs_path.data, rel.data);
        }
    } else {
        err = gp_stage_single_file(ctx->repo, ctx->idx, rel.data);
    }

cleanup:
    gp_buf_free(&rel);
    gp_buf_free(&abs_path);
    return err;
}

static gp_error_t gp_add_walk_dir(gp_add_walk_ctx *ctx, const char *abs_dir, const char *rel_prefix) {
    gp_add_walk_ctx sub = *ctx;
    sub.rel_prefix = rel_prefix;
    return gp_fs_listdir(abs_dir, gp_add_walk_cb, &sub);
}

GP_API gp_error_t gp_add(const gp_repo *repo, const char *rel_path) {
    gp_index idx;
    gp_ignore_list ignores;
    gp_buf norm = GP_BUF_INIT;
    gp_buf abs_path = GP_BUF_INIT;
    gp_error_t err = GP_OK;

    if (!repo || !rel_path) {
        return gp_set_error(GP_ERR_INVALID_ARG, "invalid gp_add arguments");
    }
    if (repo->is_bare || !repo->workdir) {
        return gp_set_error(GP_ERR_INVALID_ARG, "cannot stage files in a bare repository");
    }

    gp_index_init(&idx);
    gp_ignore_init(&ignores);

    err = gp_index_read(repo, &idx);
    if (err != GP_OK) goto cleanup;

    err = gp_ignore_load_repo(repo, &ignores);
    if (err != GP_OK) goto cleanup;

    if (rel_path[0] == '\0' || strcmp(rel_path, ".") == 0) {
        /* Stage all non-ignored files + remove deleted tracked files */
        size_t i;
        gp_add_walk_ctx wctx;

        for (i = 0; i < idx.count; ) {
            gp_buf fp = GP_BUF_INIT;
            bool exists = false;
            if (gp_path_join(&fp, repo->workdir, idx.entries[i].path) == GP_OK) {
                exists = gp_fs_exists(fp.data);
            }
            gp_buf_free(&fp);
            if (!exists) {
                gp_index_remove(&idx, idx.entries[i].path);
            } else {
                i++;
            }
        }

        wctx.repo = repo;
        wctx.idx = &idx;
        wctx.ignores = &ignores;
        wctx.rel_prefix = "";
        err = gp_add_walk_dir(&wctx, repo->workdir, "");
    } else {
        err = gp_path_normalize(&norm, rel_path);
        if (err != GP_OK) goto cleanup;

        /* Strip leading "./" or "/" if any */
        {
            const char *clean = norm.data;
            if (strncmp(clean, "./", 2) == 0) clean += 2;
            while (*clean == '/') clean++;

            err = gp_path_join(&abs_path, repo->workdir, clean);
            if (err != GP_OK) goto cleanup;

            if (gp_fs_is_dir(abs_path.data)) {
                gp_add_walk_ctx wctx;
                wctx.repo = repo;
                wctx.idx = &idx;
                wctx.ignores = &ignores;
                wctx.rel_prefix = clean;
                err = gp_add_walk_dir(&wctx, abs_path.data, clean);
            } else {
                err = gp_stage_single_file(repo, &idx, clean);
            }
        }
    }

    if (err == GP_OK) {
        err = gp_index_write(repo, &idx);
    }

cleanup:
    gp_index_free(&idx);
    gp_ignore_free(&ignores);
    gp_buf_free(&norm);
    gp_buf_free(&abs_path);
    return err;
}

GP_API gp_error_t gp_remove(const gp_repo *repo, const char *rel_path, bool remove_from_workdir) {
    gp_index idx;
    gp_buf norm = GP_BUF_INIT;
    gp_buf abs_path = GP_BUF_INIT;
    gp_error_t err;

    if (!repo || !rel_path || rel_path[0] == '\0') {
        return gp_set_error(GP_ERR_INVALID_ARG, "invalid gp_remove arguments");
    }
    if (repo->is_bare || !repo->workdir) {
        return gp_set_error(GP_ERR_INVALID_ARG, "cannot remove files from a bare repository");
    }

    gp_index_init(&idx);
    err = gp_path_normalize(&norm, rel_path);
    if (err != GP_OK) goto cleanup;

    err = gp_index_read(repo, &idx);
    if (err != GP_OK) goto cleanup;

    err = gp_index_remove(&idx, norm.data);
    if (err != GP_OK) goto cleanup;

    err = gp_index_write(repo, &idx);
    if (err != GP_OK) goto cleanup;

    if (remove_from_workdir) {
        err = gp_path_join(&abs_path, repo->workdir, norm.data);
        if (err == GP_OK && gp_fs_exists(abs_path.data)) {
            err = gp_fs_remove(abs_path.data);
        }
    }

cleanup:
    gp_index_free(&idx);
    gp_buf_free(&norm);
    gp_buf_free(&abs_path);
    return err;
}

static gp_error_t gp_resolve_sig(
    const gp_repo      *repo,
    const gp_signature *in_sig,
    gp_config          *cfg_cache,
    bool               *cfg_loaded,
    gp_signature       *out_sig
) {
    memset(out_sig, 0, sizeof(*out_sig));
    if (in_sig && in_sig->name && in_sig->email) {
        out_sig->name = in_sig->name;
        out_sig->email = in_sig->email;
        out_sig->time = (in_sig->time != 0) ? in_sig->time : gp_time_now_utc();
        out_sig->tz_offset_minutes = in_sig->tz_offset_minutes;
        return GP_OK;
    }

    if (!*cfg_loaded) {
        gp_config_init(cfg_cache);
        (void)gp_repo_load_config(repo, cfg_cache);
        *cfg_loaded = true;
    }

    {
        const char *name = (in_sig && in_sig->name) ? in_sig->name
                         : gp_config_get(cfg_cache, "user", NULL, "name");
        const char *email = (in_sig && in_sig->email) ? in_sig->email
                          : gp_config_get(cfg_cache, "user", NULL, "email");
        if (!name || !email) {
            return gp_set_error(GP_ERR_INVALID_ARG,
                                "author/committer name and email not provided and not found in .git/config");
        }
        out_sig->name = (char *)name;
        out_sig->email = (char *)email;
        out_sig->time = (in_sig && in_sig->time != 0) ? in_sig->time : gp_time_now_utc();
        out_sig->tz_offset_minutes = in_sig ? in_sig->tz_offset_minutes : 0;
        return GP_OK;
    }
}

GP_API gp_error_t gp_commit(
    const gp_repo      *repo,
    const char         *message,
    const gp_signature *author,
    const gp_signature *committer,
    gp_oid             *out_commit_oid
) {
    gp_index idx;
    gp_config cfg;
    bool cfg_loaded = false;
    gp_oid tree_oid, parent_oid, commit_oid;
    bool has_parent = false;
    gp_commit_obj commit_obj;
    uint8_t *raw = NULL;
    size_t raw_len = 0;
    gp_ref head_ref;
    gp_buf reflog_msg = GP_BUF_INIT;
    gp_error_t err;

    if (!repo || !message || message[0] == '\0') {
        return gp_set_error(GP_ERR_INVALID_ARG, "invalid gp_commit arguments");
    }

    gp_index_init(&idx);
    gp_config_init(&cfg);
    memset(&head_ref, 0, sizeof(head_ref));
    memset(&commit_obj, 0, sizeof(commit_obj));

    err = gp_index_read(repo, &idx);
    if (err != GP_OK) goto cleanup;

    err = gp_index_write_tree(repo, &idx, &tree_oid);
    if (err != GP_OK) goto cleanup;

    if (gp_ref_resolve(repo, "HEAD", &parent_oid) == GP_OK) {
        has_parent = true;
    }

    commit_obj.tree = tree_oid;
    if (has_parent) {
        commit_obj.parents = &parent_oid;
        commit_obj.parent_count = 1;
    }

    err = gp_resolve_sig(repo, author, &cfg, &cfg_loaded, &commit_obj.author);
    if (err != GP_OK) goto cleanup;
    err = gp_resolve_sig(repo, committer ? committer : author, &cfg, &cfg_loaded, &commit_obj.committer);
    if (err != GP_OK) goto cleanup;

    /* Ensure trailing newline on commit message (Git convention) */
    {
        gp_buf msg_buf = GP_BUF_INIT;
        size_t mlen = strlen(message);
        err = gp_buf_put(&msg_buf, message, mlen);
        if (err == GP_OK && message[mlen - 1] != '\n') {
            err = gp_buf_putc(&msg_buf, '\n');
        }
        if (err != GP_OK) {
            gp_buf_free(&msg_buf);
            goto cleanup;
        }
        commit_obj.message = msg_buf.data;
        err = gp_commit_serialize(&commit_obj, &raw, &raw_len);
        gp_buf_free(&msg_buf);
        if (err != GP_OK) goto cleanup;
    }

    err = gp_odb_write(repo->objects_dir, GP_OBJ_COMMIT, raw, raw_len, &commit_oid);
    if (err != GP_OK) goto cleanup;

    /* Format one-line reflog summary */
    {
        const char *nl = strchr(message, '\n');
        size_t flen = nl ? (size_t)(nl - message) : strlen(message);
        err = gp_buf_puts(&reflog_msg, has_parent ? "commit: " : "commit (initial): ");
        if (err == GP_OK) err = gp_buf_put(&reflog_msg, message, flen);
        if (err != GP_OK) goto cleanup;
    }

    /* Update target branch if HEAD is symbolic, else update detached HEAD */
    err = gp_ref_lookup(repo, "HEAD", &head_ref);
    if (err != GP_OK) goto cleanup;

    if (head_ref.type == GP_REF_SYMBOLIC) {
        err = gp_ref_write_direct(repo, head_ref.symref_target, &commit_oid,
                                  reflog_msg.data, &commit_obj.committer);
    } else {
        err = gp_ref_write_direct(repo, "HEAD", &commit_oid,
                                  reflog_msg.data, &commit_obj.committer);
    }
    if (err != GP_OK) goto cleanup;

    if (out_commit_oid) *out_commit_oid = commit_oid;

cleanup:
    free(raw);
    gp_ref_free(&head_ref);
    gp_buf_free(&reflog_msg);
    gp_index_free(&idx);
    if (cfg_loaded) gp_config_free(&cfg);
    return err;
}

/* ============================================================================
 * Commit History Walker (gp_log)
 * ============================================================================ */

typedef struct gp_oid_set {
    gp_oid *items;
    size_t  count;
    size_t  cap;
} gp_oid_set;

static bool gp_oid_set_contains(const gp_oid_set *set, const gp_oid *oid) {
    size_t i;
    for (i = 0; i < set->count; i++) {
        if (gp_oid_equal(&set->items[i], oid)) return true;
    }
    return false;
}

static gp_error_t gp_oid_set_add(gp_oid_set *set, const gp_oid *oid) {
    if (gp_oid_set_contains(set, oid)) return GP_OK;
    if (set->count == set->cap) {
        size_t new_cap = set->cap ? set->cap * 2 : 32;
        gp_oid *tmp = (gp_oid *)realloc(set->items, new_cap * sizeof(gp_oid));
        if (!tmp) return gp_set_error(GP_ERR_NOMEM, "out of memory growing oid set");
        set->items = tmp;
        set->cap = new_cap;
    }
    set->items[set->count++] = *oid;
    return GP_OK;
}

typedef struct gp_log_node {
    gp_oid        oid;
    gp_commit_obj commit;
} gp_log_node;

GP_API void gp_log_list_free(gp_log_list *list) {
    size_t i;
    if (!list) return;
    for (i = 0; i < list->count; i++) {
        gp_commit_free(&list->entries[i].commit);
    }
    free(list->entries);
    list->entries = NULL;
    list->count = 0;
    list->cap = 0;
}

static gp_error_t gp_log_load_commit(const gp_repo *repo, const gp_oid *oid, gp_commit_obj *out) {
    gp_raw_object raw;
    gp_error_t err = gp_odb_read(repo->objects_dir, oid, &raw);
    if (err != GP_OK) return err;
    if (raw.type != GP_OBJ_COMMIT) {
        gp_raw_object_free(&raw);
        return gp_set_error(GP_ERR_INVALID_ARG, "object is not a commit");
    }
    err = gp_commit_parse(raw.data, raw.size, out);
    gp_raw_object_free(&raw);
    return err;
}

GP_API gp_error_t gp_log(
    const gp_repo *repo,
    const char    *start_rev,
    size_t         max_count,
    gp_log_list   *out
) {
    gp_oid start_oid;
    gp_oid_set seen = { NULL, 0, 0 };
    gp_log_node *frontier = NULL;
    size_t f_count = 0, f_cap = 0;
    gp_error_t err = GP_OK;
    size_t i;

    if (!repo || !out) {
        return gp_set_error(GP_ERR_INVALID_ARG, "invalid gp_log arguments");
    }
    memset(out, 0, sizeof(*out));

    err = gp_ref_dwim(repo, start_rev ? start_rev : "HEAD", &start_oid);
    if (err != GP_OK) return err;

    /* Peel tag if start_rev resolved to an annotated tag */
    {
        gp_raw_object raw;
        int depth;
        for (depth = 0; depth < 8; depth++) {
            err = gp_odb_read(repo->objects_dir, &start_oid, &raw);
            if (err != GP_OK) goto cleanup;
            if (raw.type == GP_OBJ_TAG) {
                gp_tag_obj tag;
                err = gp_tag_parse(raw.data, raw.size, &tag);
                gp_raw_object_free(&raw);
                if (err != GP_OK) goto cleanup;
                start_oid = tag.target;
                gp_tag_free(&tag);
            } else {
                gp_raw_object_free(&raw);
                break;
            }
        }
    }

    /* Seed frontier with start_oid */
    f_cap = 16;
    frontier = (gp_log_node *)malloc(f_cap * sizeof(gp_log_node));
    if (!frontier) {
        err = gp_set_error(GP_ERR_NOMEM, "out of memory allocating log frontier");
        goto cleanup;
    }

    err = gp_log_load_commit(repo, &start_oid, &frontier[0].commit);
    if (err != GP_OK) goto cleanup;
    frontier[0].oid = start_oid;
    f_count = 1;
    err = gp_oid_set_add(&seen, &start_oid);
    if (err != GP_OK) goto cleanup;

    while (f_count > 0 && (max_count == 0 || out->count < max_count)) {
        /* Pick node with highest committer timestamp */
        size_t best = 0;
        gp_log_node cur;
        for (i = 1; i < f_count; i++) {
            if (frontier[i].commit.committer.time > frontier[best].commit.committer.time) {
                best = i;
            }
        }
        cur = frontier[best];
        frontier[best] = frontier[--f_count];

        /* Append to output list */
        if (out->count == out->cap) {
            size_t new_cap = out->cap ? out->cap * 2 : 32;
            gp_log_entry *tmp = (gp_log_entry *)realloc(out->entries, new_cap * sizeof(gp_log_entry));
            if (!tmp) {
                gp_commit_free(&cur.commit);
                err = gp_set_error(GP_ERR_NOMEM, "out of memory growing log list");
                goto cleanup;
            }
            out->entries = tmp;
            out->cap = new_cap;
        }
        out->entries[out->count].oid = cur.oid;
        out->entries[out->count].commit = cur.commit;
        out->count++;

        /* Enqueue unseen parents */
        for (i = 0; i < cur.commit.parent_count; i++) {
            const gp_oid *poid = &cur.commit.parents[i];
            if (gp_oid_set_contains(&seen, poid)) continue;

            if (f_count == f_cap) {
                size_t new_cap = f_cap * 2;
                gp_log_node *tmp = (gp_log_node *)realloc(frontier, new_cap * sizeof(gp_log_node));
                if (!tmp) {
                    err = gp_set_error(GP_ERR_NOMEM, "out of memory growing log frontier");
                    goto cleanup;
                }
                frontier = tmp;
                f_cap = new_cap;
            }

            err = gp_log_load_commit(repo, poid, &frontier[f_count].commit);
            if (err != GP_OK) goto cleanup;
            frontier[f_count].oid = *poid;
            f_count++;

            err = gp_oid_set_add(&seen, poid);
            if (err != GP_OK) goto cleanup;
        }
    }

cleanup:
    for (i = 0; i < f_count; i++) {
        gp_commit_free(&frontier[i].commit);
    }
    free(frontier);
    free(seen.items);
    if (err != GP_OK) {
        gp_log_list_free(out);
    }
    return err;
}

/* ============================================================================
 * Branches & Tags
 * ============================================================================ */

static gp_error_t gp_list_short_refs(
    const gp_repo *repo,
    const char    *prefix,
    char        ***out_names,
    size_t        *out_count
) {
    char **full_names = NULL;
    size_t count = 0;
    size_t plen = strlen(prefix);
    size_t i;
    gp_error_t err;

    err = gp_ref_list(repo, prefix, &full_names, &count);
    if (err != GP_OK) return err;

    for (i = 0; i < count; i++) {
        size_t slen = strlen(full_names[i]) - plen;
        memmove(full_names[i], full_names[i] + plen, slen + 1);
    }

    *out_names = full_names;
    *out_count = count;
    return GP_OK;
}

GP_API gp_error_t gp_branch_list(const gp_repo *repo, char ***out_names, size_t *out_count) {
    return gp_list_short_refs(repo, "refs/heads/", out_names, out_count);
}

GP_API gp_error_t gp_branch_current(const gp_repo *repo, char **out_name) {
    gp_ref head;
    const char *prefix = "refs/heads/";
    size_t plen = strlen(prefix);
    gp_error_t err;

    if (!repo || !out_name) {
        return gp_set_error(GP_ERR_INVALID_ARG, "invalid gp_branch_current arguments");
    }
    *out_name = NULL;

    err = gp_ref_lookup(repo, "HEAD", &head);
    if (err != GP_OK) return err;

    if (head.type != GP_REF_SYMBOLIC || strncmp(head.symref_target, prefix, plen) != 0) {
        gp_ref_free(&head);
        return gp_set_error(GP_ERR_NOT_FOUND, "HEAD is detached");
    }

    {
        size_t n = strlen(head.symref_target + plen);
        char *copy = (char *)malloc(n + 1);
        if (!copy) {
            gp_ref_free(&head);
            return gp_set_error(GP_ERR_NOMEM, "out of memory copying branch name");
        }
        memcpy(copy, head.symref_target + plen, n + 1);
        *out_name = copy;
    }
    gp_ref_free(&head);
    return GP_OK;
}

GP_API gp_error_t gp_branch_create(
    const gp_repo *repo,
    const char    *name,
    const char    *start_rev,
    bool           force
) {
    gp_buf full_ref = GP_BUF_INIT;
    gp_oid target_oid;
    gp_ref existing;
    gp_error_t err;

    if (!repo || !name || name[0] == '\0') {
        return gp_set_error(GP_ERR_INVALID_ARG, "invalid gp_branch_create arguments");
    }

    err = gp_ref_dwim(repo, start_rev ? start_rev : "HEAD", &target_oid);
    if (err != GP_OK) return err;

    err = gp_buf_printf(&full_ref, "refs/heads/%s", name);
    if (err != GP_OK) goto cleanup;

    if (!force && gp_ref_lookup(repo, full_ref.data, &existing) == GP_OK) {
        gp_ref_free(&existing);
        err = gp_set_error(GP_ERR_EXISTS, "branch already exists: %s", name);
        goto cleanup;
    }

    err = gp_ref_write_direct(repo, full_ref.data, &target_oid, "branch: Created", NULL);

cleanup:
    gp_buf_free(&full_ref);
    return err;
}

GP_API gp_error_t gp_branch_delete(const gp_repo *repo, const char *name) {
    char *cur = NULL;
    gp_buf full_ref = GP_BUF_INIT;
    gp_error_t err;

    if (!repo || !name || name[0] == '\0') {
        return gp_set_error(GP_ERR_INVALID_ARG, "invalid gp_branch_delete arguments");
    }

    if (gp_branch_current(repo, &cur) == GP_OK) {
        bool is_current = (strcmp(cur, name) == 0);
        free(cur);
        if (is_current) {
            return gp_set_error(GP_ERR_INVALID_ARG, "cannot delete currently checked-out branch '%s'", name);
        }
    }

    err = gp_buf_printf(&full_ref, "refs/heads/%s", name);
    if (err == GP_OK) {
        err = gp_ref_delete(repo, full_ref.data);
    }
    gp_buf_free(&full_ref);
    return err;
}

GP_API gp_error_t gp_branch_rename(
    const gp_repo *repo,
    const char    *old_name,
    const char    *new_name,
    bool           force
) {
    gp_buf old_ref = GP_BUF_INIT;
    gp_buf new_ref = GP_BUF_INIT;
    gp_oid target_oid;
    gp_ref existing;
    char *cur = NULL;
    bool was_current = false;
    gp_error_t err;

    if (!repo || !old_name || !new_name || old_name[0] == '\0' || new_name[0] == '\0') {
        return gp_set_error(GP_ERR_INVALID_ARG, "invalid gp_branch_rename arguments");
    }

    err = gp_buf_printf(&old_ref, "refs/heads/%s", old_name);
    if (err != GP_OK) goto cleanup;
    err = gp_buf_printf(&new_ref, "refs/heads/%s", new_name);
    if (err != GP_OK) goto cleanup;

    err = gp_ref_resolve(repo, old_ref.data, &target_oid);
    if (err != GP_OK) goto cleanup;

    if (!force && gp_ref_lookup(repo, new_ref.data, &existing) == GP_OK) {
        gp_ref_free(&existing);
        err = gp_set_error(GP_ERR_EXISTS, "branch already exists: %s", new_name);
        goto cleanup;
    }

    if (gp_branch_current(repo, &cur) == GP_OK) {
        was_current = (strcmp(cur, old_name) == 0);
        free(cur);
    }

    err = gp_ref_write_direct(repo, new_ref.data, &target_oid, "branch: renamed", NULL);
    if (err != GP_OK) goto cleanup;

    if (was_current) {
        err = gp_ref_write_symbolic(repo, "HEAD", new_ref.data);
        if (err != GP_OK) goto cleanup;
    }

    if (strcmp(old_name, new_name) != 0) {
        err = gp_ref_delete(repo, old_ref.data);
    }

cleanup:
    gp_buf_free(&old_ref);
    gp_buf_free(&new_ref);
    return err;
}

GP_API gp_error_t gp_tag_list(const gp_repo *repo, char ***out_names, size_t *out_count) {
    return gp_list_short_refs(repo, "refs/tags/", out_names, out_count);
}

GP_API gp_error_t gp_tag_create_lightweight(
    const gp_repo *repo,
    const char    *name,
    const char    *target_rev,
    bool           force
) {
    gp_buf full_ref = GP_BUF_INIT;
    gp_oid target_oid;
    gp_ref existing;
    gp_error_t err;

    if (!repo || !name || name[0] == '\0') {
        return gp_set_error(GP_ERR_INVALID_ARG, "invalid gp_tag_create_lightweight arguments");
    }

    err = gp_ref_dwim(repo, target_rev ? target_rev : "HEAD", &target_oid);
    if (err != GP_OK) return err;

    err = gp_buf_printf(&full_ref, "refs/tags/%s", name);
    if (err != GP_OK) goto cleanup;

    if (!force && gp_ref_lookup(repo, full_ref.data, &existing) == GP_OK) {
        gp_ref_free(&existing);
        err = gp_set_error(GP_ERR_EXISTS, "tag already exists: %s", name);
        goto cleanup;
    }

    err = gp_ref_write_direct(repo, full_ref.data, &target_oid, NULL, NULL);

cleanup:
    gp_buf_free(&full_ref);
    return err;
}

GP_API gp_error_t gp_tag_create_annotated(
    const gp_repo      *repo,
    const char         *name,
    const char         *target_rev,
    const char         *message,
    const gp_signature *tagger,
    bool                force,
    gp_oid             *out_tag_oid
) {
    gp_buf full_ref = GP_BUF_INIT;
    gp_oid target_oid, tag_oid;
    gp_raw_object target_raw;
    gp_tag_obj tag_obj;
    gp_config cfg;
    bool cfg_loaded = false;
    gp_ref existing;
    uint8_t *raw = NULL;
    size_t raw_len = 0;
    gp_error_t err;

    if (!repo || !name || name[0] == '\0' || !message) {
        return gp_set_error(GP_ERR_INVALID_ARG, "invalid gp_tag_create_annotated arguments");
    }

    gp_config_init(&cfg);
    memset(&tag_obj, 0, sizeof(tag_obj));
    memset(&target_raw, 0, sizeof(target_raw));

    err = gp_ref_dwim(repo, target_rev ? target_rev : "HEAD", &target_oid);
    if (err != GP_OK) return err;

    err = gp_buf_printf(&full_ref, "refs/tags/%s", name);
    if (err != GP_OK) goto cleanup;

    if (!force && gp_ref_lookup(repo, full_ref.data, &existing) == GP_OK) {
        gp_ref_free(&existing);
        err = gp_set_error(GP_ERR_EXISTS, "tag already exists: %s", name);
        goto cleanup;
    }

    err = gp_odb_read(repo->objects_dir, &target_oid, &target_raw);
    if (err != GP_OK) goto cleanup;

    tag_obj.target = target_oid;
    tag_obj.target_type = target_raw.type;
    tag_obj.name = (char *)name;
    tag_obj.has_tagger = true;
    err = gp_resolve_sig(repo, tagger, &cfg, &cfg_loaded, &tag_obj.tagger);
    gp_raw_object_free(&target_raw);
    if (err != GP_OK) goto cleanup;

    {
        gp_buf msg_buf = GP_BUF_INIT;
        size_t mlen = strlen(message);
        err = gp_buf_put(&msg_buf, message, mlen);
        if (err == GP_OK && (mlen == 0 || message[mlen - 1] != '\n')) {
            err = gp_buf_putc(&msg_buf, '\n');
        }
        if (err != GP_OK) {
            gp_buf_free(&msg_buf);
            goto cleanup;
        }
        tag_obj.message = msg_buf.data;
        err = gp_tag_serialize(&tag_obj, &raw, &raw_len);
        gp_buf_free(&msg_buf);
        if (err != GP_OK) goto cleanup;
    }

    err = gp_odb_write(repo->objects_dir, GP_OBJ_TAG, raw, raw_len, &tag_oid);
    if (err != GP_OK) goto cleanup;

    err = gp_ref_write_direct(repo, full_ref.data, &tag_oid, NULL, NULL);
    if (err == GP_OK && out_tag_oid) {
        *out_tag_oid = tag_oid;
    }

cleanup:
    free(raw);
    gp_buf_free(&full_ref);
    if (cfg_loaded) gp_config_free(&cfg);
    return err;
}

GP_API gp_error_t gp_tag_delete(const gp_repo *repo, const char *name) {
    gp_buf full_ref = GP_BUF_INIT;
    gp_error_t err;
    if (!repo || !name || name[0] == '\0') {
        return gp_set_error(GP_ERR_INVALID_ARG, "invalid gp_tag_delete arguments");
    }
    err = gp_buf_printf(&full_ref, "refs/tags/%s", name);
    if (err == GP_OK) {
        err = gp_ref_delete(repo, full_ref.data);
    }
    gp_buf_free(&full_ref);
    return err;
}

/* ============================================================================
 * Checkout & Reset
 * ============================================================================ */

static gp_error_t gp_workdir_apply_tree(const gp_repo *repo, const gp_oid *tree_oid) {
    gp_index old_idx, new_idx;
    size_t i;
    gp_error_t err;

    gp_index_init(&old_idx);
    gp_index_init(&new_idx);

    err = gp_index_read(repo, &old_idx);
    if (err != GP_OK) goto cleanup;

    err = gp_index_read_tree(repo, tree_oid, &new_idx);
    if (err != GP_OK) goto cleanup;

    /* Remove tracked files present in old_idx but not in new_idx */
    for (i = 0; i < old_idx.count; i++) {
        if (!gp_index_find(&new_idx, old_idx.entries[i].path, 0)) {
            gp_buf abs_path = GP_BUF_INIT;
            if (gp_path_join(&abs_path, repo->workdir, old_idx.entries[i].path) == GP_OK &&
                gp_fs_is_file(abs_path.data)) {
                (void)gp_fs_remove(abs_path.data);
            }
            gp_buf_free(&abs_path);
        }
    }

    /* Materialize files from new_idx to working tree and populate stat cache */
    for (i = 0; i < new_idx.count; i++) {
        gp_index_entry *ie = &new_idx.entries[i];
        gp_buf abs_path = GP_BUF_INIT;
        gp_raw_object blob;
        gp_stat_info st;

        err = gp_path_join(&abs_path, repo->workdir, ie->path);
        if (err != GP_OK) {
            gp_buf_free(&abs_path);
            goto cleanup;
        }

        err = gp_odb_read(repo->objects_dir, &ie->oid, &blob);
        if (err != GP_OK) {
            gp_buf_free(&abs_path);
            goto cleanup;
        }

        err = gp_fs_write_file(abs_path.data, blob.data, blob.size,
                               (ie->mode == GP_MODE_EXEC) ? 0755u : 0644u);
        gp_raw_object_free(&blob);
        if (err != GP_OK) {
            gp_buf_free(&abs_path);
            goto cleanup;
        }

        if (gp_fs_stat(abs_path.data, &st) == GP_OK) {
            ie->ctime_sec  = (uint32_t)st.ctime_sec;
            ie->ctime_nsec = st.ctime_nsec;
            ie->mtime_sec  = (uint32_t)st.mtime_sec;
            ie->mtime_nsec = st.mtime_nsec;
            ie->dev        = st.dev;
            ie->ino        = st.ino;
            ie->uid        = st.uid;
            ie->gid        = st.gid;
            ie->file_size  = (uint32_t)st.size;
        }
        gp_buf_free(&abs_path);
    }

    err = gp_index_write(repo, &new_idx);

cleanup:
    gp_index_free(&old_idx);
    gp_index_free(&new_idx);
    return err;
}

static bool gp_repo_has_tracked_changes(const gp_repo *repo) {
    gp_status_list st;
    size_t i;
    bool dirty = false;
    if (gp_status(repo, false, &st) != GP_OK) return false;
    for (i = 0; i < st.count; i++) {
        uint32_t f = st.entries[i].flags;
        if (f & (GP_STATUS_INDEX_NEW | GP_STATUS_INDEX_MODIFIED | GP_STATUS_INDEX_DELETED |
                 GP_STATUS_WT_MODIFIED | GP_STATUS_WT_DELETED | GP_STATUS_CONFLICTED)) {
            dirty = true;
            break;
        }
    }
    gp_status_list_free(&st);
    return dirty;
}

GP_API gp_error_t gp_checkout(const gp_repo *repo, const char *target, bool force) {
    gp_buf branch_ref = GP_BUF_INIT;
    gp_ref ref_check;
    bool is_branch = false;
    gp_oid target_oid;
    gp_commit_obj commit;
    gp_error_t err;

    if (!repo || !target || target[0] == '\0') {
        return gp_set_error(GP_ERR_INVALID_ARG, "invalid gp_checkout arguments");
    }
    if (repo->is_bare || !repo->workdir) {
        return gp_set_error(GP_ERR_INVALID_ARG, "cannot checkout in a bare repository");
    }

    if (!force && gp_repo_has_tracked_changes(repo)) {
        return gp_set_error(GP_ERR_DIRTY, "working tree or index has uncommitted changes");
    }

    err = gp_buf_printf(&branch_ref, "refs/heads/%s", target);
    if (err != GP_OK) goto cleanup;

    if (gp_ref_lookup(repo, branch_ref.data, &ref_check) == GP_OK) {
        is_branch = true;
        gp_ref_free(&ref_check);
        err = gp_ref_resolve(repo, branch_ref.data, &target_oid);
    } else {
        err = gp_ref_dwim(repo, target, &target_oid);
    }
    if (err != GP_OK) goto cleanup;

    /* Peel annotated tag if needed */
    {
        gp_raw_object raw;
        err = gp_odb_read(repo->objects_dir, &target_oid, &raw);
        if (err != GP_OK) goto cleanup;
        if (raw.type == GP_OBJ_TAG) {
            gp_tag_obj tag;
            err = gp_tag_parse(raw.data, raw.size, &tag);
            gp_raw_object_free(&raw);
            if (err != GP_OK) goto cleanup;
            target_oid = tag.target;
            gp_tag_free(&tag);
        } else {
            gp_raw_object_free(&raw);
        }
    }

    err = gp_log_load_commit(repo, &target_oid, &commit);
    if (err != GP_OK) goto cleanup;

    err = gp_workdir_apply_tree(repo, &commit.tree);
    gp_commit_free(&commit);
    if (err != GP_OK) goto cleanup;

    if (is_branch) {
        err = gp_ref_write_symbolic(repo, "HEAD", branch_ref.data);
    } else {
        err = gp_ref_write_direct(repo, "HEAD", &target_oid, "checkout: detached HEAD", NULL);
    }

cleanup:
    gp_buf_free(&branch_ref);
    return err;
}

GP_API gp_error_t gp_reset(const gp_repo *repo, const char *target_rev, gp_reset_mode_t mode) {
    gp_oid target_oid;
    gp_commit_obj commit;
    gp_ref head_ref;
    gp_error_t err;

    if (!repo) {
        return gp_set_error(GP_ERR_INVALID_ARG, "invalid gp_reset arguments");
    }
    if (mode == GP_RESET_HARD && (repo->is_bare || !repo->workdir)) {
        return gp_set_error(GP_ERR_INVALID_ARG, "cannot hard-reset a bare repository");
    }

    memset(&head_ref, 0, sizeof(head_ref));
    err = gp_ref_dwim(repo, target_rev ? target_rev : "HEAD", &target_oid);
    if (err != GP_OK) return err;

    err = gp_log_load_commit(repo, &target_oid, &commit);
    if (err != GP_OK) return err;

    /* Move HEAD (or current branch ref) */
    err = gp_ref_lookup(repo, "HEAD", &head_ref);
    if (err != GP_OK) {
        gp_commit_free(&commit);
        return err;
    }

    if (head_ref.type == GP_REF_SYMBOLIC) {
        err = gp_ref_write_direct(repo, head_ref.symref_target, &target_oid, "reset: moving", NULL);
    } else {
        err = gp_ref_write_direct(repo, "HEAD", &target_oid, "reset: moving", NULL);
    }
    gp_ref_free(&head_ref);
    if (err != GP_OK) {
        gp_commit_free(&commit);
        return err;
    }

    if (mode == GP_RESET_MIXED) {
        gp_index idx;
        gp_index_init(&idx);
        err = gp_index_read_tree(repo, &commit.tree, &idx);
        if (err == GP_OK) {
            err = gp_index_write(repo, &idx);
        }
        gp_index_free(&idx);
    } else if (mode == GP_RESET_HARD) {
        err = gp_workdir_apply_tree(repo, &commit.tree);
    }

    gp_commit_free(&commit);
    return err;
}
/* --- END src/ops.c --- */

/* --- BEGIN src/merge.c --- */
#include <stdlib.h>
#include <string.h>

/* ============================================================================
 * Merge-Base (Lowest Common Ancestor via BFS)
 * ============================================================================ */

typedef struct gp_bfs_list {
    gp_oid *items;
    size_t  count;
    size_t  cap;
} gp_bfs_list;

static bool gp_bfs_contains(const gp_bfs_list *list, const gp_oid *oid) {
    size_t i;
    for (i = 0; i < list->count; i++) {
        if (gp_oid_equal(&list->items[i], oid)) return true;
    }
    return false;
}

static gp_error_t gp_bfs_push(gp_bfs_list *list, const gp_oid *oid) {
    if (gp_bfs_contains(list, oid)) return GP_OK;
    if (list->count == list->cap) {
        size_t nc = list->cap ? list->cap * 2 : 32;
        gp_oid *tmp = (gp_oid *)realloc(list->items, nc * sizeof(gp_oid));
        if (!tmp) return gp_set_error(GP_ERR_NOMEM, "out of memory in merge-base BFS");
        list->items = tmp;
        list->cap = nc;
    }
    list->items[list->count++] = *oid;
    return GP_OK;
}

static gp_error_t gp_merge_load_commit(const gp_repo *repo, const gp_oid *oid, gp_commit_obj *out) {
    gp_raw_object raw;
    gp_error_t err = gp_odb_read(repo->objects_dir, oid, &raw);
    if (err != GP_OK) return err;
    if (raw.type != GP_OBJ_COMMIT) {
        gp_raw_object_free(&raw);
        return gp_set_error(GP_ERR_INVALID_ARG, "object is not a commit");
    }
    err = gp_commit_parse(raw.data, raw.size, out);
    gp_raw_object_free(&raw);
    return err;
}

GP_API gp_error_t gp_merge_base(
    const gp_repo *repo,
    const char    *rev_a,
    const char    *rev_b,
    gp_oid        *out_base_oid
) {
    gp_oid oid_a, oid_b;
    gp_bfs_list anc_a = { NULL, 0, 0 };
    gp_bfs_list queue_b = { NULL, 0, 0 };
    size_t idx = 0;
    gp_error_t err = GP_OK;

    if (!repo || !rev_a || !rev_b || !out_base_oid) {
        return gp_set_error(GP_ERR_INVALID_ARG, "invalid gp_merge_base arguments");
    }

    err = gp_ref_dwim(repo, rev_a, &oid_a);
    if (err != GP_OK) return err;
    err = gp_ref_dwim(repo, rev_b, &oid_b);
    if (err != GP_OK) return err;

    /* Collect all ancestors of A via BFS */
    err = gp_bfs_push(&anc_a, &oid_a);
    if (err != GP_OK) goto cleanup;

    while (idx < anc_a.count) {
        gp_commit_obj cm;
        size_t i;
        err = gp_merge_load_commit(repo, &anc_a.items[idx++], &cm);
        if (err != GP_OK) goto cleanup;
        for (i = 0; i < cm.parent_count; i++) {
            err = gp_bfs_push(&anc_a, &cm.parents[i]);
            if (err != GP_OK) {
                gp_commit_free(&cm);
                goto cleanup;
            }
        }
        gp_commit_free(&cm);
    }

    /* BFS from B; first commit in anc_a is the lowest common ancestor */
    idx = 0;
    err = gp_bfs_push(&queue_b, &oid_b);
    if (err != GP_OK) goto cleanup;

    while (idx < queue_b.count) {
        gp_oid cur = queue_b.items[idx++];
        gp_commit_obj cm;
        size_t i;

        if (gp_bfs_contains(&anc_a, &cur)) {
            *out_base_oid = cur;
            err = GP_OK;
            goto cleanup;
        }

        err = gp_merge_load_commit(repo, &cur, &cm);
        if (err != GP_OK) goto cleanup;
        for (i = 0; i < cm.parent_count; i++) {
            err = gp_bfs_push(&queue_b, &cm.parents[i]);
            if (err != GP_OK) {
                gp_commit_free(&cm);
                goto cleanup;
            }
        }
        gp_commit_free(&cm);
    }

    err = gp_set_error(GP_ERR_NOT_FOUND, "no common ancestor between '%s' and '%s'", rev_a, rev_b);

cleanup:
    free(anc_a.items);
    free(queue_b.items);
    return err;
}

/* ============================================================================
 * 3-Way Line-Level Merge
 * ============================================================================ */

typedef struct gp_m3_slice {
    const char *ptr;
    size_t      len;
} gp_m3_slice;

typedef struct gp_m3_hunk {
    size_t       base_start; /* 0-based inclusive */
    size_t       base_end;   /* 0-based exclusive */
    gp_m3_slice *lines;      /* replacement lines */
    size_t       line_count;
} gp_m3_hunk;

typedef struct gp_m3_hunk_list {
    gp_m3_hunk *items;
    size_t      count;
    size_t      cap;
} gp_m3_hunk_list;

static void gp_m3_hunks_free(gp_m3_hunk_list *hl) {
    size_t i;
    for (i = 0; i < hl->count; i++) {
        free(hl->items[i].lines);
    }
    free(hl->items);
    hl->items = NULL;
    hl->count = 0;
    hl->cap = 0;
}

static gp_error_t gp_m3_split_lines(const char *text, size_t len, gp_m3_slice **out, size_t *out_count) {
    gp_m3_slice *arr = NULL;
    size_t count = 0, cap = 0, pos = 0;
    *out = NULL;
    *out_count = 0;
    while (pos < len) {
        const char *nl = (const char *)memchr(text + pos, '\n', len - pos);
        size_t llen = nl ? (size_t)(nl - (text + pos)) : (len - pos);
        if (count == cap) {
            size_t nc = cap ? cap * 2 : 32;
            gp_m3_slice *tmp = (gp_m3_slice *)realloc(arr, nc * sizeof(gp_m3_slice));
            if (!tmp) { free(arr); return gp_set_error(GP_ERR_NOMEM, "oom"); }
            arr = tmp; cap = nc;
        }
        arr[count].ptr = text + pos;
        arr[count].len = llen;
        count++;
        pos = nl ? (size_t)((nl - text) + 1) : len;
    }
    *out = arr;
    *out_count = count;
    return GP_OK;
}

/* Extract edit hunks anchored to 0-based base line intervals from gp_diff_lines */
static gp_error_t gp_m3_extract_hunks(const gp_diff_line *dl, size_t dl_count, gp_m3_hunk_list *out) {
    size_t i = 0;
    size_t base_pos = 0;

    memset(out, 0, sizeof(*out));
    while (i < dl_count) {
        if (dl[i].origin == GP_DIFF_LINE_CONTEXT) {
            base_pos++;
            i++;
            continue;
        }
        {
            size_t b_start = base_pos;
            gp_m3_slice *repl = NULL;
            size_t r_count = 0, r_cap = 0;

            while (i < dl_count && dl[i].origin != GP_DIFF_LINE_CONTEXT) {
                if (dl[i].origin == GP_DIFF_LINE_DELETION) {
                    base_pos++;
                } else if (dl[i].origin == GP_DIFF_LINE_ADDITION) {
                    if (r_count == r_cap) {
                        size_t nc = r_cap ? r_cap * 2 : 8;
                        gp_m3_slice *tmp = (gp_m3_slice *)realloc(repl, nc * sizeof(gp_m3_slice));
                        if (!tmp) { free(repl); return gp_set_error(GP_ERR_NOMEM, "oom"); }
                        repl = tmp; r_cap = nc;
                    }
                    repl[r_count].ptr = dl[i].text;
                    repl[r_count].len = dl[i].len;
                    r_count++;
                }
                i++;
            }

            if (out->count == out->cap) {
                size_t nc = out->cap ? out->cap * 2 : 16;
                gp_m3_hunk *tmp = (gp_m3_hunk *)realloc(out->items, nc * sizeof(gp_m3_hunk));
                if (!tmp) { free(repl); return gp_set_error(GP_ERR_NOMEM, "oom"); }
                out->items = tmp; out->cap = nc;
            }
            out->items[out->count].base_start = b_start;
            out->items[out->count].base_end = base_pos;
            out->items[out->count].lines = repl;
            out->items[out->count].line_count = r_count;
            out->count++;
        }
    }
    return GP_OK;
}

static gp_error_t gp_m3_emit_line(gp_buf *buf, const char *ptr, size_t len) {
    gp_error_t err = gp_buf_put(buf, ptr, len);
    if (err == GP_OK) err = gp_buf_putc(buf, '\n');
    return err;
}

static gp_error_t gp_m3_render_side(
    const gp_m3_slice    *base_lines,
    const gp_m3_hunk_list *hl,
    size_t                h_start,
    size_t                h_end,
    size_t                base_lo,
    size_t                base_hi,
    gp_buf               *out
) {
    size_t b = base_lo;
    size_t h;
    gp_error_t err;

    gp_buf_clear(out);
    for (h = h_start; h < h_end; h++) {
        const gp_m3_hunk *hk = &hl->items[h];
        size_t k;
        while (b < hk->base_start) {
            err = gp_m3_emit_line(out, base_lines[b].ptr, base_lines[b].len);
            if (err != GP_OK) return err;
            b++;
        }
        for (k = 0; k < hk->line_count; k++) {
            err = gp_m3_emit_line(out, hk->lines[k].ptr, hk->lines[k].len);
            if (err != GP_OK) return err;
        }
        b = hk->base_end;
    }
    while (b < base_hi) {
        err = gp_m3_emit_line(out, base_lines[b].ptr, base_lines[b].len);
        if (err != GP_OK) return err;
        b++;
    }
    return GP_OK;
}

static bool gp_m3_hunks_overlap(const gp_m3_hunk *a, const gp_m3_hunk *b) {
    /* Pure insertions at the exact same point conflict */
    if (a->base_start == a->base_end && b->base_start == b->base_end) {
        return a->base_start == b->base_start;
    }
    return a->base_start < b->base_end && b->base_start < a->base_end;
}

static gp_error_t gp_merge_text_3way(
    const char *base_data,   size_t base_len,
    const char *ours_data,   size_t ours_len,
    const char *theirs_data, size_t theirs_len,
    const char *their_label,
    gp_buf     *out_merged,
    bool       *out_conflict
) {
    gp_diff_line *dl_o = NULL, *dl_t = NULL;
    size_t dl_o_cnt = 0, dl_t_cnt = 0;
    gp_m3_slice *base_lines = NULL;
    size_t base_count = 0;
    gp_m3_hunk_list ho, ht;
    size_t b = 0, io = 0, it = 0;
    gp_error_t err = GP_OK;

    memset(&ho, 0, sizeof(ho));
    memset(&ht, 0, sizeof(ht));
    gp_buf_clear(out_merged);
    *out_conflict = false;

    err = gp_m3_split_lines(base_data, base_len, &base_lines, &base_count);
    if (err != GP_OK) goto cleanup;

    err = gp_diff_buffers(base_data, base_len, ours_data, ours_len, &dl_o, &dl_o_cnt);
    if (err != GP_OK) goto cleanup;
    err = gp_diff_buffers(base_data, base_len, theirs_data, theirs_len, &dl_t, &dl_t_cnt);
    if (err != GP_OK) goto cleanup;

    err = gp_m3_extract_hunks(dl_o, dl_o_cnt, &ho);
    if (err != GP_OK) goto cleanup;
    err = gp_m3_extract_hunks(dl_t, dl_t_cnt, &ht);
    if (err != GP_OK) goto cleanup;

    while (io < ho.count || it < ht.count) {
        bool has_o = (io < ho.count);
        bool has_t = (it < ht.count);

        if (has_o && has_t && gp_m3_hunks_overlap(&ho.items[io], &ht.items[it])) {
            /* Expand overlapping region across both hunk lists */
            size_t lo = ho.items[io].base_start < ht.items[it].base_start
                        ? ho.items[io].base_start : ht.items[it].base_start;
            size_t hi = ho.items[io].base_end > ht.items[it].base_end
                        ? ho.items[io].base_end : ht.items[it].base_end;
            size_t o_start = io, t_start = it;
            io++;
            it++;

            for (;;) {
                bool extended = false;
                while (io < ho.count && ho.items[io].base_start < hi) {
                    if (ho.items[io].base_end > hi) hi = ho.items[io].base_end;
                    io++;
                    extended = true;
                }
                while (it < ht.count && ht.items[it].base_start < hi) {
                    if (ht.items[it].base_end > hi) hi = ht.items[it].base_end;
                    it++;
                    extended = true;
                }
                if (!extended) break;
            }

            while (b < lo) {
                err = gp_m3_emit_line(out_merged, base_lines[b].ptr, base_lines[b].len);
                if (err != GP_OK) goto cleanup;
                b++;
            }

            {
                gp_buf o_buf = GP_BUF_INIT;
                gp_buf t_buf = GP_BUF_INIT;
                err = gp_m3_render_side(base_lines, &ho, o_start, io, lo, hi, &o_buf);
                if (err == GP_OK) err = gp_m3_render_side(base_lines, &ht, t_start, it, lo, hi, &t_buf);
                if (err == GP_OK) {
                    if (o_buf.len == t_buf.len &&
                        (o_buf.len == 0 || memcmp(o_buf.data, t_buf.data, o_buf.len) == 0)) {
                        /* Identical changes on both sides -> clean! */
                        err = gp_buf_put(out_merged, o_buf.data, o_buf.len);
                    } else {
                        *out_conflict = true;
                        err = gp_buf_puts(out_merged, "<<<<<<< HEAD\n");
                        if (err == GP_OK && o_buf.len > 0) err = gp_buf_put(out_merged, o_buf.data, o_buf.len);
                        if (err == GP_OK) err = gp_buf_puts(out_merged, "=======\n");
                        if (err == GP_OK && t_buf.len > 0) err = gp_buf_put(out_merged, t_buf.data, t_buf.len);
                        if (err == GP_OK) err = gp_buf_printf(out_merged, ">>>>>>> %s\n", their_label);
                    }
                }
                gp_buf_free(&o_buf);
                gp_buf_free(&t_buf);
                if (err != GP_OK) goto cleanup;
            }
            b = hi;
        } else if (has_o && (!has_t || ho.items[io].base_start < ht.items[it].base_start ||
                   (ho.items[io].base_start == ht.items[it].base_start && ho.items[io].base_end <= ht.items[it].base_start))) {
            const gp_m3_hunk *hk = &ho.items[io++];
            size_t k;
            while (b < hk->base_start) {
                err = gp_m3_emit_line(out_merged, base_lines[b].ptr, base_lines[b].len);
                if (err != GP_OK) goto cleanup;
                b++;
            }
            for (k = 0; k < hk->line_count; k++) {
                err = gp_m3_emit_line(out_merged, hk->lines[k].ptr, hk->lines[k].len);
                if (err != GP_OK) goto cleanup;
            }
            b = hk->base_end;
        } else {
            const gp_m3_hunk *hk = &ht.items[it++];
            size_t k;
            while (b < hk->base_start) {
                err = gp_m3_emit_line(out_merged, base_lines[b].ptr, base_lines[b].len);
                if (err != GP_OK) goto cleanup;
                b++;
            }
            for (k = 0; k < hk->line_count; k++) {
                err = gp_m3_emit_line(out_merged, hk->lines[k].ptr, hk->lines[k].len);
                if (err != GP_OK) goto cleanup;
            }
            b = hk->base_end;
        }
    }

    while (b < base_count) {
        err = gp_m3_emit_line(out_merged, base_lines[b].ptr, base_lines[b].len);
        if (err != GP_OK) goto cleanup;
        b++;
    }

cleanup:
    gp_m3_hunks_free(&ho);
    gp_m3_hunks_free(&ht);
    gp_diff_lines_free(dl_o, dl_o_cnt);
    gp_diff_lines_free(dl_t, dl_t_cnt);
    free(base_lines);
    return err;
}

/* ============================================================================
 * High-Level Merge (gp_merge)
 * ============================================================================ */

static bool gp_merge_is_dirty(const gp_repo *repo) {
    gp_status_list st;
    size_t i;
    bool dirty = false;
    if (gp_status(repo, false, &st) != GP_OK) return false;
    for (i = 0; i < st.count; i++) {
        uint32_t f = st.entries[i].flags;
        if (f & (GP_STATUS_INDEX_NEW | GP_STATUS_INDEX_MODIFIED | GP_STATUS_INDEX_DELETED |
                 GP_STATUS_WT_MODIFIED | GP_STATUS_WT_DELETED | GP_STATUS_CONFLICTED)) {
            dirty = true;
            break;
        }
    }
    gp_status_list_free(&st);
    return dirty;
}

static gp_error_t gp_merge_add_stage(gp_index *idx, const gp_index_entry *src, uint8_t stage) {
    gp_index_entry e = *src;
    e.flags = (uint16_t)(((uint16_t)(stage & 3u)) << 12);
    return gp_index_add_entry(idx, &e);
}

static gp_error_t gp_merge_write_workdir_entry(
    const gp_repo        *repo,
    gp_index             *idx,
    const char           *path,
    uint32_t              mode,
    const void           *data,
    size_t                len,
    const gp_oid         *known_oid
) {
    gp_buf abs_path = GP_BUF_INIT;
    gp_oid oid;
    gp_stat_info st;
    gp_index_entry ie;
    gp_error_t err;

    if (known_oid) {
        oid = *known_oid;
    } else {
        err = gp_odb_write(repo->objects_dir, GP_OBJ_BLOB, data, len, &oid);
        if (err != GP_OK) return err;
    }

    err = gp_path_join(&abs_path, repo->workdir, path);
    if (err != GP_OK) {
        gp_buf_free(&abs_path);
        return err;
    }

    err = gp_fs_write_file(abs_path.data, data, len, (mode == GP_MODE_EXEC) ? 0755u : 0644u);
    if (err != GP_OK) {
        gp_buf_free(&abs_path);
        return err;
    }

    memset(&ie, 0, sizeof(ie));
    if (gp_fs_stat(abs_path.data, &st) == GP_OK) {
        ie.ctime_sec  = (uint32_t)st.ctime_sec;
        ie.ctime_nsec = st.ctime_nsec;
        ie.mtime_sec  = (uint32_t)st.mtime_sec;
        ie.mtime_nsec = st.mtime_nsec;
        ie.dev        = st.dev;
        ie.ino        = st.ino;
        ie.uid        = st.uid;
        ie.gid        = st.gid;
        ie.file_size  = (uint32_t)st.size;
    }
    ie.mode = mode;
    ie.oid = oid;
    ie.flags = 0;
    ie.path = (char *)path;
    gp_buf_free(&abs_path);

    return gp_index_add_entry(idx, &ie);
}

static gp_error_t gp_merge_collect_paths(
    const gp_index *a,
    const gp_index *b,
    const gp_index *c,
    char         ***out_paths,
    size_t         *out_count
) {
    char **paths = NULL;
    size_t count = 0, cap = 0;
    const gp_index *lists[3];
    int li;

    lists[0] = a; lists[1] = b; lists[2] = c;
    for (li = 0; li < 3; li++) {
        size_t i;
        for (i = 0; i < lists[li]->count; i++) {
            const char *p = lists[li]->entries[i].path;
            size_t j;
            bool exists = false;
            for (j = 0; j < count; j++) {
                if (strcmp(paths[j], p) == 0) { exists = true; break; }
            }
            if (!exists) {
                if (count == cap) {
                    size_t nc = cap ? cap * 2 : 32;
                    char **tmp = (char **)realloc(paths, nc * sizeof(char *));
                    if (!tmp) { free(paths); return gp_set_error(GP_ERR_NOMEM, "oom"); }
                    paths = tmp; cap = nc;
                }
                paths[count++] = (char *)p;
            }
        }
    }
    *out_paths = paths;
    *out_count = count;
    return GP_OK;
}

GP_API gp_error_t gp_merge(
    const gp_repo      *repo,
    const char         *their_rev,
    const char         *message,
    const gp_signature *author,
    const gp_signature *committer,
    gp_merge_status_t  *out_status,
    gp_oid             *out_commit_oid
) {
    gp_oid head_oid, their_oid, base_oid;
    gp_commit_obj cm_head, cm_theirs, cm_base;
    gp_index idx_base, idx_ours, idx_theirs, idx_merged;
    char **all_paths = NULL;
    size_t path_count = 0, i;
    bool any_conflict = false;
    gp_error_t err = GP_OK;

    if (!repo || !their_rev || their_rev[0] == '\0') {
        return gp_set_error(GP_ERR_INVALID_ARG, "invalid gp_merge arguments");
    }
    if (repo->is_bare || !repo->workdir) {
        return gp_set_error(GP_ERR_INVALID_ARG, "cannot merge in a bare repository");
    }
    if (gp_merge_is_dirty(repo)) {
        return gp_set_error(GP_ERR_DIRTY, "cannot merge with uncommitted changes");
    }

    memset(&cm_head, 0, sizeof(cm_head));
    memset(&cm_theirs, 0, sizeof(cm_theirs));
    memset(&cm_base, 0, sizeof(cm_base));
    gp_index_init(&idx_base);
    gp_index_init(&idx_ours);
    gp_index_init(&idx_theirs);
    gp_index_init(&idx_merged);

    err = gp_ref_resolve(repo, "HEAD", &head_oid);
    if (err != GP_OK) goto cleanup;
    err = gp_ref_dwim(repo, their_rev, &their_oid);
    if (err != GP_OK) goto cleanup;

    /* Already same commit? */
    if (gp_oid_equal(&head_oid, &their_oid)) {
        if (out_status) *out_status = GP_MERGE_UP_TO_DATE;
        if (out_commit_oid) *out_commit_oid = head_oid;
        err = GP_OK;
        goto cleanup;
    }

    err = gp_merge_base(repo, "HEAD", their_rev, &base_oid);
    if (err != GP_OK) goto cleanup;

    /* Already up to date (theirs is an ancestor of HEAD) */
    if (gp_oid_equal(&base_oid, &their_oid)) {
        if (out_status) *out_status = GP_MERGE_UP_TO_DATE;
        if (out_commit_oid) *out_commit_oid = head_oid;
        err = GP_OK;
        goto cleanup;
    }

    /* Fast-forward (HEAD is an ancestor of theirs) */
    if (gp_oid_equal(&base_oid, &head_oid)) {
        err = gp_reset(repo, their_rev, GP_RESET_HARD);
        if (err == GP_OK) {
            if (out_status) *out_status = GP_MERGE_FAST_FORWARD;
            if (out_commit_oid) *out_commit_oid = their_oid;
        }
        goto cleanup;
    }

    /* True 3-way merge */
    err = gp_merge_load_commit(repo, &head_oid, &cm_head);
    if (err != GP_OK) goto cleanup;
    err = gp_merge_load_commit(repo, &their_oid, &cm_theirs);
    if (err != GP_OK) goto cleanup;
    err = gp_merge_load_commit(repo, &base_oid, &cm_base);
    if (err != GP_OK) goto cleanup;

    err = gp_index_read_tree(repo, &cm_base.tree, &idx_base);
    if (err != GP_OK) goto cleanup;
    err = gp_index_read_tree(repo, &cm_head.tree, &idx_ours);
    if (err != GP_OK) goto cleanup;
    err = gp_index_read_tree(repo, &cm_theirs.tree, &idx_theirs);
    if (err != GP_OK) goto cleanup;

    err = gp_merge_collect_paths(&idx_base, &idx_ours, &idx_theirs, &all_paths, &path_count);
    if (err != GP_OK) goto cleanup;

    for (i = 0; i < path_count; i++) {
        const char *path = all_paths[i];
        const gp_index_entry *eb = gp_index_find(&idx_base, path, 0);
        const gp_index_entry *eo = gp_index_find(&idx_ours, path, 0);
        const gp_index_entry *et = gp_index_find(&idx_theirs, path, 0);

        bool same_ot = (eo && et && gp_oid_equal(&eo->oid, &et->oid) && eo->mode == et->mode) || (!eo && !et);
        bool same_bo = (eb && eo && gp_oid_equal(&eb->oid, &eo->oid) && eb->mode == eo->mode) || (!eb && !eo);
        bool same_bt = (eb && et && gp_oid_equal(&eb->oid, &et->oid) && eb->mode == et->mode) || (!eb && !et);

        if (same_ot || same_bt) {
            /* Keep ours */
            if (eo) {
                gp_raw_object raw;
                err = gp_odb_read(repo->objects_dir, &eo->oid, &raw);
                if (err != GP_OK) goto cleanup;
                err = gp_merge_write_workdir_entry(repo, &idx_merged, path, eo->mode,
                                                   raw.data, raw.size, &eo->oid);
                gp_raw_object_free(&raw);
                if (err != GP_OK) goto cleanup;
            }
        } else if (same_bo) {
            /* Take theirs */
            if (et) {
                gp_raw_object raw;
                err = gp_odb_read(repo->objects_dir, &et->oid, &raw);
                if (err != GP_OK) goto cleanup;
                err = gp_merge_write_workdir_entry(repo, &idx_merged, path, et->mode,
                                                   raw.data, raw.size, &et->oid);
                gp_raw_object_free(&raw);
                if (err != GP_OK) goto cleanup;
            } else {
                /* Deleted by theirs -> remove from workdir */
                gp_buf abs_path = GP_BUF_INIT;
                if (gp_path_join(&abs_path, repo->workdir, path) == GP_OK && gp_fs_is_file(abs_path.data)) {
                    (void)gp_fs_remove(abs_path.data);
                }
                gp_buf_free(&abs_path);
            }
        } else if (eo && et) {
            /* Both sides modified/added differently -> 3-way line merge */
            gp_raw_object rb = { GP_OBJ_INVALID, NULL, 0 };
            gp_raw_object ro = { GP_OBJ_INVALID, NULL, 0 };
            gp_raw_object rt = { GP_OBJ_INVALID, NULL, 0 };
            gp_buf merged = GP_BUF_INIT;
            bool file_conflict = false;

            if (eb) {
                err = gp_odb_read(repo->objects_dir, &eb->oid, &rb);
                if (err != GP_OK) goto cleanup;
            }
            err = gp_odb_read(repo->objects_dir, &eo->oid, &ro);
            if (err != GP_OK) { gp_raw_object_free(&rb); goto cleanup; }
            err = gp_odb_read(repo->objects_dir, &et->oid, &rt);
            if (err != GP_OK) { gp_raw_object_free(&rb); gp_raw_object_free(&ro); goto cleanup; }

            err = gp_merge_text_3way(
                rb.data ? (const char *)rb.data : "", rb.size,
                (const char *)ro.data, ro.size,
                (const char *)rt.data, rt.size,
                their_rev, &merged, &file_conflict
            );
            gp_raw_object_free(&rb);
            gp_raw_object_free(&ro);
            gp_raw_object_free(&rt);
            if (err != GP_OK) { gp_buf_free(&merged); goto cleanup; }

            if (!file_conflict) {
                err = gp_merge_write_workdir_entry(repo, &idx_merged, path, eo->mode,
                                                   merged.data ? merged.data : "", merged.len, NULL);
            } else {
                gp_buf abs_path = GP_BUF_INIT;
                any_conflict = true;
                err = gp_path_join(&abs_path, repo->workdir, path);
                if (err == GP_OK) {
                    err = gp_fs_write_file(abs_path.data, merged.data ? merged.data : "", merged.len, 0644);
                }
                gp_buf_free(&abs_path);
                if (err == GP_OK && eb) err = gp_merge_add_stage(&idx_merged, eb, 1);
                if (err == GP_OK)       err = gp_merge_add_stage(&idx_merged, eo, 2);
                if (err == GP_OK)       err = gp_merge_add_stage(&idx_merged, et, 3);
            }
            gp_buf_free(&merged);
            if (err != GP_OK) goto cleanup;
        } else {
            /* Modify/delete conflict */
            any_conflict = true;
            if (eb) err = gp_merge_add_stage(&idx_merged, eb, 1);
            if (err == GP_OK && eo) err = gp_merge_add_stage(&idx_merged, eo, 2);
            if (err == GP_OK && et) err = gp_merge_add_stage(&idx_merged, et, 3);
            if (err != GP_OK) goto cleanup;
        }
    }

    err = gp_index_write(repo, &idx_merged);
    if (err != GP_OK) goto cleanup;

    if (any_conflict) {
        gp_buf mh_path = GP_BUF_INIT;
        gp_buf mm_path = GP_BUF_INIT;
        char hex_line[GP_OID_HEX_SIZE + 1];

        gp_oid_to_hex(&their_oid, hex_line);
        hex_line[40] = '\n';
        hex_line[41] = '\0';

        if (gp_path_join(&mh_path, repo->git_dir, "MERGE_HEAD") == GP_OK) {
            (void)gp_fs_write_file(mh_path.data, hex_line, 41, 0644);
        }
        if (gp_path_join(&mm_path, repo->git_dir, "MERGE_MSG") == GP_OK) {
            gp_buf msg = GP_BUF_INIT;
            if (message) {
                (void)gp_buf_printf(&msg, "%s\n", message);
            } else {
                (void)gp_buf_printf(&msg, "Merge branch '%s'\n", their_rev);
            }
            (void)gp_fs_write_file(mm_path.data, msg.data, msg.len, 0644);
            gp_buf_free(&msg);
        }
        gp_buf_free(&mh_path);
        gp_buf_free(&mm_path);

        if (out_status) *out_status = GP_MERGE_CONFLICT;
        err = gp_set_error(GP_ERR_CONFLICT, "merge resulted in conflicts");
        goto cleanup;
    }

    /* Clean 3-way merge -> write 2-parent merge commit */
    {
        gp_oid tree_oid, merge_commit_oid;
        gp_oid parents[2];
        gp_commit_obj mc;
        gp_config cfg;
        gp_buf msg = GP_BUF_INIT;
        uint8_t *raw = NULL;
        size_t raw_len = 0;
        gp_ref head_ref;

        memset(&mc, 0, sizeof(mc));
        memset(&head_ref, 0, sizeof(head_ref));
        gp_config_init(&cfg);
        (void)gp_repo_load_config(repo, &cfg);

        err = gp_index_write_tree(repo, &idx_merged, &tree_oid);
        if (err != GP_OK) { gp_config_free(&cfg); goto cleanup; }

        parents[0] = head_oid;
        parents[1] = their_oid;
        mc.tree = tree_oid;
        mc.parents = parents;
        mc.parent_count = 2;

        mc.author.name = (author && author->name) ? author->name
                       : (char *)gp_config_get(&cfg, "user", NULL, "name");
        mc.author.email = (author && author->email) ? author->email
                        : (char *)gp_config_get(&cfg, "user", NULL, "email");
        mc.author.time = (author && author->time != 0) ? author->time : gp_time_now_utc();
        mc.author.tz_offset_minutes = author ? author->tz_offset_minutes : 0;

        if (!mc.author.name || !mc.author.email) {
            gp_config_free(&cfg);
            err = gp_set_error(GP_ERR_INVALID_ARG, "author name/email required for merge commit");
            goto cleanup;
        }

        if (committer && committer->name && committer->email) {
            mc.committer = *committer;
            if (mc.committer.time == 0) mc.committer.time = gp_time_now_utc();
        } else {
            mc.committer = mc.author;
        }

        if (message && message[0] != '\0') {
            size_t ml = strlen(message);
            err = gp_buf_put(&msg, message, ml);
            if (err == GP_OK && message[ml - 1] != '\n') err = gp_buf_putc(&msg, '\n');
        } else {
            err = gp_buf_printf(&msg, "Merge '%s'\n", their_rev);
        }
        if (err == GP_OK) {
            mc.message = msg.data;
            err = gp_commit_serialize(&mc, &raw, &raw_len);
        }
        if (err == GP_OK) {
            err = gp_odb_write(repo->objects_dir, GP_OBJ_COMMIT, raw, raw_len, &merge_commit_oid);
        }
        if (err == GP_OK) {
            err = gp_ref_lookup(repo, "HEAD", &head_ref);
        }
        if (err == GP_OK) {
            if (head_ref.type == GP_REF_SYMBOLIC) {
                err = gp_ref_write_direct(repo, head_ref.symref_target, &merge_commit_oid,
                                          "merge: committed", &mc.committer);
            } else {
                err = gp_ref_write_direct(repo, "HEAD", &merge_commit_oid,
                                          "merge: committed", &mc.committer);
            }
        }

        free(raw);
        gp_buf_free(&msg);
        gp_ref_free(&head_ref);
        gp_config_free(&cfg);

        if (err == GP_OK) {
            if (out_status) *out_status = GP_MERGE_COMMITTED;
            if (out_commit_oid) *out_commit_oid = merge_commit_oid;
        }
    }

cleanup:
    free(all_paths);
    gp_commit_free(&cm_head);
    gp_commit_free(&cm_theirs);
    gp_commit_free(&cm_base);
    gp_index_free(&idx_base);
    gp_index_free(&idx_ours);
    gp_index_free(&idx_theirs);
    gp_index_free(&idx_merged);
    return err;
}
/* --- END src/merge.c --- */

#endif /* GITPORT_IMPLEMENTATION_INCLUDED */
#endif /* GITPORT_IMPLEMENTATION */
