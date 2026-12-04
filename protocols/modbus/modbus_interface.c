#include <stdio.h>
#include <errno.h>

#include <modbus.h>

#include "modbus_interface.h"

static modbus_t *modbus_context = NULL;

int modbus_master_init(const char *device,
                       int baud_rate,
                       int slave_id)
{
    if (device == NULL || slave_id < 1 || slave_id > 247)
        return -1;

    if (modbus_context != NULL)
        return -1;

    modbus_context = modbus_new_rtu(
        device,
        baud_rate,
        'N',
        8,
        1
    );

    if (modbus_context == NULL)
    {
        fprintf(stderr, "Modbus context creation failed\n");
        return -1;
    }

    if (modbus_set_slave(modbus_context, slave_id) == -1)
    {
        fprintf(stderr, "Slave configuration failed: %s\n",
                modbus_strerror(errno));

        modbus_free(modbus_context);
        modbus_context = NULL;
        return -1;
    }

    if (modbus_connect(modbus_context) == -1)
    {
        fprintf(stderr, "Modbus connection failed: %s\n",
                modbus_strerror(errno));

        modbus_free(modbus_context);
        modbus_context = NULL;
        return -1;
    }

    printf("Modbus RTU master initialized\n");
    printf("Device: %s\n", device);
    printf("Baud rate: %d\n", baud_rate);
    printf("Slave ID: %d\n", slave_id);

    return 0;
}

int modbus_master_write_register(uint32_t register_address,
                                 uint16_t value)
{
    if (modbus_context == NULL)
        return -1;

    if (register_address > 65535)
        return -1;

    int result = modbus_write_register(
        modbus_context,
        (int)register_address,
        value
    );

    if (result == -1)
    {
        fprintf(stderr, "Modbus write failed: %s\n",
                modbus_strerror(errno));
        return -1;
    }

    printf("[MODBUS] Register address %u written with value %u\n",
           register_address, value);

    return 0;
}

int modbus_master_read_register(uint32_t register_address,
                                uint16_t *value)
{
    if (modbus_context == NULL || value == NULL)
        return -1;

    if (register_address > 65535)
        return -1;

    uint16_t register_value;

    int result = modbus_read_registers(
        modbus_context,
        (int)register_address,
        1,
        &register_value
    );

    if (result == -1)
    {
        fprintf(stderr, "Modbus read failed: %s\n",
                modbus_strerror(errno));
        return -1;
    }

    *value = register_value;

    printf("[MODBUS] Register address %u read, value: %u\n",
           register_address, *value);

    return 0;
}

void modbus_master_close(void)
{
    if (modbus_context != NULL)
    {
        modbus_close(modbus_context);
        modbus_free(modbus_context);
        modbus_context = NULL;
    }
}