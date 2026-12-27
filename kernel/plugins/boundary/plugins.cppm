module;
#include "kernel/io/plugins.h"
export module xv.plugins;

export namespace xv::plugins
{
using ::xv::plugins::Operation;

void initialize();
Handle add(const char *type, const char *name, unsigned version, Phase phase);
Operation begin(Handle plugin, const Handle *requirements = nullptr, unsigned count = 0);
bool complete(Operation operation, bool success);
bool deactivate(Handle plugin);
bool remove(Handle plugin);
bool ready(Handle plugin);
bool info(unsigned ordinal, Info &out);
bool event_after(unsigned long after, Event &out);
} // namespace xv::plugins
