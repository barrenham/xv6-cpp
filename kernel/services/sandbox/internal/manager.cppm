module;
#include "kernel/io/sandbox.h"
#include "kernel/services/sandbox/boundary/operation.h"

module xv.sandbox:manager;
import xv.sync;

namespace xv::sandbox
{
class Manager final
{
public:
  void initialize();
  bool attach(int pid, int parent);
  void detach(int pid);
  bool authorize(int pid, sandbox_abi::Operation operation, unsigned long number);
  int inspect(int pid, sandbox_abi::Info &result);
  int restrict(int pid, const sandbox_abi::Denials &rules);

private:
  struct Profile
  {
    sandbox_abi::Info info;
    unsigned long members = 0;
  };

  struct Member
  {
    int pid;
    Profile *profile;
    Member *next;
  };

  static constexpr unsigned BucketCount = 256;
  Member *&bucket(int pid);
  Member *find(int pid);
  Profile *drop(Profile &profile);

  xv::sync::SpinLock lock_;
  Member *buckets_[BucketCount]{};
  Profile base_{};
  unsigned long next_id_ = 1;
};
}
