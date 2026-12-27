#include "kernel/io/posix_errno.h"
#include "kernel/io/sandbox.h"
#include "kernel/lower/syscalls/boundary/syscall.h"
#include "user/include/pthread.h"
#include "user/runtime/user.h"

namespace
{
using namespace xv::sandbox_abi;
constexpr char Directory[] = "/tmp/sandbox-dir";
unsigned long inherited;

void check(bool okay, const char *message)
{
  if (!okay)
  {
    fprintf(2, "sandboxtest: FAIL: %s\n", message);
    exit(1);
  }
}

Info current()
{
  Info info;
  check(sandboxctl(Get, &info) == 0, "read sandbox");
  return info;
}

long call(unsigned number, unsigned long argument = 0)
{
  return sysexcall(number, argument, 0, 0, 0, 0, 0);
}

void check_denials(unsigned long id)
{
  const auto info = current();
  check(info.id == id && info.denied.contains(SYS_mkdir), "expected sandbox and rules");
  check(call(SYS_mkdir, reinterpret_cast<unsigned long>(Directory)) == -EPERM,
        "filesystem call denied before creating directory");
  check(call(xv::sysext::First) == -EPERM, "extension dispatch goes through sandbox");
  check(call(SYS_getpid) > 0, "unrestricted syscall still works");
}

void *worker(void *)
{
  check_denials(inherited);
  Denials more;
  more.add(SYS_uptime);
  check(sandboxctl(Restrict, &more) == 0, "thread can restrict its process");
  return nullptr;
}
}

extern "C" int main(int argc, char **argv)
{
  if (argc == 2 && !strcmp(argv[1], "exec"))
  {
    const auto info = current();
    check(info.id != Base && info.denied.contains(SYS_uptime), "exec preserves current sandbox");
    check_denials(info.id);
    check(call(SYS_uptime) == -EPERM, "thread restriction survives exec");
    printf("sandboxtest: OK\n");
    return 0;
  }

  check(current().id == Base, "default sandbox");
  check(call(xv::sysext::First) == -ENOSYS, "base preserves missing extension result");
  const int extension = sysexctl(xv::sysext::Bind, xv::sysext::First, xv::sysext::Version);
  check(extension >= 0, "register extension before checking denial");
  check(sandboxctl(Restrict, reinterpret_cast<void *>(~0UL)) == -EFAULT &&
        current().id == Base, "faulting rule input preserves membership");
  Denials denied;
  denied.add(SYS_mkdir);
  denied.add(xv::sysext::First);
  check(sandboxctl(Restrict, &denied) == 0, "enter restricted sandbox");
  inherited = current().id;
  check(inherited != Base, "sandbox ID allocated");
  check_denials(inherited);

  const int child = fork();
  check(child >= 0, "fork");
  if (child == 0)
  {
    check_denials(inherited);
    Denials more;
    more.add(SYS_getpid);
    check(sandboxctl(Restrict, &more) == 0, "child can tighten sandbox");
    check(current().id != inherited && call(SYS_getpid) == -EPERM &&
          call(SYS_mkdir, reinterpret_cast<unsigned long>(Directory)) == -EPERM,
          "tightening keeps inherited denials");
    return 0;
  }
  int status = -1;
  check(wait(&status) == child && status == 0, "restricted child exited");
  check_denials(inherited);
  check(access(Directory, 0) < 0, "denied call left no directory");

  pthread_t thread;
  check(!pthread_create(&thread, nullptr, worker, nullptr) && !pthread_join(thread, nullptr),
        "thread shares sandbox membership");
  const auto tightened = current().id;
  check(tightened != inherited && call(SYS_uptime) == -EPERM, "thread restriction visible to main");
  Denials empty;
  check(sandboxctl(Restrict, &empty) == 0 && current().id == tightened &&
        call(SYS_uptime) == -EPERM, "no widening or unnecessary sandbox ID change");
  check(sysexctl(xv::sysext::Unbind, xv::sysext::First, xv::sysext::Version) == 0 &&
        close(extension) == 0, "release test extension");

  char program[] = "/usr/tests/sandboxtest";
  char mode[] = "exec";
  char *arguments[] = {program, mode, nullptr};
  exec(program, arguments);
  check(false, "exec sandbox test");
  return 1;
}
