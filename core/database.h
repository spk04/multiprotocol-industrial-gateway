
#ifndef DATABASE_H
#define DATABASE_H

#include "data_model.h"

#define MAX_DATA_POINTS 100

int database_init(void);

int register_data_point(const DataPoint *point);

DataPoint *get_data_point(uint32_t point_id);

int update_data_point(uint32_t point_id,
                      const PointValue *new_value,
                      SourceProtocol source);

void database_print_all(void);

#endif
