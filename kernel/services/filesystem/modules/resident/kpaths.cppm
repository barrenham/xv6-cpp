module;
#include "kernel/io/characters.h"
#include "kernel/services/filesystem/boundary/abi/userfs_protocol.h"

module xv.fs:kpaths;

import xv.userfs;

namespace xv::fs
{
class RouteFilesystem final : public ::userfs::Backend
{
public:
  ~RouteFilesystem();

  bool initialize();
  unsigned flags() override { return xv::userfs::ReadOnly; }
  ::userfs::Attributes root() override;
  int lookup(unsigned, const char *, ::userfs::Attributes &) override;
  int getattr(unsigned, ::userfs::Attributes &) override;
  int readdir(unsigned, unsigned long, ::userfs::Entry &) override;
  int read(unsigned, unsigned long, void *, unsigned) override;

private:
  struct Node
  {
    Node *previous = nullptr;
    Node *parent = nullptr;
    Node *first_child = nullptr;
    Node *last_child = nullptr;
    Node *sibling = nullptr;
    unsigned id = 1;
    unsigned route = ~0U;
    xv::characters::Handle name = nullptr;
    bool directory() const { return route == ~0U; }
  };

  Node *find(unsigned);
  Node *insert_path(const char *);
  static Node *child(Node &, const char *, unsigned);
  static void describe(const Node &, ::userfs::Attributes &);
  static unsigned render(unsigned, unsigned long, void *, unsigned);

  Node root_;
  Node *last_ = &root_;
};
}
