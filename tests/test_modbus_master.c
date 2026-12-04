#include <stdio.h>
#include "modbus_interface.h"

int main(void)
{
    if (modbus_master_init("/tmp/ttyV0", 9600, 1) != 0)
    {
        printf("Modbus master initialization failed!\n");
        return 1;
    }

    printf("Writing 1500 to holding register 40001...\n");

    /*
     * Modbus address 0 = holding register 40001.
     */
    if (modbus_master_write_register(0, 1500) != 0)
    {
        printf("Register write failed!\n");
        modbus_master_close();
        return 1;
    }

    printf("Modbus write test successful!\n");

    modbus_master_close();

    return 0;
}