#ifndef EVENT_DISPATCHER_H
#define EVENT_DISPATCHER_H

#include "data_model.h"

#define MAX_EVENT_SUBSCRIBERS 10

typedef struct
{
    uint32_t point_id;
    DataType datatype;
    PointValue value;
    DataQuality quality;
    SourceProtocol source;
    uint32_t sequence_number;

} GatewayEvent;

/* Callback function type */
typedef void (*EventCallback)(const GatewayEvent *event);

int event_dispatcher_init(void);

int event_subscribe(EventCallback callback);

int event_publish(const GatewayEvent *event);

#endif
