export module xv.events;

export namespace xv::events
{
using Topic = unsigned;
void initialize();
Topic declare(const char *name, unsigned version, unsigned record_size, unsigned retention = 128);
bool publish(Topic topic, const void *record, unsigned size);
bool subscribe(Topic topic, unsigned long after, void *record, unsigned size,
               unsigned long &sequence, unsigned long &lost);
} // namespace xv::events
