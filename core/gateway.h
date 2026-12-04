
#ifndef GATEWAY_H
#define GATEWAY_H

#include "data_model.h"

int gateway_init(void);

int gateway_update_point(uint32_t point_id,
                         const PointValue *new_value,
                         SourceProtocol source);

#endif
