#include <stdio.h>
#include <signal.h>

#include "gateway.h"
#include "database.h"
#include "event_dispatcher.h"
#include "modbus_slave_interface.h"
#include "mapping_engine.h"
#include "can_interface.h"

#define MODBUS_POINT_ID 3001

static volatile sig_atomic_t running = 1;

static void stop_test(int signal_number)
{
    (void)signal_number;
    running = 0;
}

void gateway_event_handler(const GatewayEvent *event)
{
    if (event == NULL)
        return;

    printf("\n[GATEWAY EVENT]\n");
    printf("Point ID: %u\n", event->point_id);
    printf("Value: %u\n", event->value.u16);
    printf("Source Protocol: %d\n", event->source);
    printf("Sequence: %u\n", event->sequence_number);
}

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

    return can_transmit(&frame);
}

int main(void)
{
    signal(SIGINT, stop_test);
    signal(SIGTERM, stop_test);

    if (gateway_init() != 0)
        return 1;

    if (event_subscribe(gateway_event_handler) != 0)
        return 1;
    if (mapping_engine_init() != 0)
    return 1;

    if (mapping_register_transport(SOURCE_CAN,
                               can_write_handler) != 0)
    return 1;

    if (mapping_add(MODBUS_POINT_ID,
                SOURCE_CAN,
                0x103) != 0)
    return 1;
    DataPoint point = {0};
    if (can_init("vcan0") != 0)
    return 1;

    point.point_id = MODBUS_POINT_ID;
    point.datatype = TYPE_UINT16;
    point.quality = QUALITY_GOOD;
    point.source = SOURCE_MODBUS;

    if (register_data_point(&point) != 0)
        return 1;

    if (modbus_slave_init("/tmp/ttyV1", 9600, 1) != 0)
        return 1;

    printf("\nGateway Modbus slave started.\n");
    printf("Waiting for external Modbus master requests...\n");

    while (running)
    {
        uint16_t changed_address = 0;
        uint16_t new_value = 0;

        int result = modbus_slave_process_once(
            &changed_address,
            &new_value
        );

        if (result == 1)
        {
            printf("[GATEWAY] Modbus register changed\n");
            printf("Register address: %u\n", changed_address);
            printf("New value: %u\n", new_value);

            PointValue value = {0};
            value.u16 = new_value;

            if (gateway_update_point(
                    MODBUS_POINT_ID,
                    &value,
                    SOURCE_MODBUS) != 0)
            {
                printf("Gateway update failed!\n");
            }
        }
    }

    printf("\nStopping gateway Modbus slave...\n");
    modbus_slave_close();
    can_close();
    return 0;
}