
#include <stdio.h>

#include "gateway.h"
#include "database.h"
#include "event_dispatcher.h"

int gateway_init(void)
{
    if (database_init() != 0)
    {
        printf("Database initialization failed!\n");
        return -1;
    }

    if (event_dispatcher_init() != 0)
    {
        printf("Event dispatcher initialization failed!\n");
        return -1;
    }

    printf("Gateway core initialized successfully!\n");

    return 0;
}

int gateway_update_point(uint32_t point_id,
                         const PointValue *new_value,
                         SourceProtocol source)
{
    if (new_value == NULL)
        return -1;

    /* Update the database */
    if (update_data_point(point_id, new_value, source) != 0)
        return -2;

    /* Retrieve the updated point */
    DataPoint *point = get_data_point(point_id);

    if (point == NULL)
        return -3;

    /* Automatically create an event */
    GatewayEvent event = {0};

    event.point_id = point->point_id;
    event.datatype = point->datatype;
    event.value = point->value;
    event.quality = point->quality;
    event.source = point->source;
    event.sequence_number = point->sequence_number;

    /* Automatically publish the event */
    if (event_publish(&event) != 0)
        return -4;

    return 0;
}
