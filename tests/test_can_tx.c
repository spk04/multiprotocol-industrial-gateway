#include <stdio.h>
#include <string.h>
#include "can_interface.h"

int main(void)
{
    CanFrame frame;

    memset(&frame, 0, sizeof(frame));

    frame.id = 0x101;
    frame.dlc = 4;
    frame.is_extended = 0;

    frame.data[0] = 0xE8;
    frame.data[1] = 0x03;
    frame.data[2] = 0x00;
    frame.data[3] = 0x00;

    if (can_init("vcan0") != 0)
    {
        printf("CAN initialization failed!\n");
        return 1;
    }

    if (can_transmit(&frame) == 0)
        printf("CAN frame transmitted successfully!\n");

    can_close();

    return 0;
}
