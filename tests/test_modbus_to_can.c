#include <stdio.h>
#include <stdint.h>
#include <string.h>

#include "gateway.h"
#include "database.h"
#include "mapping_engine.h"
#include "can_interface.h"
#include "modbus_interface.h"

#define MODBUS_POINT_ID     2001
#define CAN_DESTINATION_ID  0x102

/* CAN transmission handler */
int can_write_handler(const GatewayEvent *event,
                      uint32_t destination_id)
{
    if (event == NULL || event->datatype != TYPE_UINT16)
        return -1;

    CanFrame frame = {0};

    frame.id = destination_id;
    frame.dlc = 2;
    frame.is_extended = 0;

    frame.data[0] = event->value.u16 & 0xFF;
    frame.data[1] = event->value.u16 >> 8;

    printf("\n[CAN TRANSMIT HANDLER]\n");
    printf("CAN ID: 0x%X\n", frame.id);
    printf("Value: %u\n", event->value.u16);

    if (can_transmit(&frame) != 0)
    {
        printf("CAN transmission failed!\n");
        return -1;
    }

    printf("CAN transmission successful!\n");
    return 0;
}

int main(void)
{
    uint16_t modbus_value = 0;
    PointValue gateway_value = {0};

    /* Initialize gateway */
    if (gateway_init() != 0)
        return 1;

    if (mapping_engine_init() != 0)
        return 1;

    /* Register CAN transport */
    mapping_register_transport(
        SOURCE_CAN,
        can_write_handler
    );

    /* Map Modbus point to CAN */
    mapping_add(
        MODBUS_POINT_ID,
        SOURCE_CAN,
        CAN_DESTINATION_ID
    );

    /* Register gateway data point */
    DataPoint point = {0};

    point.point_id = MODBUS_POINT_ID;
    point.datatype = TYPE_UINT16;
    point.quality = QUALITY_GOOD;
    point.source = SOURCE_MODBUS;

    if (register_data_point(&point) != 0)
        return 1;

    /* Initialize CAN */
    if (can_init("vcan0") != 0)
        return 1;

    /* Initialize Modbus master */
    if (modbus_master_init("/tmp/ttyV0", 9600, 1) != 0)
    {
        can_close();
        return 1;
    }

    /* Read holding register 40001 (address 0) */
    printf("\nReading Modbus holding register 40001...\n");

    if (modbus_master_read_register(0, &modbus_value) != 0)
    {
        modbus_master_close();
        can_close();
        return 1;
    }

    printf("Modbus value received: %u\n", modbus_value);

    /* Send the received value into the gateway */
    gateway_value.u16 = modbus_value;

    printf("\nUpdating gateway data point...\n");

    if (gateway_update_point(
            MODBUS_POINT_ID,
            &gateway_value,
            SOURCE_MODBUS) != 0)
    {
        printf("Gateway update failed!\n");
        modbus_master_close();
        can_close();
        return 1;
    }

    printf("\nModbus to CAN test completed.\n");

    modbus_master_close();
    can_close();

    return 0;
}