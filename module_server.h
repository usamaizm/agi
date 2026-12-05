#ifndef MODULE_SERVER_H
#define MODULE_SERVER_H

#include "port.h"
#include "module_registry.h"


#define MSEND(to_module, data, size) microkernel_send(0, to_module, data, size, MSG_REQUEST)
#define MBROADCAST(data, size) microkernel_broadcast(0, data, size)


void register_all_modules(void);

#endif