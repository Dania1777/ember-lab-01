#include "stack.hpp"
#include <iostream>
#include <iomanip>

bool push(Stack& s, Byte value) {
    if (s.sp < STACK_LO) {
        return false;
    }

    mem_set(*s.mem, s.sp, value);
    --s.sp;
    return true;
}

bool pop(Stack& s, Byte& value) {
    if (s.sp >= STACK_HI) {
        return false;
    }

    ++s.sp;
    value = mem_get(*s.mem, s.sp);
    return true;
}

void dump_stack(const Stack& s) {
    std::cout << "SP=0x" << std::hex << s.sp << std::dec << '\n';

    for (std::uint16_t addr = s.sp + 1;
         addr <= STACK_HI && addr <= s.sp + 8; ++addr) {
        std::cout << "0x" << std::hex << addr
                  << ": 0x" << static_cast<int>(mem_get(*s.mem, addr))
                  << std::dec << '\n';
    }
}
