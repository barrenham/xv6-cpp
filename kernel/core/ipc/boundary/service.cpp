module xv.ipc;

namespace xv::ipc
{
void close_endpoint(xv::io::IoObject &object)
{
  object.close();
}
}
