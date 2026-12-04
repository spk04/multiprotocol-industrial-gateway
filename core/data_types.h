#ifndef DATA_TYPES_H
#define DATA_TYPES_H

#include <stdint.h>
#include <stdbool.h>

typedef enum
{
    QUALITY_GOOD,
    QUALITY_STALE,
    QUALITY_INVALID,
    QUALITY_COMM_LOST

} DataQuality;

typedef enum
{
    SOURCE_MODBUS,
    SOURCE_CAN,
    SOURCE_BACNET

} SourceProtocol;

#endif

