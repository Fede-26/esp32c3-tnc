#pragma once
/* The little of FreeRTOS and of ESP-IDF that main/tcp.c uses, for a computer. */
#include <assert.h>
#include <pthread.h>
#include <stdint.h>
#include <stdlib.h>
#define portMAX_DELAY 0
#define ESP_OK 0
#define ESP_FAIL -1
#define ESP_ERROR_CHECK(x) assert((x) == ESP_OK)
