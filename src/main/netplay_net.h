/* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * *
 *   Mupen64plus - netplay_net.h                                           *
 *   Mupen64Plus homepage: https://mupen64plus.org/                        *
 *                                                                         *
 *   This program is free software; you can redistribute it and/or modify  *
 *   it under the terms of the GNU General Public License as published by  *
 *   the Free Software Foundation; either version 2 of the License, or     *
 *   (at your option) any later version.                                   *
 * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * */

/* The part of SDL_net that netplay.c uses, on POSIX sockets (IPv4), so a netplay build needs no SDL2_net: the bundle
 * links statically and the handhelds do not ship it. The SDLNet_* names are macros for the np_* functions here, so
 * nothing clashes with a real SDL_net. Windows, or NETPLAY_SDL_NET=1, use SDL_net itself. */

#ifndef M64P_MAIN_NETPLAY_NET_H
#define M64P_MAIN_NETPLAY_NET_H

#include <stdint.h>

typedef struct {
    uint32_t host;          /* network byte order */
    uint16_t port;          /* network byte order */
} np_ipaddress;

/* the first two members as in SDL_net's struct _UDPsocket (netplay.c reads the descriptor through them) */
struct np_udp {
    int ready;
    int channel;            /* the socket descriptor */
    np_ipaddress dest;
    int bound;
};

struct np_tcp {
    int fd;
};

typedef struct {
    int channel;
    uint8_t *data;
    int len;
    int maxlen;
    int status;
    np_ipaddress address;
} np_udppacket;

struct np_set {
    int fd;
};

int np_init(void);
void np_quit(void);
int np_resolve_host(np_ipaddress *ip, const char *host, uint16_t port);
struct np_udp *np_udp_open(uint16_t port);
int np_udp_bind(struct np_udp *s, int channel, const np_ipaddress *ip);
void np_udp_unbind(struct np_udp *s, int channel);
void np_udp_close(struct np_udp *s);
int np_udp_send(struct np_udp *s, int channel, np_udppacket *p);
int np_udp_recv(struct np_udp *s, np_udppacket *p);
np_udppacket *np_alloc_packet(int size);
void np_free_packet(np_udppacket *p);
struct np_tcp *np_tcp_open(const np_ipaddress *ip);
int np_tcp_send(struct np_tcp *s, const void *data, int len);
int np_tcp_recv(struct np_tcp *s, void *data, int maxlen);
void np_tcp_close(struct np_tcp *s);
struct np_set *np_alloc_socket_set(int max);
int np_udp_add_socket(struct np_set *set, struct np_udp *s);
int np_check_sockets(struct np_set *set, uint32_t timeout_ms);
void np_free_socket_set(struct np_set *set);
void np_write32(uint32_t v, void *p);
uint32_t np_read32(const void *p);

typedef np_ipaddress IPaddress;
typedef struct np_udp *UDPsocket;
typedef struct np_tcp *TCPsocket;
typedef np_udppacket UDPpacket;
typedef struct np_set *SDLNet_SocketSet;

#define SDLNet_Init np_init
#define SDLNet_Quit np_quit
#define SDLNet_ResolveHost np_resolve_host
#define SDLNet_UDP_Open np_udp_open
#define SDLNet_UDP_Bind np_udp_bind
#define SDLNet_UDP_Unbind np_udp_unbind
#define SDLNet_UDP_Close np_udp_close
#define SDLNet_UDP_Send np_udp_send
#define SDLNet_UDP_Recv np_udp_recv
#define SDLNet_AllocPacket np_alloc_packet
#define SDLNet_FreePacket np_free_packet
#define SDLNet_TCP_Open np_tcp_open
#define SDLNet_TCP_Send np_tcp_send
#define SDLNet_TCP_Recv np_tcp_recv
#define SDLNet_TCP_Close np_tcp_close
#define SDLNet_AllocSocketSet np_alloc_socket_set
#define SDLNet_UDP_AddSocket np_udp_add_socket
#define SDLNet_CheckSockets np_check_sockets
#define SDLNet_FreeSocketSet np_free_socket_set
#define SDLNet_Write32 np_write32
#define SDLNet_Read32 np_read32

#endif
