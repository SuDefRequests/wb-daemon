// Plugin registry: one line per device family.  See src/plugin.h.
#include "plugin.h"

namespace {

const Plugin kPlugins[] = {
    { "zebronics", PollZebronics },
    { "sony_pulse3d", PollSonyPulse3d },
    { "glorious_model_i2", PollGloriousModelI2 },
    { "hecate_g5", PollHecateG5 },
    { "fnatic", PollFnatic },
    { "ajazz_aj200p", PollAjazzAj200p },
    { "ichip_keyboard", PollIChipKeyboard },
    { "hub_5565", PollHub5565Headsets },
    { "ml903_nearlink", PollMl903Nearlink },
};

}  // namespace

const Plugin *Plugins() { return kPlugins; }
std::size_t PluginCount() { return sizeof(kPlugins) / sizeof(kPlugins[0]); }
