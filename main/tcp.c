/* KISS over TCP. tests/test_tcp.c runs this file on a computer. */
#include <errno.h>
#include <fcntl.h>
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>
#include <freertos/task.h>
#include <lwip/sockets.h>
#include <string.h>
#include "links.h"

#define PORT 8001
#define CLIENTS 3

static struct {
    int socket;
    kiss_rx_t kiss;
} clients[CLIENTS];
static SemaphoreHandle_t lock; // also says that the rest is ready

static void drop(int i)
{
    xSemaphoreTake(lock, portMAX_DELAY);
    close(clients[i].socket);
    clients[i].socket = -1;
    xSemaphoreGive(lock);
}

bool tcp_connected(void)
{
    if (!lock) return false;
    for (int i = 0; i < CLIENTS; i++)
        if (clients[i].socket >= 0) return true;
    return false;
}

void tcp_send(const uint8_t *bytes, int size)
{
    if (!lock) return;
    xSemaphoreTake(lock, portMAX_DELAY);
    for (int i = 0; i < CLIENTS; i++) {
        if (clients[i].socket < 0) continue;
        // Never waits for a slow program. One that takes only a part gets disconnected, or its next frame would be broken.
        int done = send(clients[i].socket, bytes, size, 0);
        if (done >= 0 && done < size) shutdown(clients[i].socket, SHUT_RDWR);
    }
    xSemaphoreGive(lock);
}

static void server(void *unused)
{
    static uint8_t bytes[512];
    int listener = socket(AF_INET, SOCK_STREAM, 0), yes = 1;
    setsockopt(listener, SOL_SOCKET, SO_REUSEADDR, &yes, sizeof yes);
    const struct sockaddr_in here = {.sin_family = AF_INET, .sin_port = htons(PORT), .sin_addr.s_addr = htonl(INADDR_ANY)};
    ESP_ERROR_CHECK(bind(listener, (const struct sockaddr *)&here, sizeof here) || listen(listener, CLIENTS) ? ESP_FAIL : ESP_OK);
    while (true) {
        fd_set ready;
        FD_ZERO(&ready);
        FD_SET(listener, &ready);
        int highest = listener;
        for (int i = 0; i < CLIENTS; i++) {
            if (clients[i].socket < 0) continue;
            FD_SET(clients[i].socket, &ready);
            if (clients[i].socket > highest) highest = clients[i].socket;
        }
        if (select(highest + 1, &ready, NULL, NULL, NULL) < 0) continue;
        for (int i = 0; i < CLIENTS; i++) {
            if (clients[i].socket < 0 || !FD_ISSET(clients[i].socket, &ready)) continue;
            int size = recv(clients[i].socket, bytes, sizeof bytes, 0);
            if (size > 0) links_bytes(&clients[i].kiss, bytes, size, false);
            else if (size == 0 || errno != EAGAIN) drop(i);
        }
        if (!FD_ISSET(listener, &ready)) continue;
        int client = accept(listener, NULL, NULL), place = 0;
        if (client < 0) continue;
        while (place < CLIENTS && clients[place].socket >= 0) place++;
        if (place == CLIENTS) {
            close(client);
            continue;
        }
        fcntl(client, F_SETFL, O_NONBLOCK);
        // Finds out within a minute that a phone went away.
        int idle = 30, every = 10, count = 3;
        setsockopt(client, SOL_SOCKET, SO_KEEPALIVE, &yes, sizeof yes);
        setsockopt(client, IPPROTO_TCP, TCP_KEEPIDLE, &idle, sizeof idle);
        setsockopt(client, IPPROTO_TCP, TCP_KEEPINTVL, &every, sizeof every);
        setsockopt(client, IPPROTO_TCP, TCP_KEEPCNT, &count, sizeof count);
        setsockopt(client, IPPROTO_TCP, TCP_NODELAY, &yes, sizeof yes);
        xSemaphoreTake(lock, portMAX_DELAY);
        memset(&clients[place].kiss, 0, sizeof clients[place].kiss);
        clients[place].socket = client;
        xSemaphoreGive(lock);
    }
}

void tcp_start(void)
{
    for (int i = 0; i < CLIENTS; i++) clients[i].socket = -1;
    lock = xSemaphoreCreateMutex();
    xTaskCreate(server, "tcp", 4096, NULL, 6, NULL);
}
