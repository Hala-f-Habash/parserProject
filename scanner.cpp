

#include "scanner.h"
#include <iostream>
#include <cstring>
#include <cmath>
#include <cstdlib>
#include <stdio.h>
#include <string>
#include <vector>
#include <cctype>

const int numKeywords = 30;
const char* keyword[] = {
    "program", "var", "constant", "integer", "boolean", "string", "float",
    "true", "false", "if", "fi", "then", "else", "while", "do", "od",
    "and", "or", "read", "write", "for", "from", "to", "by", "function",
    "procedure", "return", "not", "begin", "end"
};

const LEXEME_TYPE key_type[] = {
    kw_program, kw_var, kw_constant, kw_integer, kw_boolean, kw_string, kw_float,
    kw_true, kw_false, kw_if, kw_fi, kw_then, kw_else, kw_while, kw_do, kw_od,
    kw_and, kw_or, kw_read, kw_write, kw_for, kw_from, kw_to, kw_by, kw_function,
    kw_procedure, kw_return, kw_not, kw_begin, kw_end
};

bool SCANNER::isKeyword(const char* word, LEXEME_TYPE &type) {
    for (int i = 0; i < numKeywords; i++) {
        if (strcmp(word, keyword[i]) == 0) {
            type = key_type[i];
            return true;
        }
    }
    return false;
}

SCANNER::SCANNER(FileDescriptor *fd) {
    Fd = fd;
    nextChar = ' ';
}

bool SCANNER::isCharArrayEmpty(const char arr[]) {
    return arr[0] == '\0';  // Check if the first character is null
}

// Check if character is valid for processing
bool SCANNER::isValidChar(char c) {
    // Only accept ASCII printable characters and whitespace
    return (c >= 32 && c <= 126) || isspace(c);
}

void SCANNER::skip_line_comment() {
    // Skip until end of line or EOF
    do {
        nextChar = this->Fd->GetChar();
    } while (nextChar != EOF && nextChar != '\n' && nextChar != '\r');
}

void SCANNER::skip_comments() {
    // Check if it's a comment
    if (nextChar == '#') {
        char peek = this->Fd->GetChar();
        if (peek == '#') {
            // Single-line comment, skip to end of line
            skip_line_comment();
            return;
        } else {
            // Not a comment, put back the peeked character
            this->Fd->UngetChar(peek);
            return;
        }
    }
}

bool isDelimiter(char c) {
    std::string delimiters = " \t\n+-*/=<>!";
    return delimiters.find(c) != std::string::npos;
}

TOKEN* SCANNER::get_id(const std::string& firstChar) {
    TOKEN* token = new TOKEN;
    std::string lexeme = firstChar;

    char c;
    while (true) {
        c = Fd->GetChar();
        if (isalnum(c) || c == '_' || isalpha(c)) {
            lexeme += c;
        } else {
            Fd->UngetChar(c);
            break;
        }
    }

    if (isKeyword(lexeme.c_str(), token->type)) {
       token->str_ptr = strdup(lexeme.c_str());
    } else {
        token->type = lx_identifier;
        token->str_ptr = strdup(lexeme.c_str());
    }

    return token;
}

TOKEN* SCANNER::get_string() {
    TOKEN* token = new TOKEN;
    std::string str;

    char c;
    while (true) {
        c = Fd->GetChar();

        if (c == EOF || c == '\n' || c == '\r') {
            Fd->ReportError("Error: Unterminated string literal");
            delete token;
            return nullptr;
        }

        if (c == '"') {
            // End of string
            break;
        }

        // Handle escape sequences
        if (c == '\\') {
            char next = Fd->GetChar();
            switch (next) {
                case 'n': str += '\n'; break;
                case 't': str += '\t'; break;
                case 'r': str += '\r'; break;
                case '\\': str += '\\'; break;
                case '"': str += '"'; break;
                default:
                    str += '\\';
                    Fd->UngetChar(next);
            }
        } else {
            str += c;
        }
    }

    token->type = lx_string;
    token->str_ptr = strdup(str.c_str());
    return token;
}

TOKEN* SCANNER::get_num(char firstChar) {
    bool hasDecimal = false;
    std::string numStr(1, firstChar);

    TOKEN* tokenPtr = new TOKEN;

    // Read the next characters
    nextChar = this->Fd->GetChar();

    while (isdigit(nextChar) || nextChar == '.') {
        if (nextChar == '.') {
            if (hasDecimal) {
                this->Fd->ReportError("Error: Invalid floating-point number format!");
                delete tokenPtr;
                return nullptr;
            }
            hasDecimal = true;
        }
        numStr += nextChar;
        nextChar = this->Fd->GetChar();
    }

    if (isalpha(nextChar)) {
        while((nextChar != EOF) && (nextChar!='\r') && (nextChar!='\n') && (nextChar!='#')){
            numStr += nextChar;
            nextChar = this->Fd->GetChar();
        }
        std::cerr << "\033[31m" << "DEBUG: Invalid identifier detected: " << numStr << "\033[0m" << std::endl;
        this->Fd->ReportError("Error: Identifiers cannot start with a number (Invalid format)!");
        delete tokenPtr;
        return nullptr;
    }

    if (numStr.back() == '.') {
        this->Fd->ReportError("Error: Invalid floating-point number format!");
        delete tokenPtr;
        return nullptr;
    }

    this->Fd->UngetChar(nextChar);

    try {
        double number = std::stod(numStr);
        if (!hasDecimal){
            tokenPtr->type = lx_integer;
            tokenPtr->int_value = static_cast<int>(number);
        } else {
            tokenPtr->type = lx_float;
            tokenPtr->float_value = static_cast<float>(number);
        }
    } catch (const std::exception&) {
        this->Fd->ReportError("Error: exception conversion!");
        delete tokenPtr;
        return nullptr;
    }

    tokenPtr->str_ptr = strdup(numStr.c_str());
    return tokenPtr;
}

TOKEN* SCANNER::Scan() {
    char c;
    TOKEN* tokenPtr;

    while (true) {
        c = Fd->GetChar();

        if (c == EOF) {
            std::cerr << "DEBUG: End of file reached." << std::endl;
            return nullptr;
        }

        // Skip invalid characters
        if (!isValidChar(c)) {
            std::cerr << "\033[31m" << "DEBUG: Skipping invalid character: '" << c << "' (ASCII: " << (int)c << ")" << "\033[0m" << std::endl;
            continue;
        }

        if (isspace(c)) continue;

        // Handle comments with ##
        if (c == '#') {
            char peek = Fd->GetChar();
            if (peek == '#') {
                // It's a comment with ##, skip to end of line
                std::cerr << "DEBUG: Found ## comment, skipping to end of line" << std::endl;
                skip_line_comment();
                continue;
            } else {
                // Not a comment, put back the peeked character
                Fd->UngetChar(peek);
                // Process # as a regular character (not used in this language)
                std::cerr << "\033[31m" << "DEBUG: Skipping unrecognized character: '#' (ASCII: " << (int)'#' << ")" << "\033[0m" << std::endl;
                continue;
            }
        }

        // Handle division operator /
        if (c == '/') {
            tokenPtr = new TOKEN;
            tokenPtr->type = lx_slash;
            tokenPtr->str_ptr = strdup("'/'");
            return tokenPtr;
        }

        // Handle string literals
        if (c == '"') {
            return get_string();
        }

        if (isalpha(c) || c == '_') {
            return get_id(std::string(1, c));
        }

        if (isdigit(c)) {
            tokenPtr = get_num(c);
            if(tokenPtr) return tokenPtr;
            else continue;
        }

        if (c == '-') {
            char nextChar = Fd->GetChar();
            if (isdigit(nextChar)) {
                Fd->UngetChar(nextChar);
                tokenPtr = get_num(c);
                if(tokenPtr) return tokenPtr;
                else continue;
            } else {
                Fd->UngetChar(nextChar);
                tokenPtr = new TOKEN;
                tokenPtr->type = lx_minus;
                tokenPtr->str_ptr = strdup("'-'");
                return tokenPtr;
            }
        }

        if (c == ';') {
            tokenPtr = new TOKEN;
            tokenPtr->type = lx_semicolon;
            tokenPtr->str_ptr = strdup("';'");
            return tokenPtr;
        }

        if (c == '+') {
            tokenPtr = new TOKEN;
            tokenPtr->type = lx_plus;
            tokenPtr->str_ptr = strdup("'+'");
            return tokenPtr;
        }

        if (c == '(') {
            tokenPtr = new TOKEN;
            tokenPtr->type = lx_Iparen;
            tokenPtr->str_ptr = strdup("'('");
            return tokenPtr;
        }

        if (c == ')') {
            tokenPtr = new TOKEN;
            tokenPtr->type = lx_rparen;
            tokenPtr->str_ptr = strdup("')'");
            return tokenPtr;
        }

        if (c == ':') {
            char nextChar = Fd->GetChar();
            if (nextChar == '=') {
                tokenPtr = new TOKEN;
                tokenPtr->type = lx_colon_eq;
                tokenPtr->str_ptr = strdup("':='");
                return tokenPtr;
            }
            Fd->UngetChar(nextChar);
            tokenPtr = new TOKEN;
            tokenPtr->type = Ix_colon;
            tokenPtr->str_ptr = strdup("':'");
            return tokenPtr;
        }

        if (c == '*') {
            tokenPtr = new TOKEN;
            tokenPtr->type = lx_star;
            tokenPtr->str_ptr = strdup("'*'");
            return tokenPtr;
        }

        if (c == '=') {
            tokenPtr = new TOKEN;
            tokenPtr->type = lx_eq;
            tokenPtr->str_ptr = strdup("'='");
            return tokenPtr;
        }

        if (c == '!') {
            nextChar = Fd->GetChar();
            if (nextChar == '=') {
                tokenPtr = new TOKEN;
                tokenPtr->type = lx_neq;
                tokenPtr->str_ptr = strdup("'!='");
                return tokenPtr;
            }
            Fd->UngetChar(nextChar);
        }

        if (c == '<') {
            nextChar = Fd->GetChar();
            if (nextChar == '=') {
                tokenPtr = new TOKEN;
                tokenPtr->type = lx_le;
                tokenPtr->str_ptr = strdup("'<='");
                return tokenPtr;
            }
            Fd->UngetChar(nextChar);
            tokenPtr = new TOKEN;
            tokenPtr->type = lx_lt;
            tokenPtr->str_ptr = strdup("'<'");
            return tokenPtr;
        }

        if (c == '>') {
            nextChar = Fd->GetChar();
            if (nextChar == '=') {
                tokenPtr = new TOKEN;
                tokenPtr->type = lx_ge;
                tokenPtr->str_ptr = strdup("'>='");
                return tokenPtr;
            }
            Fd->UngetChar(nextChar);
            tokenPtr = new TOKEN;
            tokenPtr->type = lx_gt;
            tokenPtr->str_ptr = strdup("'>'");
            return tokenPtr;
        }

        if (c == '.') {
            nextChar = Fd->GetChar();
            if (isdigit(nextChar)) {
                Fd->ReportError("Error: Invalid floating-point number format!");
                continue;
            } else {
                Fd->UngetChar(nextChar);
                tokenPtr = new TOKEN;
                tokenPtr->type = lx_dot;
                tokenPtr->str_ptr = strdup("'.'");
                return tokenPtr;
            }
        }

        if (c == '[') {
            tokenPtr = new TOKEN;
            tokenPtr->type = lx_lbracket;
            tokenPtr->str_ptr = strdup("'['");
            return tokenPtr;
        }

        if (c == ']') {
            tokenPtr = new TOKEN;
            tokenPtr->type = lx_rbracket;
            tokenPtr->str_ptr = strdup("']'");
            return tokenPtr;
        }

        if (c == ',') {
            tokenPtr = new TOKEN;
            tokenPtr->type = lx_comma;
            tokenPtr->str_ptr = strdup("','");
            return tokenPtr;
        }

        if (c == '{') {
            tokenPtr = new TOKEN;
            tokenPtr->type = lx_brac;
            tokenPtr->str_ptr = strdup("'{'");
            return tokenPtr;
        }

        if (c == '}') {
            tokenPtr = new TOKEN;
            tokenPtr->type = lx_brace;
            tokenPtr->str_ptr = strdup("'}'");
            return tokenPtr;
        }

        // Skip any other characters that might cause issues
        std::cerr << "\033[31m" << "DEBUG: Skipping unrecognized character: '" << c << "' (ASCII: " << (int)c << ")" << "\033[0m" << std::endl;
    }
}


