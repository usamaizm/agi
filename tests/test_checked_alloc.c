#include "checked_alloc.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

/* checked_alloc: success paths behave like the stdlib; failure
 * paths report AGI_ERR_NOMEM and return NULL (not forced here —
 * a portable OOM cannot be triggered on demand). */

int main(void) {
    char* p = xmalloc(64);
    assert(p != NULL);
    memset(p, 'a', 64);
    assert(p[0] == 'a' && p[63] == 'a');

    int* z = xcalloc(16, sizeof(int));
    assert(z != NULL);
    for (int i = 0; i < 16; i++) assert(z[i] == 0);

    p = xrealloc(p, 256);
    assert(p != NULL);
    assert(p[0] == 'a' && p[63] == 'a');   /* contents preserved */

    void* q = xrealloc(NULL, 32);          /* realloc(NULL) == malloc */
    assert(q != NULL);

    free(p);
    free(z);
    free(q);
    printf("test_checked_alloc: OK\n");
    return 0;
}
