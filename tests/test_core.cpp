// Unit tests for the daemon core (no hardware needed).
#include <cassert>
#include <cstdio>
#include <string>

#include "core.h"
#include "plugin.h"

int main() {
    assert(DevicesToJson({}) == "[]");

    DeviceStatus a;
    a.key = L"zebronics:3554:FC0A";
    a.name = L"Zebronics wireless mouse";
    a.via = L"2.4 GHz receiver";
    a.percent = 100;
    a.charging = false;

    DeviceStatus b;
    b.key = L"x";
    b.name = L"quote\" and backslash\\";
    b.via = L"Bluetooth";
    b.percent = -1;
    b.charging = true;

    std::string j = DevicesToJson({a, b});

    assert(j.front() == '[' && j.back() == ']');
    assert(j.find("\"percent\":100") != std::string::npos);
    assert(j.find("\"percent\":-1") != std::string::npos);
    assert(j.find("\\\"") != std::string::npos);  // quote escaped
    assert(j.find("\\\\") != std::string::npos);  // backslash escaped
    assert(j.find("\"charging\":true") != std::string::npos);
    assert(j.find("\"charging\":false") != std::string::npos);

    assert(PluginCount() > 0);

    std::printf("core tests passed\n");
    return 0;
}
