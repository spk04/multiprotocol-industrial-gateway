#define _DEFAULT_SOURCE

#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <errno.h>

#include <sys/types.h>
#include <sys/socket.h>
#include <sys/ioctl.h>
#include <linux/can.h>
#include <linux/can/raw.h>
#include <net/if.h>
#include <sys/select.h>
#include "can_interface.h"

static int can_socket = -1;


int can_init(const char *interface_name)
{
    struct sockaddr_can address;
    struct ifreq interface_request;

    can_socket = socket(PF_CAN, SOCK_RAW, CAN_RAW);

    if (can_socket < 0)
    {
        perror("CAN socket creation failed");
        return -1;
    }

    memset(&interface_request, 0, sizeof(interface_request));

    strncpy(interface_request.ifr_name,
            interface_name,
            IFNAMSIZ - 1);

    if (ioctl(can_socket, SIOCGIFINDEX,
              &interface_request) < 0)
    {
        perror("CAN interface lookup failed");
        close(can_socket);
        can_socket = -1;
        return -1;
    }

    memset(&address, 0, sizeof(address));

    address.can_family = AF_CAN;
    address.can_ifindex = interface_request.ifr_ifindex;

    if (bind(can_socket,
             (struct sockaddr *)&address,
             sizeof(address)) < 0)
    {
        perror("CAN bind failed");
        close(can_socket);
        can_socket = -1;
        return -1;
    }

    printf("CAN initialized on %s\n", interface_name);

    return 0;
}


int can_receive(CanFrame *frame)
{
    struct can_frame linux_frame;

    if (can_socket < 0 || frame == NULL)
        return -1;

    int bytes = read(can_socket,
                     &linux_frame,
                     sizeof(linux_frame));

    if (bytes < 0)
    {
        perror("CAN receive failed");
        return -1;
    }

    if (bytes != sizeof(linux_frame))
        return -1;

    if (linux_frame.len > 8)
        return -1;

    frame->id = linux_frame.can_id & CAN_EFF_MASK;
    frame->dlc = linux_frame.len;
    frame->is_extended =
        (linux_frame.can_id & CAN_EFF_FLAG) ? 1 : 0;

    memcpy(frame->data,
           linux_frame.data,
           frame->dlc);

    return 0;
}
int can_receive_timeout(CanFrame *frame, int timeout_ms)
{
    if (can_socket < 0 || frame == NULL || timeout_ms < 0)
        return -1;

    fd_set read_fds;
    struct timeval timeout;

    FD_ZERO(&read_fds);
    FD_SET(can_socket, &read_fds);

    timeout.tv_sec = timeout_ms / 1000;
    timeout.tv_usec = (timeout_ms % 1000) * 1000;

    int result = select(can_socket + 1,
                        &read_fds,
                        NULL,
                        NULL,
                        &timeout);

    if (result < 0)
    {
        if (errno == EINTR)
            return 1;

        perror("CAN select failed");
        return -1;
    }

    /* No CAN frame received before timeout */
    if (result == 0)
        return 1;

    /* A frame is available */
    return can_receive(frame);
}

int can_transmit(const CanFrame *frame)
{
    struct can_frame linux_frame;

    if (can_socket < 0 || frame == NULL)
        return -1;

    if (frame->dlc > 8)
        return -1;

    if (frame->is_extended)
    {
        if (frame->id > CAN_EFF_MASK)
            return -1;
    }
    else
    {
        if (frame->id > CAN_SFF_MASK)
            return -1;
    }   

    memset(&linux_frame, 0, sizeof(linux_frame));

    linux_frame.can_id = frame->id;

    if (frame->is_extended)
        linux_frame.can_id |= CAN_EFF_FLAG;

    linux_frame.len = frame->dlc;

    memcpy(linux_frame.data,
           frame->data,
           frame->dlc);

    int bytes = write(can_socket,
                      &linux_frame,
                      sizeof(linux_frame));

    if (bytes != sizeof(linux_frame))
    {
        perror("CAN transmission failed");
        return -1;
    }

    return 0;
}


void can_close(void)
{
    if (can_socket >= 0)
    {
        close(can_socket);
        can_socket = -1;
    }
}
