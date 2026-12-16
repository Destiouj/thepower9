/* Shared Aura AuNet accessors for The Power 9 (Mac OS 9). */
#ifndef PWR9_MAC9_NET_H
#define PWR9_MAC9_NET_H

#include "net/net.h"

AuNet *mac9_get_net(void);
void mac9_net_pump(void);

#endif
