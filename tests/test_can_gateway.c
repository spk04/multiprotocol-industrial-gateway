#include <stdio.h>
#include <string.h>
#include "modbus_interface.h"
#include "can_interface.h"
#include "database.h"
#include "event_dispatcher.h"
#include "gateway.h"
#include "mapping_engine.h"

#define MOTOR_CAN_ID       0x101
#define MOTOR_POINT_ID     1001

#define TEST_POINT_ID      2001
#define CAN_DESTINATION_ID 0x102

/* Simulated Modbus handler */
int modbus_write_handler(const GatewayEvent *event,
                         uint32_t destination_id)
{
    if (event == NULL || event->datatype != TYPE_UINT16)
        return -1;

    /*
     * Convert human-readable holding register reference
     * 40001 to zero-based libmodbus address 0.
     */
    if (destination_id < 40001 || destination_id > 49999)
        return -1;

    uint32_t register_address = destination_id - 40001;

    printf("\n[MODBUS TRANSMIT HANDLER]\n");
    printf("Destination Register: %u\n", destination_id);
    printf("Value: %u RPM\n", event->value.u16);

    if (modbus_master_write_register(register_address,
                                     event->value.u16) != 0)
    {
        printf("Modbus transmission failed!\n");
        return -1;
    }

    printf("Modbus transmission successful!\n");

    return 0;
}

/* Simulated BACnet handler */
int bacnet_write_handler(const GatewayEvent *event,
                         uint32_t destination_id)
{
    if (event == NULL || event->datatype != TYPE_UINT16)
        return -1;

    printf("\n[BACNET TEST HANDLER]\n");
    printf("Destination Object: %u\n", destination_id);
    printf("Motor Speed: %u RPM\n", event->value.u16);

    return 0;
}

/* Actual CAN transmission handler */
int can_write_handler(const GatewayEvent *event,
                      uint32_t destination_id)
{
    if (event == NULL || event->datatype != TYPE_UINT16)
        return -1;

    CanFrame frame = {0};

    frame.id = destination_id;
    frame.dlc = 2;
    frame.is_extended = 0;

    frame.data[0] = (uint8_t)(event->value.u16 & 0xFF);
    frame.data[1] = (uint8_t)(event->value.u16 >> 8);

    printf("\n[CAN TRANSMIT HANDLER]\n");
    printf("Destination CAN ID: 0x%X\n", frame.id);
    printf("Value: %u RPM\n", event->value.u16);

    if (can_transmit(&frame) != 0)
    {
        printf("CAN transmission failed!\n");
        return -1;
    }

    printf("CAN frame transmitted successfully!\n");

    return 0;
}

/* General event notification */
void gateway_event_handler(const GatewayEvent *event)
{
    printf("\n[EVENT DISPATCHER]\n");
    printf("Point ID: %u\n", event->point_id);
    printf("Value: %u RPM\n", event->value.u16);
    printf("Source Protocol: %d\n", event->source);
    printf("Sequence Number: %u\n", event->sequence_number);
}

int main(void)
{
    CanFrame frame;
    DataPoint motor;
    DataPoint test_point;

    if (gateway_init() != 0)
        return 1;

    if (event_subscribe(gateway_event_handler) != 0)
        return 1;

    if (mapping_engine_init() != 0)
        return 1;

    /* Register protocol handlers */
    mapping_register_transport(SOURCE_MODBUS, modbus_write_handler);
    mapping_register_transport(SOURCE_BACNET, bacnet_write_handler);
    mapping_register_transport(SOURCE_CAN, can_write_handler);

    /* Configure mappings */
    mapping_add(MOTOR_POINT_ID, SOURCE_MODBUS, 40001);
    mapping_add(MOTOR_POINT_ID, SOURCE_BACNET, 1);
    mapping_add(TEST_POINT_ID, SOURCE_CAN, CAN_DESTINATION_ID);

    /* Register CAN motor-speed point */
    memset(&motor, 0, sizeof(motor));

    motor.point_id = MOTOR_POINT_ID;
    motor.datatype = TYPE_UINT16;
    motor.quality = QUALITY_GOOD;
    motor.source = SOURCE_CAN;

    if (register_data_point(&motor) != 0)
        return 1;

    /* Register a point for the CAN transmission test */
    memset(&test_point, 0, sizeof(test_point));

    test_point.point_id = TEST_POINT_ID;
    test_point.datatype = TYPE_UINT16;
    test_point.quality = QUALITY_GOOD;
    test_point.source = SOURCE_MODBUS;

    if (register_data_point(&test_point) != 0)
        return 1;

    /* Initialize CAN interface */
    if (can_init("vcan0") != 0)
        return 1;

    if (modbus_master_init("/tmp/ttyV0", 9600, 1) != 0)
    {
        printf("Modbus master initialization failed!\n");
        can_close();
        return 1;
    }

    printf("\nGateway Started\n");

    /*
     * Test a Modbus-originated update.
     * It should be mapped and transmitted over CAN.
     */
    printf("\n--- Testing Modbus to CAN ---\n");

    PointValue test_value = {0};
    test_value.u16 = 1500;

    if (gateway_update_point(TEST_POINT_ID,
                             &test_value,
                             SOURCE_MODBUS) != 0)
    {
        printf("Test update failed!\n");
        can_close();
        modbus_master_close();
        return 1;
    }

    printf("\n--- CAN Reception Started ---\n");

    while (1)
    {
        if (can_receive(&frame) != 0)
        {
            printf("CAN reception failed!\n");
            break;
        }

        printf("\n[CAN RECEIVER]\n");
        printf("CAN ID: 0x%X\n", frame.id);
        printf("DLC: %u\n", frame.dlc);

        if (frame.id == MOTOR_CAN_ID && frame.dlc >= 2)
        {
            PointValue new_value = {0};

            new_value.u16 =
                (uint16_t)frame.data[0] |
                ((uint16_t)frame.data[1] << 8);

            if (gateway_update_point(MOTOR_POINT_ID,
                                     &new_value,
                                     SOURCE_CAN) != 0)
            {
                printf("Gateway update failed!\n");
                break;
            }

            printf("[GATEWAY] Motor Speed: %u RPM\n",
                   new_value.u16);
        }
        else
        {
            printf("Unknown CAN ID or insufficient data!\n");
        }
    }

    can_close();

    return 0;
}   