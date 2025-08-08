#ifndef SCANNER_H
#define SCANNER_H

#include "file_descriptor.h"
#include <string>

typedef enum {
    lx_identifier, lx_integer, lx_string, lx_float, lx_colon_eq,  lx_semicolon, lx_eof,

    /* Keywords */
    kw_program, kw_var, kw_constant, kw_integer, kw_boolean, kw_string, kw_float,
    kw_true, kw_false, kw_if, kw_fi, kw_then, kw_else, kw_while, kw_do, kw_od,
    kw_and, kw_or, kw_read, kw_write, kw_for, kw_from, kw_to, kw_by, kw_function,
    kw_procedure, kw_return, kw_not, kw_begin, kw_end,

    /*operators*/
    lx_Iparen, lx_rparen, lx_lbracket, lx_rbracket,
    Ix_colon, lx_dot, lx_comma, Ix_colon_eq,
    lx_plus, lx_minus, lx_star, lx_slash,
    lx_eq, lx_neq, lx_lt, lx_le, lx_gt, lx_ge,lx_brac,lx_brace,

    /* Special token for comments - not returned to parser */
    lx_comment

} LEXEME_TYPE;

struct TOKEN {
    LEXEME_TYPE type;

    int int_value;           // Integer values
    float float_value; // Float values
    char* str_ptr;     // Strings or Identifiers
    //char str[64];

};

class SCANNER {
public:
    SCANNER(FileDescriptor* fd);
    TOKEN* Scan();

    // Add getter for Fd to allow access from Parser
    FileDescriptor* GetFileDescriptor() { return Fd; }

private:
    FileDescriptor* Fd;
    static bool isKeyword(const char* word, LEXEME_TYPE &type);
    TOKEN* get_id(const std::string& cc);
    char nextChar;
    char current;
    TOKEN* get_int();
    TOKEN* get_string();
    void skip_comments();
    void skip_line_comment();
    bool isDelimiter(char c);
    bool isCharArrayEmpty(const char arr[]);
    bool isValidChar(char c);
    TOKEN* get_num(char firstChar);
};

#endif
