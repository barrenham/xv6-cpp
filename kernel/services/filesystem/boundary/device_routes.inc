XV_ROUTE(fs, Request, publish_character,
         void(const char *, unsigned, unsigned, xv::drivers::CharacterDevice &, unsigned))
XV_ROUTE(fs, Request, publish_dynamic_character,
         bool(const char *, unsigned, unsigned, unsigned, xv::drivers::CharacterDevice &))
