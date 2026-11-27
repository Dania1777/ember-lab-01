#include "lexer.hpp"

#include <cctype>
#include <string>

struct Lexer {
    const std::string& src;
    std::size_t i = 0;
    int line = 1;
    Token* head = nullptr;
    Token* tail = nullptr;
    std::string error;
};

static void emit(Lexer& lx, Token::Kind kind, const std::string& text) {
    Token* token = new Token{kind, text, lx.line, nullptr};

    if (!lx.head) {
        lx.head = lx.tail = token;
    } else {
        lx.tail->next = token;
        lx.tail = token;
    }
}

static bool fail(Lexer& lx, const std::string& message) {
    lx.error = "line " + std::to_string(lx.line) + ": " + message;
    return false;
}

void destroy(Token* head) {
    while (head) {
        Token* next = head->next;
        delete head;
        head = next;
    }
}

static bool number(Lexer& lx) {
    std::size_t start = lx.i;
    int base = 10;

    if (lx.src[lx.i] == '0' && lx.i + 1 < lx.src.size()) {
        char prefix = lx.src[lx.i + 1];

        if (prefix == 'x' || prefix == 'X') {
            base = 16;
            lx.i += 2;
        } else if (prefix == 'b' || prefix == 'B') {
            base = 2;
            lx.i += 2;
        }
    }

    std::size_t digits_start = lx.i;

    while (lx.i < lx.src.size()) {
        unsigned char c = static_cast<unsigned char>(lx.src[lx.i]);
        bool valid = false;

        if (base == 16) {
            valid = std::isxdigit(c) != 0;
        } else if (base == 2) {
            valid = c == '0' || c == '1';
        } else {
            valid = std::isdigit(c) != 0;
        }

        if (!valid) break;
        ++lx.i;
    }

    if (lx.i == digits_start) {
        return fail(lx, "bad number");
    }

    if (lx.i < lx.src.size()) {
        unsigned char c = static_cast<unsigned char>(lx.src[lx.i]);

        if (std::isalpha(c) || c == '_') {
            return fail(lx, "bad number");
        }
    }

    emit(lx, Token::Kind::Number,
         lx.src.substr(start, lx.i - start));
    return true;
}

Token* lex(const std::string& src, std::string& error) {
    Lexer lx{src, 0, 1, nullptr, nullptr, ""};

    while (lx.i < src.size()) {
        char c = src[lx.i];

        if (c == ' ' || c == '\t' || c == '\r') {
            ++lx.i;
        } else if (c == ';') {
            while (lx.i < src.size() && src[lx.i] != '\n') {
                ++lx.i;
            }
        } else if (c == '\n') {
            emit(lx, Token::Kind::Newline, "\\n");
            ++lx.line;
            ++lx.i;
        } else if (std::isalpha(static_cast<unsigned char>(c)) || c == '_') {
            std::size_t start = lx.i;

            while (lx.i < src.size()) {
                unsigned char ch = static_cast<unsigned char>(src[lx.i]);

                if (!std::isalnum(ch) && ch != '_') break;
                ++lx.i;
            }

            emit(lx, Token::Kind::Ident,
                 src.substr(start, lx.i - start));
        } else if (std::isdigit(static_cast<unsigned char>(c))) {
            if (!number(lx)) break;
        } else if (c == ',') {
            emit(lx, Token::Kind::Comma, ",");
            ++lx.i;
        } else if (c == ':') {
            emit(lx, Token::Kind::Colon, ":");
            ++lx.i;
        } else if (c == '[') {
            emit(lx, Token::Kind::LBracket, "[");
            ++lx.i;
        } else if (c == ']') {
            emit(lx, Token::Kind::RBracket, "]");
            ++lx.i;
        } else {
            fail(lx, std::string("unexpected character '") + c + "'");
            break;
        }
    }

    if (!lx.error.empty()) {
        destroy(lx.head);
        error = lx.error;
        return nullptr;
    }

    emit(lx, Token::Kind::Eof, "");
    return lx.head;
}
