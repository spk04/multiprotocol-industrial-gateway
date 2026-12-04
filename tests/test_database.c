#include <stdio.h>
#include <string.h>
#include "database.h"

int main(void)
{
    database_init();

    DataPoint motor;

    memset(&motor, 0, sizeof(motor));

    motor.point_id = 1001;
    motor.datatype = TYPE_UINT16;
    motor.value.u16 = 1500;
    motor.quality = QUALITY_GOOD;
    motor.source = SOURCE_CAN;

    if (register_data_point(&motor) != 0)
    {
        printf("Registration failed!\n");
        return 1;
    }

    printf("Motor point registered successfully!\n");

    PointValue new_value;
    new_value.u16 = 1800;

    update_data_point(1001, &new_value, SOURCE_CAN);

    DataPoint *point = get_data_point(1001);

    if (point != NULL)
    {
        printf("Motor Speed: %u RPM\n", point->value.u16);
        printf("Sequence Number: %u\n", point->sequence_number);
    }

    database_print_all();

    return 0;
}
