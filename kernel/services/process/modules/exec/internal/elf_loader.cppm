module xv.process:exec.internal.loader;

import :exec;

namespace xv::process
{
class ElfLoader final : public ExecutableLoader
{
public:

  constexpr ElfLoader() = default;

  const char *name() const override
  {
    return "ELF64";
  }

  int load(Process &process, const char *path, char *const *arguments,
           char *const *environment) override;

  int load_memory(Process &process, const void *bytes, unsigned long length,
                  const char *path, char *const *arguments,
                  char *const *environment) override;

private:

  struct LoadFlow;
};
} // namespace xv::process
