#pragma once
#include "kernel/services/network/boundary/abi/firewall.h"
#include "kernel/core/support/placement_new.hpp"
#include "kernel/io/characters.h"
#include "kernel/services/network/modules/firewall/metadata.h"

// Pure, allocation-free policy engine. Its owner supplies serialization.
namespace xv::net::filter
{
enum Error : int
{
  Invalid = -22,
  Missing = -2,
  Exists = -17,
  Full = -28,
  NoMemory = -12,
  Busy = -16
};

inline bool equal(const char *left, const char *right)
{
  for (unsigned i = 0; i < 16; ++i)
  {
    if (left[i] != right[i])
    {
      return false;
    }
    if (!left[i])
    {
      return true;
    }
  }
  return false;
}

inline bool name_valid(const char *name)
{
  if (!name[0])
  {
    return false;
  }
  for (unsigned i = 0; i < 16; ++i)
  {
    char character = name[i];
    if (!character)
    {
      return true;
    }
    if (!((character >= 'a' && character <= 'z') ||
          (character >= 'A' && character <= 'Z') ||
          (character >= '0' && character <= '9') || character == '_' ||
          character == '-'))
    {
      return false;
    }
  }
  return false;
}

inline unsigned mask(unsigned prefix)
{
  return prefix ? (~0U << (32 - prefix)) : 0;
}

struct Counter
{
  unsigned long long packets = 0, bytes = 0;

  void hit(unsigned length)
  {
    ++packets;
    bytes += length;
  }
};

class Engine final
{
public:

  enum class BuiltinChain
  {
    Input,
    Output
  };

  constexpr Engine() = default;
  Engine(const Engine &) = delete;
  Engine &operator=(const Engine &) = delete;

  using AllocatePage = void *(*)();
  using ReleasePage = void (*)(void *);

  bool initialize(AllocatePage allocate, ReleasePage release);
  using ReleaseLabel = void (*)(xv::characters::Handle);
  void clear(ReleasePage release, ReleaseLabel release_label = nullptr);

  struct Label
  {
    xv::characters::Handle handle = nullptr;
    const char *data = nullptr;
  };

  int execute(unsigned operation, firewall_request &request, Label &label);

  bool accept(BuiltinChain entry_chain, const Metadata &packet);

private:

  struct EvaluationFlow;
  struct CommandFlow;

  static constexpr unsigned InputChain = 0;
  static constexpr unsigned OutputChain = 1;
  static constexpr unsigned BuiltinChainCount = 2;
  static constexpr unsigned EvaluationStepLimit = 1024;

  struct Entry
  {
    firewall_rule rule{};
    Counter counter{};
    int target = -1;
  };

  struct Chain
  {
    Label name;
    unsigned count = 0, policy = FW_ACCEPT;
    Counter counter{};
    Entry entries[FW_MAX_RULES]{};
  };

  int find(const char *name) const
  {
    for (unsigned i = 0; i < FW_MAX_CHAINS; ++i)
    {
      if (chain_at(i).name.data && equal(name, chain_at(i).name.data))
      {
        return i;
      }
    }
    return -1;
  }

  int inspect_chain(firewall_request &request) const
  {
    unsigned ordinal = 0;
    for (const auto *entry : chains_)
    {
      const auto &chain = *entry;
      if (!chain.name.data || ordinal++ != request.index)
      {
        continue;
      }
      copy_label(request.chain, chain.name.data);
      request.policy = chain.policy;
      request.count = chain.count;
      request.packets = chain.counter.packets;
      request.bytes = chain.counter.bytes;
      return 1;
    }
    return 0;
  }

  static void copy_label(char (&destination)[16], const char *source)
  {
    unsigned i = 0;
    for (; i < sizeof(destination) && source[i]; ++i)
      destination[i] = source[i];
    for (; i < sizeof(destination); ++i)
      destination[i] = 0;
  }

  int create_chain(const char *name, Label &label)
  {
    if (find(name) >= 0 || equal(name, "ACCEPT") || equal(name, "DROP") ||
        equal(name, "RETURN") || equal(name, "FORWARD"))
    {
      return Exists;
    }
    for (unsigned i = BuiltinChainCount; i < FW_MAX_CHAINS; ++i)
    {
      auto &chain = chain_at(i);
      if (chain.name.data)
      {
        continue;
      }
      if (!label.data)
        return NoMemory;
      chain.name = label;
      label = {};
      chain.policy = FW_RETURN;
      return 0;
    }
    return Full;
  }

  int remove_chain(unsigned owner, Label &label)
  {
    auto &chain = chain_at(owner);
    if (owner < BuiltinChainCount || chain.count)
    {
      return Busy;
    }
    for (const auto *entry : chains_)
    {
      const auto &other = *entry;
      for (unsigned i = 0; i < other.count; ++i)
      {
        if (other.entries[i].target == static_cast<int>(owner))
        {
          return Busy;
        }
      }
    }
    label = chain.name;
    chain = {};
    return 0;
  }

  int insert_rule(unsigned owner, unsigned index, const firewall_rule &rule)
  {
    auto &chain = chain_at(owner);
    int target = -1;
    if (index > chain.count || !valid(rule, owner, target))
    {
      return Invalid;
    }
    if (chain.count == FW_MAX_RULES)
    {
      return Full;
    }
    for (unsigned i = chain.count; i > index; --i)
    {
      chain.entries[i] = chain.entries[i - 1];
    }
    chain.entries[index] = {rule, {}, target};
    copy_label(chain.entries[index].rule.target, "");
    ++chain.count;
    return 0;
  }

  static int remove_rule(Chain &chain, unsigned index)
  {
    if (index >= chain.count)
    {
      return Missing;
    }
    for (unsigned i = index + 1; i < chain.count; ++i)
    {
      chain.entries[i - 1] = chain.entries[i];
    }
    chain.entries[--chain.count] = {};
    return 0;
  }

  bool apply_policy(unsigned root, unsigned length)
  {
    auto &chain = chain_at(root);
    chain.counter.hit(length);
    return chain.policy == FW_ACCEPT;
  }

  bool reaches(unsigned from, unsigned to) const
  {
    unsigned pending = 1U << from, visited = 0;
    while (pending)
    {
      unsigned current = 0;
      while (!(pending & (1U << current)))
      {
        ++current;
      }
      pending &= ~(1U << current);
      if (current == to)
      {
        return true;
      }
      if (visited & (1U << current))
      {
        continue;
      }
      visited |= 1U << current;
      for (unsigned i = 0; i < chain_at(current).count; ++i)
      {
        int target = chain_at(current).entries[i].target;
        if (target >= 0)
        {
          pending |= (1U << target) & ~visited;
        }
      }
    }
    return false;
  }

  bool valid(const firewall_rule &rule, unsigned owner, int &target) const
  {
    if ((owner == InputChain && rule.output) || (owner == OutputChain && rule.input))
    {
      return false;
    }
    if (rule.source_prefix > 32 || rule.destination_prefix > 32 || rule.protocol > 255)
    {
      return false;
    }
    if ((rule.source & ~mask(rule.source_prefix)) ||
        (rule.destination & ~mask(rule.destination_prefix)))
    {
      return false;
    }
    if (rule.sport_low > rule.sport_high || rule.dport_low > rule.dport_high ||
        rule.sport_high > 65535 || rule.dport_high > 65535)
    {
      return false;
    }
    if ((rule.sport_high || rule.dport_high) && rule.protocol != 6 &&
        rule.protocol != 17)
    {
      return false;
    }
    if (rule.action < FW_ACCEPT || rule.action > FW_JUMP)
    {
      return false;
    }
    if (rule.action != FW_JUMP)
    {
      return !rule.target[0];
    }
    target = find(rule.target);
    return target >= int(BuiltinChainCount) && !reaches(target, owner);
  }

  static bool matches(const firewall_rule &rule, const Metadata &packet)
  {
    return (packet.source & mask(rule.source_prefix)) == rule.source &&
           (packet.destination & mask(rule.destination_prefix)) == rule.destination &&
           (!rule.protocol || rule.protocol == packet.protocol) &&
           (!rule.input || rule.input == packet.input_interface) &&
           (!rule.output || rule.output == packet.output_interface) &&
           (!rule.sport_high ||
            (packet.has_ports && packet.source_port >= rule.sport_low &&
             packet.source_port <= rule.sport_high)) &&
           (!rule.dport_high ||
            (packet.has_ports && packet.destination_port >= rule.dport_low &&
             packet.destination_port <= rule.dport_high));
  }

  static_assert(sizeof(Chain) <= 4096);
  Chain &chain_at(unsigned index) { return *chains_[index]; }
  const Chain &chain_at(unsigned index) const { return *chains_[index]; }

  Chain *chains_[FW_MAX_CHAINS]{};
};
inline bool Engine::initialize(AllocatePage allocate, ReleasePage release)
{
  if (chains_[0])
    return true;
  for (auto &chain : chains_)
  {
    auto *page = allocate();
    if (!page)
    {
      clear(release);
      return false;
    }
    chain = new (page) Chain{};
  }
  const char *names[] = {"INPUT", "OUTPUT"};
  for (unsigned chain = 0; chain < BuiltinChainCount; ++chain)
    chain_at(chain).name.data = names[chain];
  return true;
}

inline void Engine::clear(ReleasePage release, ReleaseLabel release_label)
{
  for (auto &chain : chains_)
    if (chain)
    {
      if (release_label && chain->name.handle)
        release_label(chain->name.handle);
      chain->~Chain();
      release(chain);
      chain = nullptr;
    }
}

} // namespace xv::net::filter

#include "kernel/services/network/modules/firewall/flows/engine.h"
