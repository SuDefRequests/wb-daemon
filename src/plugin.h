#pragma once
// Plugin interface.
//
// Every device family is one file in src/plugins/ implementing
//     void PollBrand(PollContext& ctx);
// exactly like the Wireless-Device-Battery-Monitor drivers, so a driver can be
// ported by copying the file and adding one line to src/plugins/registry.cpp.
#include <cstddef>

#include "plugins/drivers.h"  // PollContext and the per-driver declarations

struct Plugin {
    const char *name;
    void (*poll)(PollContext &ctx);
};

// Registry (src/plugins/registry.cpp).
const Plugin *Plugins();
std::size_t PluginCount();
