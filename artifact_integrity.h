#ifndef ARTIFACT_INTEGRITY_H
#define ARTIFACT_INTEGRITY_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#define INTEGRITY_MAX_ARTIFACTS 64
#define INTEGRITY_TEXT 128
typedef struct { uint32_t id; char name[INTEGRITY_TEXT],digest[INTEGRITY_TEXT]; uint64_t version; } IntegrityArtifact;
typedef struct { IntegrityArtifact artifacts[INTEGRITY_MAX_ARTIFACTS]; size_t count; uint64_t mismatches,rejected; } ArtifactIntegrity;
void artifact_integrity_init(ArtifactIntegrity *store);
uint32_t artifact_integrity_register(ArtifactIntegrity *store,const char *name,const char *digest);
bool artifact_integrity_update(ArtifactIntegrity *store,uint32_t id,const char *digest);
bool artifact_integrity_verify(ArtifactIntegrity *store,uint32_t id,const char *observed_digest);
const IntegrityArtifact *artifact_integrity_get(const ArtifactIntegrity *store,uint32_t id);
#endif
