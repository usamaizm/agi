#ifndef SANDBOX_H
#define SANDBOX_H
#include "permission_manager.h"
/* Policy gate only: this is NOT an OS process, filesystem, or network sandbox. */
typedef struct { PermissionManager *permissions; bool enabled; uint64_t denied; } SandboxPolicy;
void sandbox_policy_init(SandboxPolicy *sandbox,PermissionManager *permissions);
bool sandbox_policy_authorize(SandboxPolicy *sandbox,PermissionAction action,const char *resource);
#endif
