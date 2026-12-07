#include "sandbox.h"
void sandbox_policy_init(SandboxPolicy*s,PermissionManager*p){if(s){s->permissions=p;s->enabled=true;s->denied=0;}}
bool sandbox_policy_authorize(SandboxPolicy*s,PermissionAction a,const char*r){if(!s||!s->enabled||!s->permissions){if(s)s->denied++;return false;}if(!permission_manager_check(s->permissions,a,r)){s->denied++;return false;}return true;}
