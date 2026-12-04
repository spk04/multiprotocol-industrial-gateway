#include <stdio.h>
#include "can_interface.h"

int main(void)
{
    CanFrame frame;

    if (can_init("vcan0") != 0)
    {
        printf("CAN initialization failed!\n");
        return 1;
    }

    printf("Waiting for CAN frame...\n");

    if (can_receive(&frame) == 0)
    {
        printf("\nCAN Frame Received!\n");
        printf("CAN ID: 0x%X\n", frame.id);
        printf("DLC: %u\n", frame.dlc);

        printf("Data: ");

        for (int i = 0; i < frame.dlc; i++)
            printf("%02X ", frame.data[i]);

        printf("\n");
    }

    can_close();

    return 0;
}
