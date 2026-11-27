#ifndef GITPORT_INTERNAL_REPO_H
#define GITPORT_INTERNAL_REPO_H

#include "gitport/repo.h"
#include "internal/common_internal.h"

struct gp_repo {
    char *git_dir;
    char *workdir;     /* NULL for bare repos */
    char *objects_dir;
    bool  is_bare;
};

#endif /* GITPORT_INTERNAL_REPO_H */
