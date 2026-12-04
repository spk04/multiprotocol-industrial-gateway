
#ifndef DATA_MODEL_H
#define DATA_MODEL_H

#include "data_types.h"

typedef enum
{
    TYPE_BOOL,
    TYPE_UINT16,
    TYPE_INT16,
    TYPE_UINT32,
    TYPE_INT32,
    TYPE_UINT64,
    TYPE_INT64,
    TYPE_FLOAT,
    TYPE_DOUBLE,
    TYPE_BYTES

} DataType;

#define MAX_POINT_BYTES 16

typedef union
{
    bool boolean;

    uint16_t u16;
    int16_t i16;

    uint32_t u32;
    int32_t i32;

    uint64_t u64;
    int64_t i64;

    float f32;
    double f64;

    uint8_t bytes[MAX_POINT_BYTES];

} PointValue;

typedef struct
{
    uint32_t point_id;

    DataType datatype;

    PointValue value;

    uint8_t value_length;

    DataQuality quality;

    SourceProtocol source;

    uint64_t timestamp_ms;

    uint32_t sequence_number;

} DataPoint;

#endif
