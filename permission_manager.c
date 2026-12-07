#include "permission_manager.h"
#include <string.h>
void permission_manager_init(PermissionManager*m){if(m)memset(m,0,sizeof(*m));}
int permission_manager_set(PermissionManager*m,PermissionAction a,const char*r,bool allow){if(!m||a<PERMISSION_READ||a>PERMISSION_SELF_MODIFY||!r||!r[0]||strlen(r)>=PERMISSION_TEXT)return -1;for(size_t i=0;i<m->count;i++)if(m->rules[i].action==a&&!strcmp(m->rules[i].resource,r)){m->rules[i].allowed=allow;return (int)i;}if(m->count==PERMISSION_MAX_RULES)return -1;PermissionRule*x=&m->rules[m->count];x->action=a;memcpy(x->resource,r,strlen(r)+1);x->allowed=allow;return (int)m->count++;}
bool permission_manager_check(PermissionManager*m,PermissionAction a,const char*r){if(!m||a<PERMISSION_READ||a>PERMISSION_SELF_MODIFY||!r||!r[0])return false;for(size_t i=0;i<m->count;i++)if(m->rules[i].action==a&&!strcmp(m->rules[i].resource,r))return m->rules[i].allowed;m->denied++;return false;}
