#ifndef MODBUS_INTERFACE_H
#define MODBUS_INTERFACE_H

#include <stdint.h>

int modbus_master_init(const char *device,
                       int baud_rate,
                       int slave_id);

int modbus_master_write_register(uint32_t register_address,
                                 uint16_t value);
int modbus_master_read_register(uint32_t register_address,
                                uint16_t *value);                                

void modbus_master_close(void);

#endif
