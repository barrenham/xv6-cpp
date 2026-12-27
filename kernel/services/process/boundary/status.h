#pragma once

namespace xv::process_abi
{
struct ProcessInfo
{
  int pid = 0, parent = 0, group = 0, session = 0;
  unsigned uid = 0, effective_uid = 0, gid = 0, effective_gid = 0;
  unsigned long bytes = 0;
  char state = 0;
  char name[16]{};
};

struct ThreadInfo
{
  int tid = 0, pid = 0, parent = 0;
  unsigned long ticks = 0, bytes = 0;
  char state = 0, name[16]{};
};

struct CredentialState
{
  unsigned uid = 0, effective_uid = 0, saved_uid = 0;
  unsigned gid = 0, effective_gid = 0, saved_gid = 0;
  unsigned groups[16]{};
  unsigned group_count = 0;
  unsigned mask = 0022;
};

enum class ExecField { CommandLine, Environment, Executable };
} // namespace xv::process_abi

namespace xv::stats
{
struct Cpu
{
  unsigned long user = 0, system = 0, idle = 0, interrupts = 0;
};

struct System
{
  unsigned long switches = 0, processes = 0;
};
} // namespace xv::stats
