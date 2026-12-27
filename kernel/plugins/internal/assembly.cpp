module;
#if __STDC_HOSTED__
#include <cstdlib>
#endif
module xv.plugins;

import :assembly;
import xv.plugin_routes;
#if !__STDC_HOSTED__
import xv.memory_routes;
#endif

namespace xv::plugins
{
void *allocate_registry_page()
{
#if __STDC_HOSTED__
  return std::aligned_alloc(4096, 4096);
#else
  return xv::routes::memory_allocate_page.from_lower(0);
#endif
}

void release_registry_page(void *page)
{
#if __STDC_HOSTED__
  std::free(page);
#else
  xv::routes::memory_free_page.from_lower(page, 0);
#endif
}

void initialize()
{
  initialize_registry();
  xv::routes::plugins_add.bind(add);
  xv::routes::plugins_begin.bind(begin);
  xv::routes::plugins_complete.bind(complete);
  xv::routes::plugins_deactivate.bind(deactivate);
  xv::routes::plugins_event_after.bind(event_after);
  xv::routes::plugins_info.bind(info);
  xv::routes::plugins_ready.bind(ready);
  xv::routes::plugins_remove.bind(remove);
}
}
