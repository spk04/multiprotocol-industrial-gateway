#include <stdio.h>
#include <errno.h>

#include <modbus.h>

#include "modbus_slave_interface.h"

#define SLAVE_REGISTER_COUNT 10

static modbus_t *slave_context = NULL;
static modbus_mapping_t *slave_mapping = NULL;

static uint16_t previous_values[SLAVE_REGISTER_COUNT];

int modbus_slave_init(const char *device,
                      int baud_rate,
                      int slave_id)
{
    if (device == NULL || slave_id < 1 || slave_id > 247)
        return -1;

    if (slave_context != NULL)
        return -1;

    slave_context = modbus_new_rtu(
        device,
        baud_rate,
        'N',
        8,
        1
    );

    if (slave_context == NULL)
    {
        fprintf(stderr, "Modbus slave context creation failed\n");
        return -1;
    }

    if (modbus_set_slave(slave_context, slave_id) == -1)
    {
        fprintf(stderr, "Slave ID configuration failed: %s\n",
                modbus_strerror(errno));
        modbus_free(slave_context);
        slave_context = NULL;
        return -1;
    }

    slave_mapping = modbus_mapping_new(
        0, 0,
        SLAVE_REGISTER_COUNT, 0
    );

    if (slave_mapping == NULL)
    {
        fprintf(stderr, "Modbus mapping allocation failed\n");
        modbus_free(slave_context);
        slave_context = NULL;
        return -1;
    }

    for (int i = 0; i < SLAVE_REGISTER_COUNT; i++)
        previous_values[i] = slave_mapping->tab_registers[i];

    if (modbus_connect(slave_context) == -1)
    {
        fprintf(stderr, "Modbus slave connection failed: %s\n",
                modbus_strerror(errno));

        modbus_mapping_free(slave_mapping);
        modbus_free(slave_context);

        slave_mapping = NULL;
        slave_context = NULL;

        return -1;
    }

    printf("Gateway Modbus slave initialized\n");
    printf("Device: %s\n", device);
    printf("Baud rate: %d\n", baud_rate);
    printf("Slave ID: %d\n", slave_id);
    printf("Holding registers available: %d\n",
           SLAVE_REGISTER_COUNT);

    return 0;
}

int modbus_slave_process_once(uint16_t *changed_address,
                              uint16_t *new_value)
{
    if (slave_context == NULL || slave_mapping == NULL)
        return -1;

    if (changed_address == NULL || new_value == NULL)
        return -1;

    uint8_t query[MODBUS_RTU_MAX_ADU_LENGTH];

    int received = modbus_receive(slave_context, query);

    if (received == -1)
    {
        fprintf(stderr, "Modbus receive failed: %s\n",
                modbus_strerror(errno));
        return -1;
    }

    if (modbus_reply(slave_context,
                     query,
                     received,
                     slave_mapping) == -1)
    {
        fprintf(stderr, "Modbus reply failed: %s\n",
                modbus_strerror(errno));
        return -1;
    }

    for (uint16_t i = 0; i < SLAVE_REGISTER_COUNT; i++)
    {
        uint16_t current_value = slave_mapping->tab_registers[i];

        if (current_value != previous_values[i])
        {
            previous_values[i] = current_value;

            *changed_address = i;
            *new_value = current_value;

            printf("[MODBUS SLAVE] Register address %u updated: %u\n",
                   i, current_value);

            return 1;
        }
    }

    return 0;
}

void modbus_slave_close(void)
{
    if (slave_context != NULL)
    {
        modbus_close(slave_context);
        modbus_free(slave_context);
        slave_context = NULL;
    }

    if (slave_mapping != NULL)
    {
        modbus_mapping_free(slave_mapping);
        slave_mapping = NULL;
    }
}