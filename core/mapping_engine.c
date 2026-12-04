#include <stdio.h>
#include <string.h>

#include "mapping_engine.h"

typedef struct
{
    uint32_t source_point_id;
    SourceProtocol destination_protocol;
    uint32_t destination_id;
} GatewayMapping;

static GatewayMapping mappings[MAX_GATEWAY_MAPPINGS];

static uint32_t mapping_count = 0;

static ProtocolWriteHandler transport_handlers[3];

/* Called whenever the Gateway Core publishes an event */
static void mapping_event_handler(const GatewayEvent *event)
{
    if (event == NULL)
        return;

    for (uint32_t i = 0; i < mapping_count; i++)
    {
        GatewayMapping *mapping = &mappings[i];

        if (mapping->source_point_id != event->point_id)
            continue;

        /*
         * Do not send an update back to
         * the protocol from which it originated.
         */
        if (mapping->destination_protocol == event->source)
            continue;

        ProtocolWriteHandler handler =
            transport_handlers[mapping->destination_protocol];

        if (handler == NULL)
        {
            printf("[MAPPING] No transport handler registered!\n");
            continue;
        }

        printf("\n[MAPPING ENGINE]\n");
        printf("Source Point: %u\n", event->point_id);
        printf("Destination Protocol: %d\n",
               mapping->destination_protocol);
        printf("Destination ID: %u\n",
               mapping->destination_id);

        handler(event, mapping->destination_id);
    }
}

int mapping_engine_init(void)
{
    mapping_count = 0;

    memset(mappings, 0, sizeof(mappings));
    memset(transport_handlers, 0, sizeof(transport_handlers));

    if (event_subscribe(mapping_event_handler) != 0)
    {
        printf("Mapping engine subscription failed!\n");
        return -1;
    }

    printf("Mapping engine initialized successfully!\n");

    return 0;
}

int mapping_add(uint32_t source_point_id,
                SourceProtocol destination_protocol,
                uint32_t destination_id)
{
    if (destination_protocol > SOURCE_BACNET)
        return -1;

    if (mapping_count >= MAX_GATEWAY_MAPPINGS)
        return -2;

    GatewayMapping *mapping = &mappings[mapping_count];

    mapping->source_point_id = source_point_id;
    mapping->destination_protocol = destination_protocol;
    mapping->destination_id = destination_id;

    mapping_count++;

    printf("[MAPPING] Mapping added: Point %u -> Protocol %d, ID %u\n",
           source_point_id,
           destination_protocol,
           destination_id);

    return 0;
}

int mapping_register_transport(
    SourceProtocol protocol,
    ProtocolWriteHandler handler)
{
    if (protocol > SOURCE_BACNET || handler == NULL)
        return -1;

    transport_handlers[protocol] = handler;

    return 0;
}