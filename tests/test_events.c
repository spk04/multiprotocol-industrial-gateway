#include <stdio.h>
#include <string.h>

#include "database.h"
#include "event_dispatcher.h"


/* Example subscriber: Modbus */
void modbus_event_handler(const GatewayEvent *event)
{
    printf("[MODBUS] Point %u updated: ",
           event->point_id);

    if (event->datatype == TYPE_UINT16)
        printf("%u\n", event->value.u16);
}


/* Example subscriber: BACnet */
void bacnet_event_handler(const GatewayEvent *event)
{
    printf("[BACNET] Received update for point %u\n",
           event->point_id);
}


int main(void)
{
    database_init();
    event_dispatcher_init();

    /* Register subscribers */
    event_subscribe(modbus_event_handler);
    event_subscribe(bacnet_event_handler);

    /* Create motor speed point */
    DataPoint motor;

    memset(&motor, 0, sizeof(motor));

    motor.point_id = 1001;
    motor.datatype = TYPE_UINT16;
    motor.value.u16 = 1500;
    motor.quality = QUALITY_GOOD;
    motor.source = SOURCE_CAN;

    register_data_point(&motor);

    /* Update motor speed */
    PointValue new_value;
    new_value.u16 = 1800;

    update_data_point(1001, &new_value, SOURCE_CAN);

    /* Retrieve updated point */
    DataPoint *point = get_data_point(1001);

    if (point == NULL)
    {
        printf("Data point not found!\n");
        return 1;
    }

    /* Create event from updated point */
    GatewayEvent event;

    event.point_id = point->point_id;
    event.datatype = point->datatype;
    event.value = point->value;
    event.quality = point->quality;
    event.source = point->source;
    event.sequence_number = point->sequence_number;

    /* Publish event */
    event_publish(&event);

    return 0;
}
