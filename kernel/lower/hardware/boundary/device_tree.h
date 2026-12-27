#pragma once

namespace xv::hardware
{
inline constexpr unsigned DevicesPerBank = 32;
inline constexpr unsigned MaxDevices = 2 * DevicesPerBank;
inline constexpr unsigned MaxRegions = 128;
inline constexpr unsigned MaxHarts = 64;
inline constexpr unsigned Invalid = ~0U;
inline constexpr unsigned long MaxBlob = 2UL * 1024 * 1024;

enum class DeviceKind
{
  Virtio,
  Serial,
  Platform
};

struct Region
{
  unsigned long address = 0, bytes = 0;
};

struct Device
{
  Region registers;
  DeviceKind kind = DeviceKind::Platform;
  unsigned irq = 0, type = 0;
  char name[32]{};
  const unsigned char *compatible = nullptr;
  unsigned compatible_bytes = 0;
};

struct PciHost
{
  Region configuration, memory;
  unsigned bus_begin = 0, bus_end = 0;
  const unsigned char *interrupt_map = nullptr;
  unsigned map_bytes = 0;
  unsigned mask[4]{};
  unsigned controller = 0;
};

struct Description
{
  constexpr Description(Device (&first)[DevicesPerBank],
                        Device (&second)[DevicesPerBank],
                        Region (&memory)[MaxRegions])
      : first_(first), second_(second), regions_(memory) {}

  Device &device(unsigned index)
  {
    return index < DevicesPerBank ? first_[index] : second_[index - DevicesPerBank];
  }

  const Device &device(unsigned index) const
  {
    return index < DevicesPerBank ? first_[index] : second_[index - DevicesPerBank];
  }

  Region &region(unsigned index) { return regions_[index]; }
  const Region &region(unsigned index) const { return regions_[index]; }

  unsigned devices_count = 0, regions_count = 0;
  Region plic, rtc, timer, finisher;
  unsigned plic_phandle = 0, interrupt_sources = 0;
  unsigned supervisor_contexts[MaxHarts]{};
  PciHost pci;

private:
  Device (&first_)[DevicesPerBank];
  Device (&second_)[DevicesPerBank];
  Region (&regions_)[MaxRegions];
};
static_assert(sizeof(Device) * DevicesPerBank <= 4096);
static_assert(sizeof(Description) <= 4096);

// Bounded FDT v17 parser. The blob must outlive references in PciHost.
// Unsupported address translation or interrupt controllers fail explicitly.
bool discover(const void *blob, unsigned long capacity, Description &out);
bool initialize(const void *blob);
const Description &description();
unsigned pci_interrupt(const PciHost &, unsigned slot, unsigned function, unsigned pin);
unsigned compatible_id(const char *compatible);
} // namespace xv::hardware
