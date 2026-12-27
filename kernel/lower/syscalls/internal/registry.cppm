module;
#include "kernel/lower/syscalls/boundary/boot_plugin.h"

export module xv.syscall.registry;

export namespace xv::syscall
{
struct Binding
{
  Handler handler = nullptr;
  unsigned flags = 0;
};

void load_boot_plugins();
Binding lookup(unsigned number);
bool publish_extension(unsigned number, Handler handler);
void withdraw_extension(unsigned number);
}
