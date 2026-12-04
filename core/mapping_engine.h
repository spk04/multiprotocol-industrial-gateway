#ifndef MAPPING_ENGINE_H
#define MAPPING_ENGINE_H

#include <stdint.h>
#include "event_dispatcher.h"

#define MAX_GATEWAY_MAPPINGS 32

typedef int (*ProtocolWriteHandler)(
    const GatewayEvent *event,
    uint32_t destination_id
);

int mapping_engine_init(void);

int mapping_add(uint32_t source_point_id,
                SourceProtocol destination_protocol,
                uint32_t destination_id);

int mapping_register_transport(
    SourceProtocol protocol,
    ProtocolWriteHandler handler
);

#endif