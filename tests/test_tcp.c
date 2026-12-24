// The TCP server with real sockets: three programs at a time, frames both ways, and programs that leave or do not read.
#include <errno.h>
#include <freertos/FreeRTOS.h>
#include <lwip/sockets.h>
#include <signal.h>
#include <stdio.h>
#include <string.h>
#include "links.h"

static int failures;
static volatile int commands, last;

static void check(const char *name, bool ok)
{
    printf("%s %s\n", ok ? "ok  " : "FAIL", name);
    failures += !ok;
}

void links_bytes(kiss_rx_t *kiss, const uint8_t *bytes, int size, bool owner)
{
    if (owner) failures++;
    for (int i = 0; i < size; i++)
        if (kiss_rx(kiss, bytes[i])) last = kiss->data[1], commands++;
}

static int join(void)
{
    int s = socket(AF_INET, SOCK_STREAM, 0);
    const struct sockaddr_in there = {.sin_family = AF_INET, .sin_port = htons(8001), .sin_addr.s_addr = htonl(INADDR_LOOPBACK)};
    if (connect(s, (const struct sockaddr *)&there, sizeof there)) return -1;
    setsockopt(s, SOL_SOCKET, SO_RCVTIMEO, &(struct timeval){.tv_sec = 1}, sizeof(struct timeval));
    usleep(50000);
    return s;
}

int main(void)
{
    uint8_t bytes[1000];
    signal(SIGPIPE, SIG_IGN);
    check("nobody before the start", !tcp_connected());
    tcp_send(bytes, 1);
    tcp_start();
    usleep(100000);
    check("nobody after the start", !tcp_connected());

    int s[4];
    for (int i = 0; i < 4; i++) s[i] = join();
    check("connected", tcp_connected());
    check("the fourth is refused", recv(s[3], bytes, sizeof bytes, 0) == 0);
    tcp_send((const uint8_t *)"\xC0\x00hello\xC0", 8);
    bool all = true;
    for (int i = 0; i < 3; i++) all &= recv(s[i], bytes, sizeof bytes, 0) == 8 && !memcmp(bytes, "\xC0\x00hello\xC0", 8);
    check("a packet for all three", all);

    // Halves of two programs at the same time must not mix.
    send(s[0], "\xC0\x00\x01", 3, 0);
    usleep(20000);
    send(s[1], "\xC0\x00\x02\xC0", 4, 0);
    usleep(20000);
    check("one frame from the second", commands == 1 && last == 2);
    send(s[0], "\xC0", 1, 0);
    usleep(20000);
    check("then one from the first", commands == 2 && last == 1);

    close(s[0]);
    usleep(50000);
    s[0] = join();
    tcp_send((const uint8_t *)"again", 5);
    check("a place becomes free", recv(s[0], bytes, sizeof bytes, 0) == 5);

    // The first two never read. The third must go on.
    memset(bytes, 0, sizeof bytes);
    for (int i = 0; i < 20000; i++) {
        tcp_send(bytes, sizeof bytes);
        recv(s[2], bytes, sizeof bytes, MSG_DONTWAIT);
    }
    while (recv(s[2], bytes, sizeof bytes, 0) > 0) {}
    int before = commands;
    send(s[2], "\xC0\x00\x03\xC0", 4, 0);
    usleep(50000);
    check("programs that do not read stop nobody", commands == before + 1 && last == 3);
    for (int i = 0; i < 3; i++) close(s[i]);
    usleep(50000);
    check("nobody at the end", !tcp_connected());
    return failures != 0;
}
