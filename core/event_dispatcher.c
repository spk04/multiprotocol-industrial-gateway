#include <stdio.h>
#include "event_dispatcher.h"

static EventCallback subscribers[MAX_EVENT_SUBSCRIBERS];

static uint32_t subscriber_count = 0;


int event_dispatcher_init(void)
{
    subscriber_count = 0;

    for (int i = 0; i < MAX_EVENT_SUBSCRIBERS; i++)
    {
        subscribers[i] = NULL;
    }

    return 0;
}


int event_subscribe(EventCallback callback)
{
    if (callback == NULL)
        return -1;

    if (subscriber_count >= MAX_EVENT_SUBSCRIBERS)
        return -2;

    subscribers[subscriber_count] = callback;
    subscriber_count++;

    return 0;
}


int event_publish(const GatewayEvent *event)
{
    if (event == NULL)
        return -1;

    for (uint32_t i = 0; i < subscriber_count; i++)
    {
        if (subscribers[i] != NULL)
        {
            subscribers[i](event);
        }
    }

    return 0;
}
