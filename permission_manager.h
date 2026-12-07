#ifndef PERMISSION_MANAGER_H
#define PERMISSION_MANAGER_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#define PERMISSION_MAX_RULES 64
#define PERMISSION_TEXT 96
typedef enum { PERMISSION_READ=1, PERMISSION_WRITE, PERMISSION_NETWORK, PERMISSION_EXECUTE, PERMISSION_SELF_MODIFY } PermissionAction;
typedef struct { PermissionAction action; char resource[PERMISSION_TEXT]; bool allowed; } PermissionRule;
typedef struct { PermissionRule rules[PERMISSION_MAX_RULES]; size_t count; uint64_t denied; } PermissionManager;
void permission_manager_init(PermissionManager *manager);
int permission_manager_set(PermissionManager *manager,PermissionAction action,const char *resource,bool allowed);
bool permission_manager_check(PermissionManager *manager,PermissionAction action,const char *resource);
#endif
