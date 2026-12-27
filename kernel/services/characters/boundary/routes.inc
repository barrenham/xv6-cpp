XV_ROUTE(characters, Request, characters_create,
         xv::characters::Status(xv::characters::Encoding, xv::characters::View, xv::characters::Handle &))
XV_ROUTE(characters, Request, characters_copy_bytes,
         xv::characters::Status(const char *, unsigned long, xv::characters::Handle &))
XV_ROUTE(characters, Request, characters_join,
         xv::characters::Status(const xv::characters::View *, unsigned, xv::characters::Handle &))
XV_ROUTE(characters, Request, characters_retain, xv::characters::Handle(xv::characters::Handle))
XV_ROUTE(characters, Request, characters_release, void(xv::characters::Handle))
XV_ROUTE(characters, Request, characters_size, unsigned long(xv::characters::Handle))
XV_ROUTE(characters, Request, characters_view, xv::characters::View(xv::characters::Handle, unsigned long))
XV_ROUTE(characters, Request, characters_transcode,
         xv::characters::Result(xv::characters::Encoding, xv::characters::View, xv::characters::Encoding,
                                char *, unsigned long))
