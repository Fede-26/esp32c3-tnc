#pragma once
static void (*stub_task)(void *);
static void *stub_run(void *argument)
{
    stub_task(argument);
    return NULL;
}
/** For one task only. */
static inline void xTaskCreate(void (*task)(void *), const char *name, int stack, void *argument, int priority, void *handle)
{
    (void)name, (void)stack, (void)priority, (void)handle;
    pthread_t thread;
    stub_task = task;
    pthread_create(&thread, NULL, stub_run, argument);
}
