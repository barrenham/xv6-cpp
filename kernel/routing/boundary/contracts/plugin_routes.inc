XV_ROUTE(plugins, Downward, plugins_add,
         xv::plugins::Handle(const char *, const char *, unsigned, xv::plugins::Phase))
XV_ROUTE(plugins, Downward, plugins_begin,
         xv::plugins::Operation(xv::plugins::Handle, const xv::plugins::Handle *, unsigned))
XV_ROUTE(plugins, Downward, plugins_complete, bool(xv::plugins::Operation, bool))
XV_ROUTE(plugins, Downward, plugins_deactivate, bool(xv::plugins::Handle))
XV_ROUTE(plugins, Downward, plugins_event_after, bool(unsigned long, xv::plugins::Event &))
XV_ROUTE(plugins, Downward, plugins_info, bool(unsigned, xv::plugins::Info &))
XV_ROUTE(plugins, Downward, plugins_ready, bool(xv::plugins::Handle))
XV_ROUTE(plugins, Downward, plugins_remove, bool(xv::plugins::Handle))
