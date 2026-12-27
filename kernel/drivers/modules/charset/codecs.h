#pragma once

#include "kernel/io/characters.h"

namespace xv::drivers::charset
{
using namespace xv::characters;

const char *name(Encoding);
Scalar decode(Encoding, View);
Encoded encode(Encoding, unsigned scalar);
}
