#pragma once

namespace xv::process
{
struct SystemCallArguments
{
  unsigned long number;
  unsigned long values[6];
};

struct UserReturnContext
{
  unsigned long kernel_page_table;
  unsigned long kernel_stack_top;
  unsigned long trap_entry;
  unsigned long hart;
};
}
