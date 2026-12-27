module xv.process:manager.groups.kernel_platform;
import xv.memory_routes;
import :manager.groups.platform;
import xv.print;

namespace xv::process::detail
{
void *allocate_group_object(unsigned long bytes, unsigned long alignment)
{
  return xv::routes::memory_allocate_object.send(bytes, alignment);
}

void free_group_object(void *page)
{
  if (!xv::routes::memory_free_object.send(page)) xv::print::panic("groups: invalid slab object");
}

[[noreturn]] void group_fail(const char *message)
{
  xv::print::panic(message);
}
} // namespace xv::process::detail
