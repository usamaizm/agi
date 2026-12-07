#include "artifact_integrity.h"
#include <string.h>
static int valid(const char*s){return s&&s[0]&&strlen(s)<INTEGRITY_TEXT;}
void artifact_integrity_init(ArtifactIntegrity*s){if(s)memset(s,0,sizeof(*s));}
const IntegrityArtifact*artifact_integrity_get(const ArtifactIntegrity*s,uint32_t id){if(!s||!id)return NULL;for(size_t i=0;i<s->count;i++)if(s->artifacts[i].id==id)return &s->artifacts[i];return NULL;}
uint32_t artifact_integrity_register(ArtifactIntegrity*s,const char*n,const char*d){if(!s||!valid(n)||!valid(d)||s->count==INTEGRITY_MAX_ARTIFACTS){if(s)s->rejected++;return 0;}for(size_t i=0;i<s->count;i++)if(!strcmp(s->artifacts[i].name,n)){s->rejected++;return 0;}IntegrityArtifact*x=&s->artifacts[s->count];memset(x,0,sizeof(*x));x->id=(uint32_t)s->count+1;memcpy(x->name,n,strlen(n)+1);memcpy(x->digest,d,strlen(d)+1);x->version=1;s->count++;return x->id;}
bool artifact_integrity_update(ArtifactIntegrity*s,uint32_t id,const char*d){if(!s||!valid(d))return false;for(size_t i=0;i<s->count;i++)if(s->artifacts[i].id==id){memcpy(s->artifacts[i].digest,d,strlen(d)+1);s->artifacts[i].version++;return true;}return false;}
bool artifact_integrity_verify(ArtifactIntegrity*s,uint32_t id,const char*d){if(!s||!valid(d))return false;for(size_t i=0;i<s->count;i++)if(s->artifacts[i].id==id){bool ok=!strcmp(s->artifacts[i].digest,d);if(!ok)s->mismatches++;return ok;}return false;}
