
#define _POSIX_C_SOURCE 200809L

#include <stdio.h>
#include <stdint.h>
#include <signal.h>
#include <time.h>
#include <string.h>

#include "gateway.h"
#include "database.h"
#include "event_dispatcher.h"
#include "mapping_engine.h"
#include "data_types.h"

#include "modbus_interface.h"
#include "can_interface.h"
#include "bacnet_interface.h"

#define GATEWAY_POINT_ID       3001
#define MODBUS_REGISTER_ADDR  0
#define CAN_DESTINATION_ID    0x102
#define BACNET_AV_INSTANCE    1

#define MODBUS_POLL_INTERVAL_MS 500
#define CAN_MOTOR_SOURCE_ID 0x101

static volatile sig_atomic_t running = 1;

static int modbus_initialized = 0;
static int can_initialized = 0;
static int bacnet_initialized = 0;

/* Stop gateway when Ctrl+C is pressed */
static void signal_handler(int signal_number)
{
    (void)signal_number;
    running = 0;
}

/* Get monotonic time in milliseconds */
static uint64_t get_time_ms(void)
{
    struct timespec ts;

    clock_gettime(CLOCK_MONOTONIC, &ts);

    return ((uint64_t)ts.tv_sec * 1000U) +
           ((uint64_t)ts.tv_nsec / 1000000U);
}

/* Gateway event logger */
static void gateway_event_logger(const GatewayEvent *event)
{
    if (event == NULL)
        return;

    printf("\n[GATEWAY EVENT]\n");
    printf("Point ID: %u\n", event->point_id);
    printf("Source Protocol: %d\n", event->source);

    if (event->datatype == TYPE_FLOAT)
        printf("Value: %.2f\n", event->value.f32);

    printf("Sequence Number: %u\n", event->sequence_number);
}

/* Modbus transport handler */
static int modbus_write_handler(
    const GatewayEvent *event,
    uint32_t destination_id)
{
    if (event == NULL || event->datatype != TYPE_FLOAT)
        return -1;

    float value = event->value.f32;

    if (value < 0.0f || value > 65535.0f)
    {
        printf("[MODBUS] Value out of range!\n");
        return -1;
    }

    uint16_t register_value = (uint16_t)value;

    printf("\n[MODBUS TRANSPORT HANDLER]\n");
    printf("Destination register: %u\n", destination_id);
    printf("Value: %u\n", register_value);

    return modbus_master_write_register(
        destination_id,
        register_value
    );
}

/* CAN transport handler */
static int can_write_handler(
    const GatewayEvent *event,
    uint32_t destination_id)
{
    if (event == NULL || event->datatype != TYPE_FLOAT)
        return -1;

    float value = event->value.f32;

    if (value < 0.0f || value > 65535.0f)
    {
        printf("[CAN] Value out of range!\n");
        return -1;
    }

    uint16_t can_value = (uint16_t)value;

    CanFrame frame;
    memset(&frame, 0, sizeof(frame));

    frame.id = destination_id;
    frame.dlc = 2;
    frame.is_extended = 0;

    frame.data[0] = (uint8_t)(can_value & 0xFF);
    frame.data[1] = (uint8_t)(can_value >> 8);

    printf("\n[CAN TRANSPORT HANDLER]\n");
    printf("CAN ID: 0x%X\n", destination_id);
    printf("Value: %u\n", can_value);

    return can_transmit(&frame);
}

/* BACnet transport handler */
static int bacnet_write_handler(
    const GatewayEvent *event,
    uint32_t destination_id)
{
    if (event == NULL || event->datatype != TYPE_FLOAT)
        return -1;

    printf("\n[BACNET TRANSPORT HANDLER]\n");
    printf("Analog Value Instance: %u\n", destination_id);
    printf("Value: %.2f\n", event->value.f32);

    int result = bacnet_server_set_value(
    destination_id,
    event->value.f32
);

if (result == 0)
    printf("[BACNET] Present_Value update SUCCESS\n");
else
    printf("[BACNET] Present_Value update FAILED\n");

return result;
}

/* Register common gateway point */
static int register_gateway_point(void)
{
    DataPoint point;
    memset(&point, 0, sizeof(point));

    point.point_id = GATEWAY_POINT_ID;
    point.datatype = TYPE_FLOAT;
    point.value.f32 = 0.0f;
    point.value_length = sizeof(float);
    point.quality = QUALITY_GOOD;
    point.source = SOURCE_BACNET;

    if (register_data_point(&point) != 0)
    {
        printf("Gateway point registration failed!\n");
        return -1;
    }

    printf("Gateway Point %u registered\n", GATEWAY_POINT_ID);

    return 0;
}

int main(void)
{
    signal(SIGINT, signal_handler);
    signal(SIGTERM, signal_handler);

    printf("Starting Industrial Gateway\n");

    /* Initialize gateway core */
    if (gateway_init() != 0)
        goto cleanup;

    /* Initialize mapping engine */
    if (mapping_engine_init() != 0)
        goto cleanup;

    /* Register common data point */
    if (register_gateway_point() != 0)
        goto cleanup;

    /* Subscribe event logger */
    if (event_subscribe(gateway_event_logger) != 0)
        goto cleanup;

    /* Initialize Modbus master */
    if (modbus_master_init("/tmp/ttyV0", 9600, 1) != 0)
    {
        printf("Modbus master initialization failed!\n");
        goto cleanup;
    }

    modbus_initialized = 1;

    /* Initialize CAN */
    if (can_init("vcan0") != 0)
    {
        printf("CAN initialization failed!\n");
        goto cleanup;
    }

    can_initialized = 1;

    /* Register protocol transport handlers */
    if (mapping_register_transport(
            SOURCE_MODBUS, modbus_write_handler) != 0)
        goto cleanup;

    if (mapping_register_transport(
            SOURCE_CAN, can_write_handler) != 0)
        goto cleanup;

    if (mapping_register_transport(
            SOURCE_BACNET, bacnet_write_handler) != 0)
        goto cleanup;

    /* Configure gateway mappings */
    if (mapping_add(
            GATEWAY_POINT_ID,
            SOURCE_MODBUS,
            MODBUS_REGISTER_ADDR) != 0)
        goto cleanup;

    if (mapping_add(
            GATEWAY_POINT_ID,
            SOURCE_CAN,
            CAN_DESTINATION_ID) != 0)
        goto cleanup;

    if (mapping_add(
            GATEWAY_POINT_ID,
            SOURCE_BACNET,
            BACNET_AV_INSTANCE) != 0)
        goto cleanup;

    /* Initialize BACnet server */
    if (bacnet_server_init() != 0)
    {
        printf("BACnet server initialization failed!\n");
        goto cleanup;
    }

    bacnet_initialized = 1;

    printf("\n====================================\n");
    printf("Industrial Gateway Running\n");
    printf("Modbus <-> CAN <-> BACnet\n");
    printf("Gateway Point: %u\n", GATEWAY_POINT_ID);
    printf("====================================\n");

    /*
     * Poll Modbus holding register 40001.
     * Publish an event whenever its value changes.
     */
    uint64_t last_poll_time = 0;
    uint16_t last_modbus_value = 0;
    int first_read = 1;

    while (running)
    {
        /* Process BACnet requests */
        bacnet_server_task();
        /* Check for incoming CAN frames without blocking */
CanFrame can_frame;

int can_result = can_receive_timeout(&can_frame, 10);

if (can_result == 0)
{
    printf("\n[CAN INPUT]\n");
    printf("CAN ID: 0x%X\n", can_frame.id);
    printf("DLC: %u\n", can_frame.dlc);

    if (can_frame.id == CAN_MOTOR_SOURCE_ID &&
        can_frame.dlc >= 2)
    {
        uint16_t received_value =
            (uint16_t)can_frame.data[0] |
            ((uint16_t)can_frame.data[1] << 8);

        PointValue new_value;
        memset(&new_value, 0, sizeof(new_value));

        new_value.f32 = (float)received_value;

        printf("[CAN INPUT] Received value: %u\n",
               received_value);

        if (gateway_update_point(
                GATEWAY_POINT_ID,
                &new_value,
                SOURCE_CAN) != 0)
        {
            printf("[CAN INPUT] Gateway update failed!\n");
        }
    }
}
else if (can_result < 0)
{
    printf("[CAN INPUT] Reception error!\n");
}

        uint64_t current_time = get_time_ms();

        if (current_time - last_poll_time >=
            MODBUS_POLL_INTERVAL_MS)
        {
            last_poll_time = current_time;

            uint16_t current_value = 0;

            if (modbus_master_read_register(
                    MODBUS_REGISTER_ADDR,
                    &current_value) == 0)
            {
                if (first_read ||
                    current_value != last_modbus_value)
                {
                    printf("[DEBUG] Current=%u, Last=%u, First=%d\n",
       current_value, last_modbus_value, first_read);
                    PointValue new_value;
                    memset(&new_value, 0, sizeof(new_value));

                    new_value.f32 = (float)current_value;

                    printf("\n[MODBUS INPUT]\n");
                    printf("Register 40001: %u\n",
                           current_value);

                    if (gateway_update_point(
                            GATEWAY_POINT_ID,
                            &new_value,
                            SOURCE_MODBUS) == 0)
                    {
                        last_modbus_value = current_value;
                        first_read = 0;
                    }
                }
            }
        }

        struct timespec delay = {
            .tv_sec = 0,
            .tv_nsec = 10000000L
        };

        nanosleep(&delay, NULL);
    }

cleanup:

    printf("\nStopping Industrial Gateway...\n");

    if (bacnet_initialized)
        bacnet_server_close();

    if (can_initialized)
        can_close();

    if (modbus_initialized)
        modbus_master_close();

    printf("Gateway stopped.\n");

    return 0;
}
