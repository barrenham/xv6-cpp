module;
#include "kernel/io/filesystem_types.h"
export module xv.fs:mapping;
import :filesystem;
import xv.vm_types;

export namespace xv::fs
{
// Safe from allocation slow paths: only unleased, clean file frames; no RPC.
unsigned reclaim_file_pages(unsigned target);
unsigned long cached_file_pages();
unsigned reclaim_mapped_file_pages(unsigned target);
unsigned reclaim_file_pages_slow(unsigned target);
void start_file_cache_reclaimer();
void file_cache_reclaimer();

struct FileCacheInfo
{
  unsigned long pages, pending, idle_evictions, mapped_evictions, target;
};

FileCacheInfo file_cache_info();
// A lease on inode-backed physical pages. Call release outside process/spin locks:
// the last lease can write dirty data and release the backend inode reference.
extern "C++"
{
class FileMapping final
{
public:

  static FileMapping *create(Inode *, unsigned long offset, unsigned pages, int &error);
  FileMapping *retain();
  void release();
  xv::memory::MappingBacking *backing();
  int enable_write();
  int synchronize();
  bool page_available(unsigned page) const;
  unsigned long length() const;
  void *page(unsigned index);
  void *load_page(unsigned index, int &error);
  void *pin_page(unsigned index, int &error);
  void *resident_page(unsigned index) const;

  unsigned
  count() const {
    return pages_;
  }

private:

  friend struct MappedPages;
  void *load_page_impl(unsigned index, int &error, bool pin);
  FileMapping *next_ = nullptr;
  Inode *node_ = nullptr;
  unsigned long offset_ = 0;
  unsigned pages_ = 0, references_ = 1;
  bool writing_ = false;
  struct Residents;
  Residents *residents_ = nullptr;
  void **resident_slot(unsigned index) const;
};
}

} // namespace xv::fs
