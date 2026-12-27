#pragma once
#include "kernel/core/support/placement_new.hpp"

namespace xv::events
{
// The owning subsystem serializes publishing, reading and installation.
template <class Record, unsigned MaxRecords>
class Journal
{
  static constexpr unsigned RecordsPerPage = 4096 / sizeof(Record);
  static_assert(RecordsPerPage > 0);
  struct Page
  {
    Record records[RecordsPerPage]{};
  };
  static_assert(sizeof(Page) <= 4096);

public:
  constexpr Journal() = default;
  Journal(const Journal &) = delete;
  Journal &operator=(const Journal &) = delete;

  bool initialize(unsigned capacity, void *(*allocate)(), void (*release)(void *))
  {
    for (unsigned i = 0; i * RecordsPerPage < capacity; ++i)
    {
      auto *storage = allocate();
      if (!storage)
      {
        clear(release);
        return false;
      }
      pages_[i] = new (storage) Page{};
    }
    capacity_ = capacity;
    return true;
  }

  void clear(void (*release)(void *))
  {
    for (auto &page : pages_)
      if (page)
      {
        page->~Page();
        release(page);
        page = nullptr;
      }
    capacity_ = 0;
    sequence_ = 0;
  }

  void take(Journal &source)
  {
    for (unsigned i = 0; i < sizeof(pages_) / sizeof(pages_[0]); ++i)
    {
      pages_[i] = source.pages_[i];
      source.pages_[i] = nullptr;
    }
    capacity_ = source.capacity_;
    sequence_ = source.sequence_;
    source.capacity_ = 0;
    source.sequence_ = 0;
  }

  void publish(Record record)
  {
    record.sequence = ++sequence_;
    at((sequence_ - 1) % capacity_) = record;
  }

  bool read(unsigned long after, Record &record) const
  {
    if (after >= sequence_)
      return false;
    const auto oldest = sequence_ > capacity_ ? sequence_ - capacity_ + 1 : 1;
    const auto next = after + 1 < oldest ? oldest : after + 1;
    record = at((next - 1) % capacity_);
    record.lost = next - after - 1;
    return true;
  }

private:
  Record &at(unsigned index) const
  {
    return pages_[index / RecordsPerPage]->records[index % RecordsPerPage];
  }

  Page *pages_[(MaxRecords + RecordsPerPage - 1) / RecordsPerPage]{};
  unsigned capacity_ = 0;
  unsigned long sequence_ = 0;
};
} // namespace xv::events
