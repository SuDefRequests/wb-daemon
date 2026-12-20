#include "core.h"

#include <algorithm>

#include "hid.h"
#include "plugin.h"

std::vector<DeviceStatus> PollDevices() {
    PollContext ctx;
    ctx.colls = EnumHid();

    for (std::size_t i = 0; i < PluginCount(); i++) {
        Plugins()[i].poll(ctx);
    }

    // Deduplicate by key: several plugins may share a receiver.
    std::vector<DeviceStatus> out;
    for (auto &d : ctx.out) {
        bool dup = false;
        for (auto &o : out) dup = dup || o.key == d.key;
        if (!dup) out.push_back(d);
    }
    return out;
}

namespace {

std::string Escape(const std::wstring &s) {
    std::string u = WideToUtf8(s), o;
    for (char c : u) {
        if (c == '"' || c == '\\') o += '\\';
        o += c;
    }
    return o;
}

}  // namespace

std::string DevicesToJson(const std::vector<DeviceStatus> &list) {
    std::string j = "[";
    for (std::size_t i = 0; i < list.size(); i++) {
        const DeviceStatus &d = list[i];
        if (i) j += ",";
        j += "{\"key\":\"" + Escape(d.key) + "\",\"name\":\"" + Escape(d.name) +
             "\",\"via\":\"" + Escape(d.via) + "\",\"percent\":" + std::to_string(d.percent) +
             ",\"charging\":" + (d.charging ? "true" : "false") + "}";
    }
    return j + "]";
}
