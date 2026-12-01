// winsock2.h: the one of MinGW-w64, then the names of its structs without "struct", as code
// written for C++ takes them: sockaddr *a, sockaddr_in in, hostent *h...
#include "../../mingw/include/winsock2.h"

#ifndef __WCC_WINSOCK2_ADDED
#define __WCC_WINSOCK2_ADDED
typedef struct sockaddr sockaddr;
typedef struct in_addr in_addr;
typedef struct sockaddr_in sockaddr_in;
typedef struct sockaddr_storage sockaddr_storage;
typedef struct linger linger;
typedef struct timeval timeval;
typedef struct pollfd pollfd;
typedef struct hostent hostent;
typedef struct servent servent;
typedef struct protoent protoent;
#endif
