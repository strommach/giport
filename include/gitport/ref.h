#ifndef GITPORT_REF_H
#define GITPORT_REF_H

#include "common.h"
#include "object.h"
#include "repo.h"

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
