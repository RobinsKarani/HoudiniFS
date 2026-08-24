#include "server.h"
#include "registry.h"
#include <stdio.h>
#include <unistd.h>

void *reaper_thread(void *arg) {
    (void)arg;
    while (1) {
        /* Sweep every 1 second for responsive TTL expiration */
        sleep(1);
        registry_sweep_and_purge();
    }
    return NULL;
}
