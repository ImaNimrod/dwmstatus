#ifdef ENABLE_BATTERY

#include <err.h>
#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>

#include "battery.h"

bool battery_percentage(const char* battery_name, int* ret) {
    char path[PATH_MAX];
    snprintf(path, sizeof(path), "/sys/class/power_supply/%s/capacity", battery_name);

    FILE* fp = fopen(path, "r");
    if (!fp) {
        warn("%s", path);
        return false;
    }

    char buffer[16];
    bool success = false;

    if (fgets(buffer, sizeof(buffer), fp)) {
        char* end_ptr;

        errno = 0;

        long value = strtol(buffer, &end_ptr, 10);
        if (end_ptr != buffer && errno == 0 && value >= 0 && value <= 100) {
            *ret = (int) value;
            success = true;
        }
    } else {
        warn("fgets(%s)", path);
    }

    fclose(fp);
    return success;
}

#endif /* ENABLE_BATTERY */
