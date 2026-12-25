/* SDL_net.h: a network that is not there. Maelstrom's players sit before one screen here; what it says to others goes nowhere and nobody answers */
#pragma once
#include "more.h"
typedef struct NET_Address NET_Address;
typedef struct NET_DatagramSocket NET_DatagramSocket;
typedef struct { NET_Address *addr; Uint16 port; Uint8 *buf; int buflen; } NET_Datagram;
#define NET_SUCCESS 1
static inline bool NET_Init(void) { return true; }
static inline void NET_Quit(void) {}
static inline NET_Address *NET_RefAddress(NET_Address *a) { return a; }
static inline void NET_UnrefAddress(NET_Address *) {}
static inline const char *NET_GetAddressString(NET_Address *) { return ""; }
static inline NET_DatagramSocket *NET_CreateDatagramSocket(NET_Address *, Uint16, int) { return (NET_DatagramSocket *)1; }
static inline void NET_DestroyDatagramSocket(NET_DatagramSocket *) {}
static inline bool NET_SendDatagram(NET_DatagramSocket *, NET_Address *, Uint16, const void *, int) { return true; }
static inline bool NET_ReceiveDatagram(NET_DatagramSocket *, NET_Datagram **d) { *d = NULL; return false; }
static inline void NET_DestroyDatagram(NET_Datagram *) {}
static inline int NET_WaitUntilInputAvailable(void **, int, int) { return 0; }
static inline NET_Address *NET_ResolveHostname(const char *) { return NULL; }
static inline int NET_WaitUntilResolved(NET_Address *, int) { return 0; }
