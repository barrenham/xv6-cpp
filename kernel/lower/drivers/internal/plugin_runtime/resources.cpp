module;
module xv.drivers;
import xv.memory_routes;
import :module_runtime;
import xv.runtime;
import xv.print;

namespace xv::drivers::modules
{
void
ResourcePool::initialize() {
  lock_.init("resident driver resources");
}

void *
ResourcePool::allocate() {
  xv::sync::ScopedLock guard(lock_);
  if (count_ == 8192)
  {
    return nullptr;
  }
  if (!free_)
  {
    auto *node = static_cast<Node *>(xv::routes::memory_allocate_page.from_lower(0));
    if (!node)
    {
      return nullptr;
    }
    xv::runtime::fill(node, 0, 4096);
    node->next = nodes_;
    nodes_ = node;
    for (auto &slot : node->slots)
    {
      slot.next = free_;
      free_ = &slot;
    }
  }
  auto *page = xv::routes::memory_allocate_page.from_lower(0);
  if (!page)
  {
    return nullptr;
  }
  auto *slot = free_;
  free_ = slot->next;
  slot->address = page;
  slot->next = nullptr;
  ++count_;
  xv::runtime::fill(page, 0, 4096);
  return page;
}

bool
ResourcePool::adopt(void *page) {
  xv::sync::ScopedLock guard(lock_);
  if (!page || count_ == 8192)
  {
    return false;
  }
  if (!free_)
  {
    auto *node = static_cast<Node *>(xv::routes::memory_allocate_page.from_lower(0));
    if (!node)
    {
      return false;
    }
    xv::runtime::fill(node, 0, 4096);
    node->next = nodes_;
    nodes_ = node;
    for (auto &slot : node->slots)
    {
      slot.next = free_;
      free_ = &slot;
    }
  }
  auto *slot = free_;
  free_ = slot->next;
  slot->address = page;
  slot->next = nullptr;
  ++count_;
  return true;
}

void
ResourcePool::detach(void *page) {
  if (!page)
  {
    return;
  }
  bool found = false;
  {
    xv::sync::ScopedLock guard(lock_);
    for (auto *node = nodes_; node && !found; node = node->next)
    {
      for (auto &slot : node->slots)
      {
        if (slot.address == page)
        {
          slot.address = nullptr;
          slot.next = free_;
          free_ = &slot;
          --count_;
          found = true;
          break;
        }
      }
    }
  }
  if (!found)
  {
    xv::print::panic("driver: freeing an unowned page");
  }
}

void
ResourcePool::release(void *page, bool shared) {
  if (!page)
  {
    return;
  }
  detach(page);
  if (shared)
  {
    xv::routes::memory_release_page.from_lower(page);
  }
  else
  {
    xv::routes::memory_free_page.from_lower(page, 0);
  }
}
} // namespace xv::drivers::modules
