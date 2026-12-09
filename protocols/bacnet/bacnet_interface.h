
#ifndef BACNET_INTERFACE_H
#define BACNET_INTERFACE_H

#include <stdint.h>

int bacnet_server_init(void);

void bacnet_server_task(void);

int bacnet_server_set_value(uint32_t object_instance,
                            float value);

void bacnet_server_close(void);

#endif
