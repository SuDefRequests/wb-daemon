#pragma once
#include <string>
#include <vector>

#include "devices.h"

// Enumerates HID collections, runs every plugin and returns the deduplicated
// device list.  Blocking; the daemon caches the result.
std::vector<DeviceStatus> PollDevices();

// Serialises a device list as JSON for the CLI's --json output.
std::string DevicesToJson(const std::vector<DeviceStatus> &list);
