module;
#include "kernel/io/filesystem_types.h"

export module xv.fs:descriptor_table;

export import :file;

export namespace xv::fs
{
// Shared descriptor/cwd containers synchronize reference acquisition and replacement.
class DescriptorTable final
{
public:

  constexpr DescriptorTable() = default;
  DescriptorTable(const DescriptorTable &) = delete;
  DescriptorTable &operator=(const DescriptorTable &) = delete;
  xv::fs::File *get(int descriptor) const;
  // Returns an owned reference, acquired while the table entry is protected.
  xv::fs::File *retain(int descriptor) const;
  // Takes the reference only on success; failure leaves it with the caller.
  int install(xv::fs::File *owned, unsigned flags = 0, int minimum = 0,
              unsigned long *generation = nullptr);
  int flags(int descriptor) const;
  int flags(int descriptor, unsigned value);
  void close_on_exec();
  // Removes and transfers the table's reference; invalid descriptors return null.
  xv::fs::File *take(int descriptor, unsigned long generation = 0);
  bool close(int descriptor, unsigned long generation = 0);
  int duplicate(int descriptor);
  void close_all();
  bool inherit_from(const DescriptorTable &parent);
  unsigned inspect(DescriptorVisitor visitor, void *context) const;

private:

  struct DuplicateFlow;

  static constexpr unsigned SlotsPerBlock = 16;
  struct Entry
  {
    File *file = nullptr;
    unsigned long generation = 0;
    unsigned flags = 0;
  };
  struct Block
  {
    Block *next = nullptr;
    unsigned base = 0;
    Entry entries[SlotsPerBlock]{};
    unsigned used = 0;
  };

  static Block *allocate_block();
  static void free_block(Block *block);
  static void release_entries(Block &block);
  Block **find_block_link(unsigned base);
  Entry *find_entry(int descriptor);
  const Entry *find_entry(int descriptor) const;

  mutable xv::sync::SpinLock lock_;
  Block first_;
  unsigned long next_generation_ = 0;
};

class WorkingDirectory final
{
public:

  constexpr WorkingDirectory() = default;
  WorkingDirectory(const WorkingDirectory &) = delete;
  WorkingDirectory &operator=(const WorkingDirectory &) = delete;

  // Diagnostic borrow only; concurrent callers must use duplicate().
  xv::fs::Inode *get() const
  {
    return directory_;
  }

  xv::fs::Inode *duplicate() const;
  // Takes one reference and drops the old one; this operation may sleep.
  void replace(xv::fs::Inode *owned);
  void clear();
  void inherit_from(const WorkingDirectory &parent);

private:

  mutable xv::sync::SpinLock lock_;
  xv::fs::Inode *directory_ = nullptr;
};
} // namespace xv::fs
