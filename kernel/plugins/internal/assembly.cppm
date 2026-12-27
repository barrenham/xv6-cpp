module xv.plugins:assembly;

namespace xv::plugins
{
void initialize_registry();
void *allocate_registry_page();
void release_registry_page(void *);
}
