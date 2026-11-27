
#include "assembler.hpp"
#include "lexer.hpp"

#include <cctype>
#include <cstdint>
#include <map>
#include <string>
#include <vector>

struct Instruction {
    Byte opcode;
    int size;
};

static bool parse_number(const std::string& text, std::uint16_t& value) {
    try {
        unsigned long result = 0;

        if (text.size() > 2 && text[0] == '0' &&
            (text[1] == 'b' || text[1] == 'B')) {
            for (std::size_t i = 2; i < text.size(); ++i) {
                if (text[i] != '0' && text[i] != '1') return false;
                result = result * 2 + (text[i] - '0');
            }
        } else {
            result = std::stoul(text, nullptr, 0);
        }

        if (result > 65535) return false;
        value = static_cast<std::uint16_t>(result);
        return true;
    } catch (...) {
        return false;
    }
}

static bool instruction_info(const std::string& name, Instruction& out) {
    static const std::map<std::string, Instruction> table = {
        {"HALT", {0x00, 1}}, {"NOP", {0x01, 1}},
        {"OUT", {0x02, 1}}, {"OUTN", {0x03, 1}},
        {"OUTS", {0x04, 3}},

        {"ADD", {0x10, 1}}, {"SUB", {0x11, 1}},
        {"AND", {0x12, 1}}, {"OR", {0x13, 1}},
        {"XOR", {0x14, 1}}, {"NOT", {0x15, 1}},
        {"SHL", {0x16, 1}}, {"SHR", {0x17, 1}},
        {"INC", {0x18, 1}}, {"DEC", {0x19, 1}},
        {"CMP", {0x1A, 1}}, {"MUL", {0x1B, 1}},

        {"LOADI_A", {0x20, 2}}, {"LOADI_B", {0x21, 2}},
{"LOADI", {0x20, 2}},
        {"LOAD", {0x22, 3}}, {"STORE", {0x24, 3}},
        {"MOV", {0x26, 1}}, {"LOADH", {0x28, 3}},
        {"INCH", {0x2B, 1}}, {"DECH", {0x2C, 1}},
        {"HLOW", {0x2D, 1}},

        {"JMP", {0x30, 3}}, {"JZ", {0x31, 3}},
{"JNZ", {0x32, 3}},

        {"CLS", {0x40, 1}}, {"PLOT", {0x41, 1}},
        {"UNPLOT", {0x42, 1}}, {"SHOW", {0x43, 1}},

        {"PUSH", {0x50, 1}}, {"POP", {0x51, 1}},
        {"CALL", {0x54, 3}}, {"RET", {0x55, 1}}
    };

    auto it = table.find(name);
    if (it == table.end()) return false;

    out = it->second;
    return true;
}

static std::vector<std::vector<Token*>> split_lines(Token* head) {
    std::vector<std::vector<Token*>> lines(1);

    for (Token* t = head; t && t->kind != Token::Kind::Eof; t = t->next) {
        if (t->kind == Token::Kind::Newline) {
            lines.emplace_back();
        } else {
            lines.back().push_back(t);
        }
    }

    return lines;
}

static std::vector<std::string> operands(const std::vector<Token*>& line,
                                         std::size_t start) {
    std::vector<std::string> result;

    for (std::size_t i = start; i < line.size(); ++i) {
        Token* t = line[i];

        if (t->kind == Token::Kind::Comma ||
            t->kind == Token::Kind::LBracket ||
            t->kind == Token::Kind::RBracket) {
            continue;
        }

        result.push_back(t->text);
    }

    return result;
}

bool assemble(const std::string& source, Memory& memory,
              std::uint16_t& entry, std::string& error) {
    Token* head = lex(source, error);
    if (!head) return false;

    auto lines = split_lines(head);
    std::map<std::string, std::uint16_t> labels;
    std::uint32_t address = 0;

    // Перший прохід: пошук міток і підрахунок розмірів.
    for (const auto& line : lines) {
        if (line.empty()) continue;

        std::size_t pos = 0;

        if (line.size() >= 2 &&
            line[0]->kind == Token::Kind::Ident &&
            line[1]->kind == Token::Kind::Colon) {
            const std::string& name = line[0]->text;

            if (labels.count(name)) {
                error = "line " + std::to_string(line[0]->line) +
                        ": duplicate label " + name;
                destroy(head);
                return false;
            }

            if (address >= MEM_SIZE) {
                error = "program is too large";
                destroy(head);
                return false;
            }

            labels[name] = static_cast<std::uint16_t>(address);
            pos = 2;
        }

        if (pos == line.size()) continue;

        if (line[pos]->kind != Token::Kind::Ident) {
            error = "line " + std::to_string(line[pos]->line) +
                    ": expected instruction";
            destroy(head);
            return false;
        }

        Instruction info{};
        std::string name = line[pos]->text;

        if (!instruction_info(name, info)) {
            error = "line " + std::to_string(line[pos]->line) +
                    ": unknown instruction " + name;
            destroy(head);
            return false;
        }

        auto args = operands(line, pos + 1);

int instruction_size = info.size;

if (name == "LOAD" && args.size() == 2 &&
    args[0] == "A" && args[1] == "H") {
    instruction_size = 1;
}

if (name == "STORE" && args.size() == 2 &&
    args[0] == "H" && args[1] == "A") {
    instruction_size = 1;
}

address += static_cast<std::uint32_t>(instruction_size);

        if (address > 2048) {
            error = "program exceeds code memory";
            destroy(head);
            return false;
        }
    }

    // Другий прохід: запис машинних кодів.
    address = 0;

    for (const auto& line : lines) {
        if (line.empty()) continue;

        std::size_t pos = 0;

        if (line.size() >= 2 &&
            line[0]->kind == Token::Kind::Ident &&
            line[1]->kind == Token::Kind::Colon) {
            pos = 2;
        }

        if (pos == line.size()) continue;

        Token* mnemonic = line[pos];
        std::string name = mnemonic->text;
        Instruction info{};

        instruction_info(name, info);

        auto args = operands(line, pos + 1);
        if (name == "LOAD" && args.size() == 2 &&
    args[0] == "A" && args[1] == "H") {
    info.size = 1;
}

if (name == "STORE" && args.size() == 2 &&
    args[0] == "H" && args[1] == "A") {
    info.size = 1;
}
        Byte op = info.opcode;
        std::uint16_t value = 0;

        auto fail_line = [&](const std::string& message) {
            error = "line " + std::to_string(mnemonic->line) +
                    ": " + message;
            destroy(head);
            return false;
        };

        auto number_or_label = [&](const std::string& arg,
                                   std::uint16_t& result) {
            auto it = labels.find(arg);
            if (it != labels.end()) {
                result = it->second;
                return true;
            }
            return parse_number(arg, result);
        };

        if (name == "LOADI_A" || name == "LOADI_B") {
            if (args.size() != 1 || !parse_number(args[0], value) ||
                value > 255) return fail_line("expected an 8-bit number");
        } else if (name == "LOADI") {
            if (args.size() != 2 || (args[0] != "A" && args[0] != "B") ||
                !parse_number(args[1], value) || value > 255) {
                return fail_line("expected LOADI A, number or LOADI B, number");
            }
            op = args[0] == "A" ? 0x20 : 0x21;
        } else if (name == "LOAD") {
            if (args.size() != 2) return fail_line("expected two operands");

            if (args[0] == "A" && args[1] == "H") {
                op = 0x29;
            } else if (args[0] == "B" && args[1] != "H") {
                op = 0x23;
                if (!number_or_label(args[1], value))
                    return fail_line("invalid address");
            } else if (args[0] == "A" && args[1] != "H") {
                op = 0x22;
                if (!number_or_label(args[1], value))
                    return fail_line("invalid address");
            } else {
                return fail_line("invalid LOAD operands");
            }
        } else if (name == "STORE") {
            if (args.size() != 2) return fail_line("expected two operands");

            if (args[0] == "H" && args[1] == "A") {
                op = 0x2A;
            } else if (args[1] == "A") {
                op = 0x24;
                if (!number_or_label(args[0], value))
                    return fail_line("invalid address");
            } else if (args[1] == "B") {
                op = 0x25;
                if (!number_or_label(args[0], value))
                    return fail_line("invalid address");
            } else {
                return fail_line("invalid STORE operands");
            }
        } else if (name == "MOV") {
            if (args.size() != 2) return fail_line("expected MOV A, B or MOV B, A");
            if (args[0] == "A" && args[1] == "B") op = 0x26;
            else if (args[0] == "B" && args[1] == "A") op = 0x27;
            else return fail_line("invalid MOV operands");
        } else if (name == "LOADH") {
            if (args.size() != 2 || args[0] != "H" ||
                !number_or_label(args[1], value))
                return fail_line("expected LOADH H, address");
                } else if (name == "JMP" || name == "JZ" ||
                   name == "JNZ" || name == "CALL" ||
                   name == "OUTS") {
            if (args.size() != 1 || !number_or_label(args[0], value))
                return fail_line("expected an address or label");
        } else if (name == "PUSH" || name == "POP") {
            if (args.size() != 1 || (args[0] != "A" && args[0] != "B"))
                return fail_line("expected register A or B");

            if (name == "PUSH") op = args[0] == "A" ? 0x50 : 0x52;
            else op = args[0] == "A" ? 0x51 : 0x53;
        } else {
            std::size_t expected = 0;

            if (name == "ADD" || name == "SUB" || name == "AND" ||
                name == "OR" || name == "XOR" || name == "CMP" ||
                name == "MUL") {
                expected = 2;
                if (args.size() != expected || args[0] != "A" ||
                    args[1] != "B")
                    return fail_line("expected A, B");
            } else if (name == "NOT" || name == "SHL" ||
                       name == "SHR" || name == "INC" ||
                       name == "DEC") {
                expected = 1;
                if (args.size() != expected || args[0] != "A")
                    return fail_line("expected register A");
            } else if (!args.empty()) {
                return fail_line("instruction takes no operands");
            }
        }

        if (!mem_set(memory, address, op))
            return fail_line("memory write failed");

        if (info.size == 2) {
            mem_set(memory, address + 1, static_cast<Byte>(value));
        } else if (info.size == 3) {
            mem_set(memory, address + 1, static_cast<Byte>(value & 0xFF));
            mem_set(memory, address + 2, static_cast<Byte>(value >> 8));
        }

        address += static_cast<std::uint32_t>(info.size);
    }

    entry = 0;
    destroy(head);
    return true;
}
