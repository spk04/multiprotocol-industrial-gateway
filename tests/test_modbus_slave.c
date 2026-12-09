

#define _POSIX_C_SOURCE 200809L

#include <stdio.h>
#include <stdlib.h>
#include <errno.h>
#include <signal.h>
#include <stdint.h>
#include <string.h>
#include <unistd.h>
#include <sys/select.h>

#include <modbus.h>

static volatile sig_atomic_t running = 1;

static void stop_server(int signal_number)
{
    (void)signal_number;
    running = 0;
}

int main(void)
{
    modbus_t *ctx = NULL;
    modbus_mapping_t *mapping = NULL;
    uint8_t query[MODBUS_RTU_MAX_ADU_LENGTH];

    signal(SIGINT, stop_server);
    signal(SIGTERM, stop_server);

    ctx = modbus_new_rtu("/tmp/ttyV1", 9600, 'N', 8, 1);

    if (ctx == NULL)
    {
        fprintf(stderr, "Modbus context creation failed\n");
        return 1;
    }

    if (modbus_set_slave(ctx, 1) == -1)
    {
        fprintf(stderr, "Slave configuration failed: %s\n",
                modbus_strerror(errno));
        modbus_free(ctx);
        return 1;
    }

    mapping = modbus_mapping_new(0, 0, 10, 0);

    if (mapping == NULL)
    {
        fprintf(stderr, "Modbus mapping allocation failed\n");
        modbus_free(ctx);
        return 1;
    }

    mapping->tab_registers[0] = 2000;

    if (modbus_connect(ctx) == -1)
    {
        fprintf(stderr, "Modbus connection failed: %s\n",
                modbus_strerror(errno));
        modbus_mapping_free(mapping);
        modbus_free(ctx);
        return 1;
    }

    printf("Modbus RTU Slave Started\n");
    printf("Serial port: /tmp/ttyV1\n");
    printf("Baud rate: 9600\n");
    printf("Slave ID: 1\n");
    printf("Holding register 40001 is address 0\n");
    printf("Initial value: %u\n", mapping->tab_registers[0]);
    printf("Enter a value (0-65535) and press Enter to update register 40001.\n");
    printf("Waiting for master requests...\n\n");
    fflush(stdout);

    while (running)
    {
        fd_set read_fds;
        struct timeval timeout;

        FD_ZERO(&read_fds);
        FD_SET(STDIN_FILENO, &read_fds);
        FD_SET(modbus_get_socket(ctx), &read_fds);

        int max_fd = modbus_get_socket(ctx);
        if (STDIN_FILENO > max_fd)
            max_fd = STDIN_FILENO;

        timeout.tv_sec = 0;
        timeout.tv_usec = 200000;

        int ready = select(max_fd + 1, &read_fds, NULL, NULL, &timeout);

        if (ready < 0)
        {
            if (errno == EINTR)
                continue;

            perror("select");
            break;
        }

        if (ready == 0)
            continue;

        if (FD_ISSET(STDIN_FILENO, &read_fds))
        {
            char line[64];

            if (fgets(line, sizeof(line), stdin) == NULL)
                break;

            char *end;
            errno = 0;
            unsigned long value = strtoul(line, &end, 10);

            while (*end == ' ' || *end == '\t' ||
                   *end == '\n' || *end == '\r')
                end++;

            if (errno != 0 || end == line || *end != '\0' ||
                value > 65535)
            {
                printf("Invalid value. Enter a number from 0 to 65535.\n");
            }
            else
            {
                mapping->tab_registers[0] = (uint16_t)value;
                printf("[SLAVE] Register 40001 updated to %u\n",
                       mapping->tab_registers[0]);
            }

            fflush(stdout);
        }

        if (FD_ISSET(modbus_get_socket(ctx), &read_fds))
        {
            int received = modbus_receive(ctx, query);

            if (received > 0)
            {
                if (modbus_reply(ctx, query, received, mapping) == -1)
                {
                    fprintf(stderr, "Modbus reply failed: %s\n",
                            modbus_strerror(errno));
                }
                else
                {
                    
                }
            }
            else if (received == -1 && running)
            {
                fprintf(stderr, "Modbus receive error: %s\n",
                        modbus_strerror(errno));
            }
        }
    }

    printf("\nStopping Modbus slave...\n");

    modbus_close(ctx);
    modbus_mapping_free(mapping);
    modbus_free(ctx);

    return 0;
}
