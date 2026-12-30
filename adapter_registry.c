#include "adapter_registry.h"
#include <string.h>
void adapter_registry_init(AdapterRegistry*r){if(r)memset(r,0,sizeof(*r));}
static AdapterEntry*find(AdapterRegistry*r,const char*n){if(!r||!n)return NULL;for(size_t i=0;i<r->count;i++)if(!strcmp(r->entries[i].name,n))return &r->entries[i];return NULL;}
bool adapter_registry_register(AdapterRegistry*r,const char*n,uint64_t caps,AdapterInvokeFn fn,void*ctx){if(!r||!n||!n[0]||strlen(n)>=ADAPTER_NAME||!fn||find(r,n)||r->count==ADAPTER_REGISTRY_CAPACITY){if(r)r->rejected++;return false;}AdapterEntry*e=&r->entries[r->count++];memset(e,0,sizeof(*e));memcpy(e->name,n,strlen(n)+1);e->capabilities=caps;e->invoke=fn;e->context=ctx;e->enabled=true;return true;}
bool adapter_registry_enable(AdapterRegistry*r,const char*n,bool enabled){AdapterEntry*e=find(r,n);if(!e)return false;e->enabled=enabled;return true;}
bool adapter_registry_invoke(AdapterRegistry*r,const char*n,uint64_t allowed,const void*in,size_t ni,void*out,size_t no){AdapterEntry*e=find(r,n);if(!e||!e->enabled||!e->invoke||(e->capabilities&~allowed)!=0||(!in&&ni)||(!out&&no)){if(r)r->rejected++;return false;}int rc=e->invoke(e->context,in,ni,out,no);if(rc!=0){r->rejected++;return false;}r->invocations++;return true;}
