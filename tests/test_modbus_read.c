#include <stdio.h>
#include <stdint.h>

#include "modbus_interface.h"

int main(void)
{
    uint16_t value = 0;

    if (modbus_master_init("/tmp/ttyV0", 9600, 1) != 0)
    {
        printf("Modbus master initialization failed!\n");
        return 1;
    }

    printf("\nReading holding register 40001...\n");

    if (modbus_master_read_register(0, &value) != 0)
    {
        printf("Modbus read failed!\n");
        modbus_master_close();
        return 1;
    }

    printf("Received value: %u\n", value);

    modbus_master_close();

    return 0;
}