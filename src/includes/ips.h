#ifndef IPS_H
#define IPS_H

#define _GNU_SOURCE         /* To get defns of NI_MAXSERV and NI_MAXHOST */

#include <ifaddrs.h>

#define LOOPBACK "lo"

typedef struct {
    char interface_name[512];
    char ip[512];
    char netmask[512];
    char tx[512];
    char rx[512];
} NetworkInfo;

NetworkInfo get_network_interfaces_info(void);

char *get_names(struct ifaddrs *ifaddr);
char *get_ips(struct ifaddrs *ifaddr);
char *get_netmask(struct ifaddrs *ifaddr);
char *get_tx(struct ifaddrs *ifaddr);
char *get_rx(struct ifaddrs *ifaddr);

#endif