// wb - command line frontend for wb-daemon.
//
//   wb           table of devices
//   wb --json    machine readable output (for status bars and scripts)
#include <cstdio>
#include <cstring>

#include "wb.h"

namespace {

void PrintJson(const wb_device_t *devs, int n) {
    std::printf("[");
    for (int i = 0; i < n; i++) {
        if (i) std::printf(",");
        std::printf("{\"name\":\"%s\",\"via\":\"%s\",\"percent\":%d,\"charging\":%s}",
                    devs[i].name, devs[i].via, devs[i].percent,
                    devs[i].charging ? "true" : "false");
    }
    std::printf("]\n");
}

}  // namespace

int main(int argc, char **argv) {
    bool json = false;
    for (int i = 1; i < argc; i++) {
        if (std::strcmp(argv[i], "--json") == 0) json = true;
        else if (std::strcmp(argv[i], "--help") == 0 || std::strcmp(argv[i], "-h") == 0) {
            std::printf("usage: wb [--json]\n");
            return 0;
        }
    }

    int n = 0;
    wb_device_t *devs = wb_list(&n);
    if (devs == nullptr) {
        std::fprintf(stderr, "wb: wb-daemon is not running (start it with: systemctl --user start wb-daemon)\n");
        return 1;
    }

    if (json) {
        PrintJson(devs, n);
    } else if (n == 0) {
        std::printf("No devices with battery info found.\n");
    } else {
        for (int i = 0; i < n; i++) {
            std::printf("%-32s %3d%%  %s%s\n", devs[i].name, devs[i].percent, devs[i].via,
                        devs[i].charging ? "  (charging)" : "");
        }
    }

    wb_free(devs, n);
    return 0;
}
