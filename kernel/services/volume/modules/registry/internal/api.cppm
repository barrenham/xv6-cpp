module;
#include "kernel/io/driver_types.h"
#include "kernel/io/volume.h"

export module xv.volume:registry;

export namespace xv::volume
{
void wire_routes();
void initialize();
bool publish_disk(const char *name, unsigned major, unsigned minor, xv::drivers::BlockDevice &device);
bool enumerate(unsigned index, Info &result);
bool lookup_device(unsigned major, unsigned minor, Info &result);
int acquire(const char *source, Lease &result);
void release(unsigned lease);
bool transfer(unsigned lease, bool writing, unsigned long sector, void *data, unsigned bytes);
bool read_raw(unsigned volume, unsigned long sector, void *data, unsigned bytes);
bool flush(unsigned id, bool leased);
} // namespace xv::volume
