
#ifndef CAN_INTERFACE_H
#define CAN_INTERFACE_H

#include <stdint.h>

typedef struct
{
    uint32_t id;
    uint8_t dlc;
    uint8_t data[8];
    uint8_t is_extended;

} CanFrame;

int can_init(const char *interface_name);

int can_receive(CanFrame *frame);
int can_receive_timeout(CanFrame *frame, int timeout_ms);

int can_transmit(const CanFrame *frame);

void can_close(void);

#endif
