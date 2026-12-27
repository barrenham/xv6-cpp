module;
#include "kernel/io/filesystem_types.h"
#include "kernel/core/support/placement_new.hpp"

module xv.fs;
import :process_files;
import :descriptor_platform;
import xv.memory_routes;

namespace xv::fs
{
extern "C++"
{
class ProcessFiles
{
public:
  DescriptorTable descriptors;
  WorkingDirectory directory;
};

class FilePins
{
public:
  FilePins *next = nullptr;
  unsigned count = 0;
  // Keep a normal syscall's pins in a small slab allocation. A caller with
  // more pins extends the same list rather than imposing a descriptor limit.
  File *files[12]{};
};
}

namespace
{
template <class Object>
Object *allocate()
{
  auto *storage = xv::routes::memory_allocate_object.send(sizeof(Object), alignof(Object));
  return storage ? new (storage) Object{} : nullptr;
}

template <class Object>
void free(Object *object)
{
  object->~Object();
  xv::routes::memory_free_object.send(object);
}
}

ProcessFiles *create_process_files()
{
  return allocate<ProcessFiles>();
}

void destroy_process_files(ProcessFiles *context)
{
  // Exit closes the live objects before reap. An unpublished context is empty.
  if (context)
    free(context);
}

bool inherit_process_files(ProcessFiles &child, const ProcessFiles &parent)
{
  if (!child.descriptors.inherit_from(parent.descriptors))
    return false;
  child.directory.inherit_from(parent.directory);
  return true;
}

void close_process_files(ProcessFiles &context)
{
  context.descriptors.close_all();
  context.directory.clear();
}

void close_exec_files(ProcessFiles &context) { context.descriptors.close_on_exec(); }

int inspect_process_files(const ProcessFiles &context, DescriptorVisitor visitor, void *output)
{
  const auto count = context.descriptors.inspect(visitor, output);
  return count <= __INT_MAX__ ? int(count) : -1;
}

FilePins *create_fd_pins()
{
  return allocate<FilePins>();
}

void destroy_fd_pins(FilePins *pins)
{
  if (!pins)
    return;
  if (pins->count || pins->next)
    detail::resource_fail("reap: active file pins");
  free(pins);
}

File *pin_fd(ProcessFiles &context, FilePins &pins, int descriptor)
{
  auto *file = context.descriptors.retain(descriptor);
  if (!file)
    return nullptr;

  for (auto *batch = &pins; batch; batch = batch->next)
  {
    for (unsigned i = 0; i < batch->count; ++i)
    {
      if (batch->files[i] == file)
      {
        files().release(file);
        return file;
      }
    }
  }

  constexpr auto capacity = sizeof(pins.files) / sizeof(pins.files[0]);
  auto *batch = &pins;
  if (pins.count == capacity)
  {
    if (!pins.next || pins.next->count == capacity)
    {
      auto *extra = allocate<FilePins>();
      if (!extra)
      {
        files().release(file);
        return nullptr;
      }
      extra->next = pins.next;
      pins.next = extra;
    }
    batch = pins.next;
  }
  batch->files[batch->count++] = file;
  return file;
}

void clear_fd_pins(FilePins &pins)
{
  while (pins.count)
    files().release(pins.files[--pins.count]);
  while (auto *batch = pins.next)
  {
    pins.next = batch->next;
    for (unsigned i = batch->count; i > 0; --i)
      files().release(batch->files[i - 1]);
    free(batch);
  }
}

File *retain_fd(const ProcessFiles &context, int descriptor)
{
  return context.descriptors.retain(descriptor);
}

int install_fd(ProcessFiles &context, File *file, unsigned flags, int minimum,
               unsigned long *generation)
{
  return context.descriptors.install(file, flags, minimum, generation);
}

File *take_fd(ProcessFiles &context, int descriptor, unsigned long generation)
{
  return context.descriptors.take(descriptor, generation);
}

bool close_fd(ProcessFiles &context, int descriptor, unsigned long generation)
{
  return context.descriptors.close(descriptor, generation);
}

int duplicate_fd(ProcessFiles &context, int descriptor)
{
  return context.descriptors.duplicate(descriptor);
}

int get_fd_flags(const ProcessFiles &context, int descriptor)
{
  return context.descriptors.flags(descriptor);
}

int set_fd_flags(ProcessFiles &context, int descriptor, unsigned value)
{
  return context.descriptors.flags(descriptor, value);
}

Inode *retain_working_directory(const ProcessFiles &context)
{
  return context.directory.duplicate();
}

void set_working_directory(ProcessFiles &context, Inode *node)
{
  context.directory.replace(node);
}
}
