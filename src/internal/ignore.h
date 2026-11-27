#ifndef GITPORT_INTERNAL_IGNORE_H
#define GITPORT_INTERNAL_IGNORE_H

#include "gitport/repo.h"
#include "internal/common_internal.h"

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
