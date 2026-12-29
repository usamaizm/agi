#include "resource.h"

#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

int main(void) {
    resource* item = resource_alloc(RESOURCE_TYPE_FACT);
    assert(item != NULL);
    assert(item->props != NULL);
    assert(item->links != NULL);

    assert(resource_set_prop(item, "subject", "sky") == 0);
    assert(strcmp(resource_get_prop(item, "subject"), "sky") == 0);
    assert(resource_set_prop(item, "subject", "ocean") == 0);
    assert(strcmp(resource_get_prop(item, "subject"), "ocean") == 0);

    char long_key[65];
    memset(long_key, 'k', sizeof(long_key) - 1);
    long_key[sizeof(long_key) - 1] = '\0';
    int original_prop_count = item->prop_count;
    assert(resource_set_prop(item, long_key, "must reject") == -1);
    assert(resource_set_prop(item, "", "must reject") == -1);
    assert(resource_set_prop(item, "subject", NULL) == -1);
    assert(item->prop_count == original_prop_count);
    assert(resource_get_prop(item, long_key) == NULL);

    assert(resource_add_link(item, 0, LINK_RELATED, 0.5f) == -1);
    assert(resource_add_link(item, 7, 0, 0.5f) == -1);
    assert(resource_add_link(item, 7, LINK_REFERS_TO + 1, 0.5f) == -1);

    const float invalid_strengths[] = {
        -0.01f, 1.01f, NAN, INFINITY, -INFINITY
    };
    for (size_t i = 0;
         i < sizeof(invalid_strengths) / sizeof(invalid_strengths[0]); i++) {
        assert(resource_add_link(item, 7, LINK_CAUSES,
                                 invalid_strengths[i]) == -1);
    }
    assert(item->link_count == 0);

    assert(resource_add_link(item, 7, LINK_CAUSES, 0.5f) == 0);
    assert(item->link_count == 1);
    assert(resource_add_link(item, 7, LINK_CAUSES, 0.75f) == 0);
    assert(item->link_count == 1);
    assert(item->links[0].strength == 0.75f);
    assert(resource_del_link(item, 8, LINK_CAUSES) == 0);
    assert(resource_del_link(item, 7, LINK_CAUSES) == 1);
    assert(item->link_count == 0);

    /* Public structs can be corrupted by callers or bad persistence.
       APIs must reject impossible counts before indexing their arrays. */
    item->prop_count = item->prop_cap + 1;
    assert(resource_set_prop(item, "unsafe", "value") == -1);
    assert(resource_get_prop(item, "subject") == NULL);
    item->prop_count = original_prop_count;

    item->link_count = item->link_cap + 1;
    assert(resource_add_link(item, 9, LINK_RELATED, 0.5f) == -1);
    assert(resource_del_link(item, 9, LINK_RELATED) == -1);
    item->link_count = 0;

    resource_free(item);
    puts("test_resource: OK");
    return 0;
}
