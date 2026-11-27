#ifndef GITPORT_INTERNAL_PACK_H
#define GITPORT_INTERNAL_PACK_H

#include "gitport/object.h"
#include "internal/common_internal.h"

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
