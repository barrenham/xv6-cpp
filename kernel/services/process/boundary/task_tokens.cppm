module xv.process:task_tokens;

namespace xv::process
{
struct ProcessToken
{
  unsigned long serial = 0;
  int task_id = 0;

  explicit operator bool() const { return serial != 0; }
  bool operator==(const ProcessToken &) const = default;
};

}
