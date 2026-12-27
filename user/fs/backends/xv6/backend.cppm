module;
#include "kernel/core/support/types.h"
#include "kernel/services/filesystem/boundary/abi/userfs_protocol.h"
#include "user/fs/backends/xv6/volume.h"
export module xv.userfs.xv6;
export import xv.userfs;

export namespace userfs
{
class Xv6Backend final : public Backend
{
public:
  unsigned cache_flags() const override { return xv::userfs::CacheMetadata; }
  explicit Xv6Backend(xv6::Io &io) : volume_(io) {}
  ~Xv6Backend();
  bool initialize();

  unsigned
  max_transfer() const override {
    return 3072;
  }
  xv6::Error error() const { return volume_.error(); }
  Attributes root() override;
  int lookup(unsigned, const char *, Attributes &) override;
  int getattr(unsigned, Attributes &) override;
  int readdir(unsigned, unsigned long, Entry &) override;
  int read(unsigned, unsigned long, void *, unsigned) override;
  int write(unsigned, unsigned long, const void *, unsigned) override;
  int create(unsigned, const char *, const Attributes &, Attributes &) override;
  int resize(unsigned, unsigned) override;
  int setattr(unsigned, const Attributes &) override;
  int link(unsigned, const char *, unsigned) override;
  int unlink(unsigned, const char *, Attributes &) override;
  int rename(unsigned, const char *, unsigned, const char *) override;
  int sync(unsigned) override;
  void forget(unsigned) override;
  bool maintenance_pending() const override { return cleanup_retry_; }
  unsigned maintenance_delay_ms() const override { return cleanup_retry_ ? 10 : 0; }
  bool maintain() override { return collect(); }
private:
  struct State { unsigned parent = 0; bool borrowed = false, orphan = false; };
  static Attributes attributes(const xv6::Inode &);
  bool borrow(const xv6::Inode &);
  bool retained(unsigned) const;
  bool collect();
  xv6::Volume volume_;
  State *state_ = nullptr;
  bool failed_ = false;
  bool cleanup_retry_ = false;
};
} // namespace userfs
