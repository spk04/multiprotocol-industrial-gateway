#ifndef MODBUS_SLAVE_INTERFACE_H
#define MODBUS_SLAVE_INTERFACE_H

#include <stdint.h>

int modbus_slave_init(const char *device,
                      int baud_rate,
                      int slave_id);

int modbus_slave_process_once(uint16_t *changed_address,
                              uint16_t *new_value);

void modbus_slave_close(void);

#endif