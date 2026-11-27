
#pragma once

#include <string>
#include "../memory.hpp"

bool assemble(const std::string& source, Memory& memory,
              std::uint16_t& entry, std::string& error);
