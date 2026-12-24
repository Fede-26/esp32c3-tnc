#pragma once
typedef pthread_mutex_t *SemaphoreHandle_t;
static inline SemaphoreHandle_t xSemaphoreCreateMutex(void)
{
    static pthread_mutex_t mutex = PTHREAD_MUTEX_INITIALIZER;
    return &mutex;
}
#define xSemaphoreTake(mutex, wait) pthread_mutex_lock(mutex)
#define xSemaphoreGive(mutex) pthread_mutex_unlock(mutex)
