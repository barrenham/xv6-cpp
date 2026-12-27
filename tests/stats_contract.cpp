extern "C" int run_stats_contract();
extern "C" void wire_stats_routes();
extern "C" void wire_stats_device_route();
int main()
{
  wire_stats_routes();
  wire_stats_device_route();
  return run_stats_contract();
}
