#ifndef RESOURCE_H
#define RESOURCE_H

#include <stdint.h>
#include <stddef.h>

#define RESOURCE_TYPE_WORD       1
#define RESOURCE_TYPE_FUNCTION   2
#define RESOURCE_TYPE_PLAN       3
#define RESOURCE_TYPE_CONCEPT    4
#define RESOURCE_TYPE_FACT       5
#define RESOURCE_TYPE_MODULE     6
#define RESOURCE_TYPE_GOAL       7
#define RESOURCE_TYPE_REFLEX     8

#define LINK_SYNONYM     1
#define LINK_ANTONYM     2
#define LINK_IS_A        3
#define LINK_RELATED     4
#define LINK_CAUSES      5
#define LINK_PART_OF     6
#define LINK_PROPERTY    7
#define LINK_USAGE       8
#define LINK_OPPOSITE    9
#define LINK_DERIVED    10
#define LINK_REFERS_TO  11

typedef struct {
    uint32_t target_id;
    uint32_t link_type;
    float    strength;
} resource_link;

typedef struct {
    char key[64];
    char* value;
} resource_prop;

typedef struct {
    uint32_t  id;
    uint32_t  type;
    float     score;
    uint64_t  created;
    uint64_t  modified;
    int       ref_count;
    int       prop_count;
    int       prop_cap;
    resource_prop* props;
    int       link_count;
    int       link_cap;
    resource_link* links;
} resource;

resource* resource_alloc(uint32_t type);
void      resource_free(resource* r);
/* Property keys must be non-empty and shorter than the fixed key field.
 * On failure, an existing property remains unchanged. */
int       resource_set_prop(resource* r, const char* key, const char* value);
const char* resource_get_prop(const resource* r, const char* key);
/* Links require a nonzero target, a LINK_* type, and finite strength [0,1]. */
int       resource_add_link(resource* r, uint32_t target_id, uint32_t link_type, float strength);
/* Returns 1 when removed, 0 when absent, and -1 for invalid resource state. */
int       resource_del_link(resource* r, uint32_t target_id, uint32_t link_type);

#endif
