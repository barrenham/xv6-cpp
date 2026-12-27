#include "kernel/core/support/types.h"
#include "kernel/core/support/param.h"
#include "kernel/io/fs_resources.h"
#include "kernel/io/block.h"
#include "kernel/io/kmodule.h"
#include "kernel/services/filesystem/boundary/abi/fcntl.h"
#include "user/runtime/user.h"
#include "kernel/services/filesystem/boundary/abi/userfs_protocol.h"
import xv.userfs.block;

namespace
{
char input[2051], output[2051];

void
check(bool okay, const char *message) {
  if (!okay)
  {
    printf("fsdiskboot: FAIL: %s\n", message);
    exit(1);
  }
}
} // namespace

static void partition_io(int disk, unsigned long name)
{
  using namespace xv::fsservice;
  unsigned long capacity = 0;
  check(ioctl(disk, BLKGETSIZE64, reinterpret_cast<unsigned long>(&capacity)) == 0 &&
            capacity == 1536,
        "partition capacity matches the three-sector range");
  StorageName parent{"/dev/vdb"};
  StorageName adjacent{"/dev/vdb1"};
  check(ioctl(4, NamedStorageIoctl, name) < 0 &&
            ioctl(4, NamedStorageIoctl, reinterpret_cast<unsigned long>(&parent)) < 0,
        "partition lease excludes itself and the whole disk");
  int other = ioctl(4, NamedStorageIoctl, reinterpret_cast<unsigned long>(&adjacent));
  check(other >= 0 && close(other) == 0, "disjoint partition can be leased concurrently");
  check(lseek(disk, -1, SEEK_END) == 1535 && write(disk, "XY", 2) == 1 &&
            write(disk, "Z", 1) < 0 && fsync(disk) == 0 &&
            lseek(disk, -1, SEEK_END) == 1535 && read(disk, output, 2) == 1 &&
            output[0] == 'X' && read(disk, output, 1) == 0,
        "odd-sized partition stops I/O at the final byte");
  check(close(disk) == 0, "release partition lease");
  int whole = ioctl(4, NamedStorageIoctl, reinterpret_cast<unsigned long>(&parent));
  check(whole >= 0 && write(whole, "Y", 1) < 0 && close(whole) == 0,
        "whole partitioned disk becomes available for reading");
  printf("fsdiskboot: PASS: partition bounds and lease isolation\n");
  for (;;)
    pause(1);
}

extern "C" int
main() {
  using namespace xv::fsservice;
  check(getpid() == 1, "bootstrap identity");
  StorageName partition{"/dev/vdb3"};
  auto partition_argument = reinterpret_cast<unsigned long>(&partition);
  int ranged_disk = ioctl(4, NamedStorageIoctl, partition_argument);
  if (ranged_disk >= 0)
    partition_io(ranged_disk, partition_argument);
  xv_kmod_info module{};
  check(kmod(XV_KMOD_INFO, reinterpret_cast<unsigned long>(&module), 0) == 0 &&
            module.bound_devices == 2,
        "root and data disk drivers loaded before userspace");
  check(ioctl(4, StorageIoctl, 0) < 0 && ioctl(4, StorageIoctl, 2) < 0,
        "root lease and invalid index");
  StorageName name{"/dev/vdb"};
  auto named_argument = reinterpret_cast<unsigned long>(&name);
  int disk = ioctl(4, NamedStorageIoctl, named_argument);
  check(disk >= 0 && ioctl(4, StorageIoctl, 1) < 0,
        "named and numeric capabilities share the optional disk lease");
  unsigned long size = 0;
  check(ioctl(disk, BLKGETSIZE64, reinterpret_cast<unsigned long>(&size)) == 0 &&
            size >= 4096,
        "data disk capacity");
  for (unsigned i = 0; i < sizeof(input); ++i)
  {
    input[i] = i * 13;
  }
  check(lseek(disk, 511, SEEK_SET) == 511 &&
            write(disk, input, sizeof(input)) == sizeof(input) && fsync(disk) == 0 &&
            lseek(disk, 511, SEEK_SET) == 511 &&
            read(disk, output, sizeof(output)) == sizeof(output) &&
            !memcmp(input, output, sizeof(input)),
        "unaligned data spanning cache blocks");
  {
    userfs::BlockIo io(disk);
    check(io.read(511, output, sizeof(output)) && !memcmp(input, output, sizeof(input)),
          "cached absolute block reads");
    constexpr char replacement[] = "overlap-cache";
    check(io.write(1020, replacement, sizeof(replacement)),
          "cached block boundary write");
    memmove(input + 1020 - 511, replacement, sizeof(replacement));
    check(io.read(511, output, sizeof(output)) && !memcmp(input, output, sizeof(input)),
          "write invalidates every overlapping cache line");
    for (unsigned block = 4; block < 52; ++block)
    {
      check(io.read(block * 1024, output, 1) && !output[0],
            "cache eviction reads correct backing blocks");
    }
    check(io.read(511, output, sizeof(output)) && !memcmp(input, output, sizeof(input)),
          "evicted block reload keeps persisted data");
    check(!io.write(size - 1, replacement, 2), "cached adapter preserves disk bounds");
  }
  check(lseek(disk, size - 1, SEEK_SET) == long(size - 1) &&
            write(disk, "XY", 2) == 1 && write(disk, "X", 1) < 0 &&
            read(disk, output, 1) == 0 && lseek(disk, 1, SEEK_END) < 0 &&
            lseek(disk, -long(size) - 1, SEEK_SET) < 0,
        "bounded disk IO and seeks");
  int alias = dup(disk);
  check(alias >= 0 && close(disk) == 0 && ioctl(4, StorageIoctl, 1) < 0,
        "dup retains the disk lease");
  int ready[2], release[2];
  check(pipe(ready) == 0 && pipe(release) == 0, "lease lifetime channels");
  int pid = fork();
  check(pid >= 0, "fork disk holder");
  if (!pid)
  {
    close(ready[0]);
    close(release[1]);
    check(seteuid(1000) == 0 && ioctl(4, StorageIoctl, 1) < 0 &&
              ioctl(4, ManagerIoctl, 0) < 0,
          "nonroot cannot acquire privileged capabilities");
    check(write(ready[1], "R", 1) == 1 && read(release[0], output, 1) == 1,
          "hold inherited disk until released");
    close(alias);
    exit(0);
  }
  close(ready[1]);
  close(release[0]);
  close(alias);
  check(read(ready[0], output, 1) == 1 && ioctl(4, StorageIoctl, 1) < 0,
        "child retains lease after parent close");
  check(write(release[1], "X", 1) == 1, "release child holder");
  int status;
  check(waitpid(pid, &status, 0) == pid && !status, "child close");
  close(ready[0]);
  close(release[1]);
  disk = ioctl(4, NamedStorageIoctl, named_argument);
  check(disk >= 0, "lease released after final inherited descriptor closes");
  close(disk);
  int descriptors[NOFILE], count = 0;
  while (count < NOFILE)
  {
    int fd = dup(0);
    if (fd < 0)
    {
      break;
    }
    descriptors[count++] = fd;
  }
  check(ioctl(4, StorageIoctl, 1) < 0,
        "descriptor exhaustion rejects disk acquisition");
  check(count > 0, "exhaustion fixture");
  close(descriptors[--count]);
  disk = ioctl(4, StorageIoctl, 1);
  check(disk >= 0, "failed fd installation does not leak disk lease");
  close(disk);
  while (count)
  {
    close(descriptors[--count]);
  }
  printf("fsdiskboot: PASS: optional disk IO, exclusivity, inheritance and cleanup\n");
  for (;;)
  {
    pause(1);
  }
}
