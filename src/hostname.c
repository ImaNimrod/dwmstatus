#ifdef ENABLE_HOSTNAME

#include <err.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

#include "hostname.h"

bool hostname_read(char** ret) {
    char* hostname = malloc(HOST_NAME_MAX + 1);
    if (!hostname) {
        warnx("malloc");
        return false;
    }

    if (gethostname(hostname, HOST_NAME_MAX) != 0) {
        snprintf(hostname, HOST_NAME_MAX, "unknown");
    } else {
        hostname[HOST_NAME_MAX] = '\0';
    }

    *ret = hostname;
    return true;
}

#endif /* ENABLE_HOSTNAME */
