module xv.characters;

import :storage;
import xv.routes;

namespace xv::characters
{
void wire_routes()
{
  xv::routes::characters_create.bind(storage::create);
  xv::routes::characters_join.bind(storage::join);
  xv::routes::characters_copy_bytes.bind(storage::copy_bytes);
  xv::routes::characters_retain.bind(storage::retain);
  xv::routes::characters_release.bind(storage::release);
  xv::routes::characters_size.bind(storage::size);
  xv::routes::characters_view.bind(storage::view);
  xv::routes::characters_transcode.bind(storage::transcode);
}
}
