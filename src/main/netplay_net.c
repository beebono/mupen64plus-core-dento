/* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * *
 *   Mupen64plus - netplay_net.c                                           *
 *   Mupen64Plus homepage: https://mupen64plus.org/                        *
 *                                                                         *
 *   This program is free software; you can redistribute it and/or modify  *
 *   it under the terms of the GNU General Public License as published by  *
 *   the Free Software Foundation; either version 2 of the License, or     *
 *   (at your option) any later version.                                   *
 * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * */

/* See netplay_net.h. Semantics as SDL_net's for what netplay.c relies on: UDP is non-blocking (Recv returns 0 when
 * nothing waits), TCP is blocking (Recv returns what arrived, <= 0 on error or close), Send returns the bytes sent. */

#include "netplay_net.h"

#include <errno.h>
#include <fcntl.h>
#include <netdb.h>
#include <netinet/in.h>
#include <netinet/tcp.h>
#include <poll.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

int np_init(void) { return 0; }
void np_quit(void) {}

int np_resolve_host(np_ipaddress *ip, const char *host, uint16_t port)
{
    struct addrinfo hints, *res = NULL;
    memset(ip, 0, sizeof(*ip));
    ip->port = htons(port);
    if (host == NULL)
    {
        ip->host = htonl(INADDR_ANY);
        return 0;
    }
    memset(&hints, 0, sizeof(hints));
    hints.ai_family = AF_INET;
    if (getaddrinfo(host, NULL, &hints, &res) != 0 || res == NULL)
    {
        ip->host = htonl(INADDR_NONE);
        return -1;
    }
    ip->host = ((struct sockaddr_in *)res->ai_addr)->sin_addr.s_addr;
    freeaddrinfo(res);
    return 0;
}

static void to_sockaddr(const np_ipaddress *ip, struct sockaddr_in *a)
{
    memset(a, 0, sizeof(*a));
    a->sin_family = AF_INET;
    a->sin_addr.s_addr = ip->host;
    a->sin_port = ip->port;
}

struct np_udp *np_udp_open(uint16_t port)
{
    struct sockaddr_in a;
    struct np_udp *s = calloc(1, sizeof(*s));
    if (s == NULL)
        return NULL;
    s->channel = socket(AF_INET, SOCK_DGRAM, 0);
    if (s->channel < 0)
    {
        free(s);
        return NULL;
    }
    memset(&a, 0, sizeof(a));
    a.sin_family = AF_INET;
    a.sin_addr.s_addr = htonl(INADDR_ANY);
    a.sin_port = htons(port);
    if (bind(s->channel, (struct sockaddr *)&a, sizeof(a)) != 0)
    {
        close(s->channel);
        free(s);
        return NULL;
    }
    fcntl(s->channel, F_SETFL, fcntl(s->channel, F_GETFL, 0) | O_NONBLOCK);
    return s;
}

int np_udp_bind(struct np_udp *s, int channel, const np_ipaddress *ip)
{
    (void)channel;
    if (s == NULL || ip == NULL)
        return -1;
    s->dest = *ip;
    s->bound = 1;
    return 0;
}

void np_udp_unbind(struct np_udp *s, int channel)
{
    (void)channel;
    if (s != NULL)
        s->bound = 0;
}

void np_udp_close(struct np_udp *s)
{
    if (s == NULL)
        return;
    close(s->channel);
    free(s);
}

int np_udp_send(struct np_udp *s, int channel, np_udppacket *p)
{
    struct sockaddr_in a;
    if (s == NULL || p == NULL || channel < 0 || !s->bound)
        return 0;
    to_sockaddr(&s->dest, &a);
    return sendto(s->channel, p->data, (size_t)p->len, 0, (struct sockaddr *)&a, sizeof(a)) == p->len ? 1 : 0;
}

int np_udp_recv(struct np_udp *s, np_udppacket *p)
{
    struct sockaddr_in a;
    socklen_t al = sizeof(a);
    ssize_t n;
    if (s == NULL || p == NULL)
        return -1;
    do
        n = recvfrom(s->channel, p->data, (size_t)p->maxlen, 0, (struct sockaddr *)&a, &al);
    while (n < 0 && errno == EINTR);
    if (n < 0)
        return (errno == EAGAIN || errno == EWOULDBLOCK) ? 0 : -1;
    p->len = (int)n;
    p->channel = -1;
    p->address.host = a.sin_addr.s_addr;
    p->address.port = a.sin_port;
    return 1;
}

np_udppacket *np_alloc_packet(int size)
{
    np_udppacket *p = calloc(1, sizeof(*p));
    if (p == NULL)
        return NULL;
    p->data = malloc((size_t)(size > 0 ? size : 1));
    if (p->data == NULL)
    {
        free(p);
        return NULL;
    }
    p->maxlen = size;
    return p;
}

void np_free_packet(np_udppacket *p)
{
    if (p == NULL)
        return;
    free(p->data);
    free(p);
}

struct np_tcp *np_tcp_open(const np_ipaddress *ip)
{
    struct sockaddr_in a;
    int one = 1;
    struct np_tcp *s = calloc(1, sizeof(*s));
    if (s == NULL)
        return NULL;
    s->fd = socket(AF_INET, SOCK_STREAM, 0);
    if (s->fd < 0)
    {
        free(s);
        return NULL;
    }
    to_sockaddr(ip, &a);
    if (connect(s->fd, (struct sockaddr *)&a, sizeof(a)) != 0)
    {
        close(s->fd);
        free(s);
        return NULL;
    }
    setsockopt(s->fd, IPPROTO_TCP, TCP_NODELAY, &one, sizeof(one));
    return s;
}

int np_tcp_send(struct np_tcp *s, const void *data, int len)
{
    const uint8_t *p = data;
    int sent = 0;
    if (s == NULL)
        return -1;
    while (sent < len)
    {
        ssize_t n = send(s->fd, p + sent, (size_t)(len - sent), MSG_NOSIGNAL);
        if (n < 0 && errno == EINTR)
            continue;
        if (n <= 0)
            break;
        sent += (int)n;
    }
    return sent;
}

int np_tcp_recv(struct np_tcp *s, void *data, int maxlen)
{
    ssize_t n;
    if (s == NULL)
        return -1;
    do
        n = recv(s->fd, data, (size_t)maxlen, 0);
    while (n < 0 && errno == EINTR);
    return (int)n;
}

void np_tcp_close(struct np_tcp *s)
{
    if (s == NULL)
        return;
    close(s->fd);
    free(s);
}

struct np_set *np_alloc_socket_set(int max)
{
    struct np_set *set = calloc(1, sizeof(*set));
    (void)max;
    if (set != NULL)
        set->fd = -1;
    return set;
}

int np_udp_add_socket(struct np_set *set, struct np_udp *s)
{
    if (set == NULL || s == NULL)
        return -1;
    set->fd = s->channel;
    return 1;
}

int np_check_sockets(struct np_set *set, uint32_t timeout_ms)
{
    struct pollfd pf;
    if (set == NULL || set->fd < 0)
        return -1;
    pf.fd = set->fd;
    pf.events = POLLIN;
    pf.revents = 0;
    return poll(&pf, 1, (int)timeout_ms);
}

void np_free_socket_set(struct np_set *set)
{
    free(set);
}

void np_write32(uint32_t v, void *p)
{
    uint8_t *b = p;
    b[0] = (uint8_t)(v >> 24);
    b[1] = (uint8_t)(v >> 16);
    b[2] = (uint8_t)(v >> 8);
    b[3] = (uint8_t)v;
}

uint32_t np_read32(const void *p)
{
    const uint8_t *b = p;
    return ((uint32_t)b[0] << 24) | ((uint32_t)b[1] << 16) | ((uint32_t)b[2] << 8) | b[3];
}
