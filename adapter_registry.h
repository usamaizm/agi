#ifndef ADAPTER_REGISTRY_H
#define ADAPTER_REGISTRY_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#define ADAPTER_REGISTRY_CAPACITY 32
#define ADAPTER_NAME 64
typedef int (*AdapterInvokeFn)(void *context,const void *input,size_t input_size,void *output,size_t output_size);
typedef struct { char name[ADAPTER_NAME]; uint64_t capabilities; AdapterInvokeFn invoke; void *context; bool enabled; } AdapterEntry;
typedef struct { AdapterEntry entries[ADAPTER_REGISTRY_CAPACITY]; size_t count; uint64_t rejected,invocations; } AdapterRegistry;
void adapter_registry_init(AdapterRegistry *registry);
bool adapter_registry_register(AdapterRegistry *registry,const char *name,uint64_t capabilities,AdapterInvokeFn invoke,void *context);
bool adapter_registry_enable(AdapterRegistry *registry,const char *name,bool enabled);
bool adapter_registry_invoke(AdapterRegistry *registry,const char *name,uint64_t allowed_capabilities,const void *input,size_t input_size,void *output,size_t output_size);
#endif
