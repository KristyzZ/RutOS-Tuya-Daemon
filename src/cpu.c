#include <stdio.h>
#include <unistd.h>
#include <errno.h>
#include <string.h>
#include <syslog.h>
#include "cpu.h"

typedef struct {
    unsigned long long user, nice, system, idle, iowait, irq, softirq, steal;
} CPU_TIME;

int read_cpu(CPU_TIME *c)
{
    FILE *f = fopen("/proc/stat", "r");
    if (!f) {
        syslog(LOG_ERR, "Failed to open /proc/stat: %s", strerror(errno));
        return -1;
    }

    int ok = fscanf(f, "cpu %llu %llu %llu %llu %llu %llu %llu %llu",
        &c->user, &c->nice, &c->system, &c->idle,
        &c->iowait, &c->irq, &c->softirq, &c->steal);

    if (ok != 8) {
        syslog(LOG_ERR, "Unexpected /proc/stat format (fscanf returned %d)", ok);
    }

    fclose(f);
    return ok == 8 ? 0 : -1;
}

unsigned long long total_cpu(CPU_TIME c)
{
    return c.user + c.nice + c.system + c.idle +
        c.iowait + c.irq + c.softirq + c.steal;
}

unsigned long long idle_cpu(CPU_TIME c)
{
    return c.idle + c.iowait;
}

int cpu_usage()
{
    CPU_TIME new, old;

    if (read_cpu(&old) !=0) return -1;
    sleep(1);
    if (read_cpu(&new) !=0) return -1;

    unsigned long long delta_total = total_cpu(new) - total_cpu(old);
    unsigned long long delta_idle = idle_cpu(new) - idle_cpu(old);

    if (delta_total == 0) return 0; //0% usage
    return 100.0 * (delta_total - delta_idle) / delta_total;
}