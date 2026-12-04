#include <stdio.h>
#include <stdlib.h>
#include <errno.h>
#include <signal.h>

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

    /* Create Modbus RTU slave on virtual serial port */
    ctx = modbus_new_rtu(
        "/tmp/ttyV1",
        9600,
        'N',
        8,
        1
    );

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

    /* Create 10 holding registers */
    mapping = modbus_mapping_new(0, 0, 10, 0);
    mapping->tab_registers[0] = 2000;

    if (mapping == NULL)
    {
        fprintf(stderr, "Modbus mapping allocation failed\n");
        modbus_free(ctx);
        return 1;
    }
    mapping->tab_registers[0] = 2000;

    printf("Initial holding register 40001 value: %u\n",
       mapping->tab_registers[0]);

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
    printf("Waiting for master requests...\n");

    while (running)
    {
        int received = modbus_receive(ctx, query);

        if (received > 0)
        {
            printf("\n[MODBUS SLAVE] Request received\n");

            if (modbus_reply(ctx, query, received, mapping) == -1)
            {
                fprintf(stderr, "Modbus reply failed: %s\n",
                        modbus_strerror(errno));
            }
            else
            {
                printf("[MODBUS SLAVE] Request processed\n");
                printf("Holding register 40001 value: %u\n",
                       mapping->tab_registers[0]);
            }
        }
        else if (received == -1 && running)
        {
            fprintf(stderr, "Modbus receive error: %s\n",
                    modbus_strerror(errno));
        }
    }

    printf("\nStopping Modbus slave...\n");

    modbus_close(ctx);
    modbus_mapping_free(mapping);
    modbus_free(ctx);

    return 0;
}