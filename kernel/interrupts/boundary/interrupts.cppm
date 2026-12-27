export module xv.interrupts;

#ifdef XV_INTERRUPT_CONTRACT_TEST
export import :router;
export import :plic;
#endif

export namespace xv::interrupts
{
void wire_routes();
}

namespace xv::interrupts
{
[[noreturn]] void fail(const char *);
}
