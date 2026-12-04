
#include <stdio.h>
#include <string.h>

#include "database.h"

static DataPoint points[MAX_DATA_POINTS];
static uint32_t point_count = 0;

int database_init(void)
{
    point_count = 0;
    memset(points, 0, sizeof(points));

    return 0;
}

int register_data_point(const DataPoint *point)
{
    if (point == NULL || point_count >= MAX_DATA_POINTS)
        return -1;

    if (get_data_point(point->point_id) != NULL)
        return -2;

    points[point_count] = *point;
    point_count++;

    return 0;
}

DataPoint *get_data_point(uint32_t point_id)
{
    for (uint32_t i = 0; i < point_count; i++)
    {
        if (points[i].point_id == point_id)
            return &points[i];
    }

    return NULL;
}

int update_data_point(uint32_t point_id,
                      const PointValue *new_value,
                      SourceProtocol source)
{
    if (new_value == NULL)
        return -1;

    DataPoint *point = get_data_point(point_id);

    if (point == NULL)
        return -2;

    point->value = *new_value;
    point->source = source;
    point->quality = QUALITY_GOOD;
    point->sequence_number++;

    return 0;
}

void database_print_all(void)
{
    printf("\n--- Gateway Data Point Database ---\n");

    for (uint32_t i = 0; i < point_count; i++)
    {
        printf("ID: %u | Quality: %d | Sequence: %u\n",
               points[i].point_id,
               points[i].quality,
               points[i].sequence_number);
    }
}
