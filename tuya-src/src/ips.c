#include "ips.h"    
#include <stdio.h>
#include <unistd.h>
#include <stdlib.h>
#include <string.h>
#include <arpa/inet.h>
#include <netdb.h>
#include <linux/if_link.h>
#include <syslog.h>
#include <errno.h>


char *get_names(struct ifaddrs *ifaddr)
{
    char *seen_names[32];
    int name_count = 0;
    char *names = malloc(1024);

    if (names == NULL) {
        return NULL;
    }

    names[0] = '\0';

    for (struct ifaddrs *ifa = ifaddr; ifa != NULL; ifa = ifa->ifa_next){
        if (ifa->ifa_addr == NULL) continue;
        if (strcmp(ifa->ifa_name, LOOPBACK) == 0) continue;
        
        int found = 0;

        for(int i = 0; i < name_count; i++){
            if (strcmp(ifa->ifa_name, seen_names[i]) == 0) {
                found = 1;
                break;
            }
        }
        
        if (found == 0){
            seen_names[name_count] = ifa->ifa_name;
            name_count++;
            strcat(names, ifa->ifa_name);
            strcat(names, "\n");
        }
    }
    return names;
}

char *get_ips(struct ifaddrs *ifaddr)
{
    char host[NI_MAXHOST];
    char *ips = malloc(1024);
    char line[2048];

    if (ips == NULL) {
        return NULL;
    }

    ips[0] = '\0';

    for (struct ifaddrs *ifa = ifaddr; ifa != NULL; ifa = ifa->ifa_next){
        if (ifa->ifa_addr == NULL) continue;
        if (strcmp(ifa->ifa_name, LOOPBACK) == 0) continue;

        if (ifa->ifa_addr->sa_family != AF_INET) continue;
        getnameinfo(ifa->ifa_addr, sizeof(struct sockaddr_in), host, NI_MAXHOST, NULL, 0, NI_NUMERICHOST);

        snprintf(line, sizeof(line), "%s : %s\n", ifa->ifa_name, host);
        strcat(ips, line);
    }
    return ips;
}

char *get_netmask(struct ifaddrs *ifaddr)
{
    char host[NI_MAXHOST];
    char *netmasks = malloc(1024);
    char line[2048];

    if (netmasks == NULL) {
        return NULL;
    }

    netmasks[0] = '\0';

    for (struct ifaddrs *ifa = ifaddr; ifa != NULL; ifa = ifa->ifa_next){
        if (ifa->ifa_addr == NULL) continue;
        if (strcmp(ifa->ifa_name, LOOPBACK) == 0) continue;

        if (ifa->ifa_addr->sa_family != AF_INET) continue;
        getnameinfo(ifa->ifa_netmask, sizeof(struct sockaddr_in), host, NI_MAXHOST, NULL, 0, NI_NUMERICHOST);

        snprintf(line, sizeof(line), "%s : %s\n", ifa->ifa_name, host);
        strcat(netmasks, line);
    }
    return netmasks;
}

char *get_tx(struct ifaddrs *ifaddr)
{   
    char *txs = malloc(1024);
    char line[512];

    if (txs == NULL) {
        return NULL;
    }

    txs[0] = '\0';


    for (struct ifaddrs *ifa = ifaddr; ifa != NULL; ifa = ifa->ifa_next){
        if (ifa->ifa_addr == NULL) continue;
        if (strcmp(ifa->ifa_name, LOOPBACK) == 0) continue;

        if (ifa->ifa_addr->sa_family == AF_PACKET && ifa->ifa_data != NULL) {
            struct rtnl_link_stats *stats = ifa->ifa_data;

            snprintf(line, sizeof(line), "%s tx_packets = %u; tx_bytes = %u;\n",
                    ifa->ifa_name,
                    stats->tx_packets,
                    stats->tx_bytes);
            strcat(txs, line);
        }
    }
    return txs;
}

char *get_rx(struct ifaddrs *ifaddr)
{   
    char *rxs = malloc(1024);
    char line[512];

    if (rxs == NULL) {
        return NULL;
    }

    rxs[0] = '\0';

    for (struct ifaddrs *ifa = ifaddr; ifa != NULL; ifa = ifa->ifa_next){
        if (ifa->ifa_addr == NULL) continue;
        if (strcmp(ifa->ifa_name, LOOPBACK) == 0) continue;

        if (ifa->ifa_addr->sa_family == AF_PACKET && ifa->ifa_data != NULL) {
            struct rtnl_link_stats *stats = ifa->ifa_data;

            snprintf(line, sizeof(line), "%s rx_packets = %u; rx_bytes = %u;\n",
                    ifa->ifa_name,
                    stats->rx_packets,
                    stats->rx_bytes);
            strcat(rxs, line);
        }
    }
    return rxs;
}

NetworkInfo get_network_interfaces_info(void)
{
    struct ifaddrs *ifaddr;
    NetworkInfo info = {0};

    if (getifaddrs(&ifaddr) == -1) {
        syslog(LOG_ERR, "getifaddrs failed: %s", strerror(errno));
        return info;
    }

    char *tmp;

    tmp = get_names(ifaddr);
    if (tmp == NULL) {
        freeifaddrs(ifaddr);
        return info;
    }
    strncpy(info.interface_name, tmp, sizeof(info.interface_name) - 1);
    info.interface_name[sizeof(info.interface_name) - 1] = '\0';
    free(tmp);

    tmp = get_ips(ifaddr);
    if (tmp == NULL) {
        freeifaddrs(ifaddr);
        return info;
    }
    strncpy(info.ip, tmp, sizeof(info.ip) - 1);
    info.ip[sizeof(info.ip) - 1] = '\0';
    free(tmp);

    tmp = get_netmask(ifaddr);
    if (tmp == NULL) {
        freeifaddrs(ifaddr);
        return info;
    }
    strncpy(info.netmask, tmp, sizeof(info.netmask) - 1);
    info.netmask[sizeof(info.netmask) - 1] = '\0';
    free(tmp);

    tmp = get_tx(ifaddr);
    if (tmp == NULL) {
        freeifaddrs(ifaddr);
        return info;
    }
    strncpy(info.tx, tmp, sizeof(info.tx) - 1);
    info.tx[sizeof(info.tx) - 1] = '\0';
    free(tmp);

    tmp = get_rx(ifaddr);
    if (tmp == NULL) {
        freeifaddrs(ifaddr);
        return info;
    }
    strncpy(info.rx, tmp, sizeof(info.rx) - 1);
    info.rx[sizeof(info.rx) - 1] = '\0';
    free(tmp);

    freeifaddrs(ifaddr);

    return info;
}