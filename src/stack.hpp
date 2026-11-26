#pragma once

#include "memory.hpp"
#include <cstdint>

constexpr std::uint16_t STACK_LO = 0x0F00;
constexpr std::uint16_t STACK_HI = 0x0FFF;

struct Stack {
    Memory* mem = nullptr;
    std::uint16_t sp = STACK_HI;
};

bool push(Stack& s, Byte value);
bool pop(Stack& s, Byte& value);
void dump_stack(const Stack& s);
