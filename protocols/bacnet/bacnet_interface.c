
#include <stdio.h>
#include <stdint.h>

#include "bacnet_interface.h"
#include "gateway.h"

/* BACnet Stack headers */
#include "bacnet/bacdef.h"
#include "bacnet/basic/server/bacnet_basic.h"
#include "bacnet/basic/server/bacnet_port.h"
#include "bacnet/basic/object/av.h"
#include "bacnet/basic/object/device.h"
#include "bacnet/datalink/datalink.h"
#include "bacnet/datalink/dlenv.h"

#define GATEWAY_DEVICE_INSTANCE 260001
#define GATEWAY_AV_INSTANCE    1
#define GATEWAY_POINT_ID       3001

static int bacnet_initialized = 0;

/* Handle writes received from BACnet clients */
static void gateway_bacnet_write_callback(
    uint32_t object_instance,
    float old_value,
    float new_value)
{
    (void)old_value;

    if (object_instance != GATEWAY_AV_INSTANCE) {
        return;
    }

    PointValue value = {0};
    value.f32 = new_value;

    printf("\n[BACNET WRITE RECEIVED]\n");
    printf("Object Instance: %u\n",
           (unsigned int)object_instance);
    printf("New Value: %.2f\n", new_value);

    /* Update common gateway database and publish event */
    if (gateway_update_point(
            GATEWAY_POINT_ID,
            &value,
            SOURCE_BACNET) != 0) {

        fprintf(stderr,
                "BACnet: Gateway point update failed\n");
    } else {
        printf("Gateway Point %u updated successfully\n",
               GATEWAY_POINT_ID);
    }
}

/* Create gateway BACnet objects */
static void gateway_bacnet_objects_init(void *context)
{
    (void)context;

    if (Analog_Value_Create(GATEWAY_AV_INSTANCE) ==
        BACNET_MAX_INSTANCE) {

        fprintf(stderr,
                "BACnet: Failed to create Analog Value\n");
        return;
    }

    Analog_Value_Name_Set(
        GATEWAY_AV_INSTANCE,
        "Gateway Point 3001");

    Analog_Value_Present_Value_Set(
        GATEWAY_AV_INSTANCE,
        0.0f,
        BACNET_MAX_PRIORITY);

    /* Register callback for incoming BACnet writes */
    Analog_Value_Write_Present_Value_Callback_Set(
        gateway_bacnet_write_callback);

    printf("BACnet: Analog Value 1 created\n");
}

/* Initialize BACnet server */
int bacnet_server_init(void)
{
    if (!Device_Set_Object_Instance_Number(
            GATEWAY_DEVICE_INSTANCE)) {

        fprintf(stderr,
                "BACnet: Failed to set Device ID\n");
        return -1;
    }

    printf("BACnet Device ID: %u\n",
           (unsigned int)GATEWAY_DEVICE_INSTANCE);

    bacnet_basic_init_callback_set(
        gateway_bacnet_objects_init, NULL);

    bacnet_basic_init();

    dlenv_init();

    bacnet_port_task_callback_set(
        dlenv_maintenance_timer);

    if (!bacnet_port_init()) {
        fprintf(stderr,
                "BACnet: Port initialization failed\n");
        return -1;
    }

    bacnet_initialized = 1;

    printf("BACnet server initialized\n");

    return 0;
}

/* Process BACnet messages */
void bacnet_server_task(void)
{
    if (!bacnet_initialized) {
        return;
    }

    bacnet_basic_task();
    bacnet_port_task();
}

/* Update BACnet Analog Value from gateway */
int bacnet_server_set_value(
    uint32_t object_instance,
    float value)
{
    if (!bacnet_initialized) {
        return -1;
    }

    if (!Analog_Value_Valid_Instance(object_instance)) {
        return -1;
    }

    if (!Analog_Value_Present_Value_Set(
            object_instance,
            value,
            BACNET_MAX_PRIORITY)) {
        return -1;
    }

    return 0;
}

/* Cleanup */
void bacnet_server_close(void)
{
    if (bacnet_initialized) {
        datalink_cleanup();
        bacnet_initialized = 0;
    }
}
