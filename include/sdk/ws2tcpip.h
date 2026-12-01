// ws2tcpip.h: the one of MinGW-w64, then the names of its structs without "struct" (as in winsock2.h)
#include "../../mingw/include/ws2tcpip.h"

#ifndef __WCC_WS2TCPIP_ADDED
#define __WCC_WS2TCPIP_ADDED
typedef struct sockaddr_in6 sockaddr_in6;
typedef struct in6_addr in6_addr;
typedef struct ip_mreq ip_mreq;
typedef struct ipv6_mreq ipv6_mreq;
typedef struct addrinfo addrinfo;
typedef struct addrinfoW addrinfoW;
#endif
