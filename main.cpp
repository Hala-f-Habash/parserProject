#include "parser.h"
#include "scanner.h"
#include "stable.h"
#include "ast.h"
#include <iostream>
#include <cstdio>

// Function to get a descriptive name for an AST node type
const char* get_ast_type_name(AST_type type) {
    switch (type) {
        case ast_var_decl:
            return "Variable Declaration";
        case ast_const_decl:
            return "Constant Declaration";
        case ast_routine_decl:
            return "Routine Declaration";
        case ast_assign:
            return "Assignment Statement";
        case ast_if:
            return "If Statement";
        case ast_while:
            return "While Loop";
        case ast_for:
            return "For Loop";
        case ast_read:
            return "Read Statement";
        case ast_write:
            return "Write Statement";
        case ast_call:
            return "Procedure Call";
        case ast_return:
            return "Return Statement";
        case ast_block:
            return "Block Statement";
        case ast_var:
            return "Variable Reference";
        case ast_integer:
            return "Integer Literal";
        case ast_float:
            return "Float Literal";
        case ast_string:
            return "String Literal";
        case ast_boolean:
            return "Boolean Literal";
        case ast_plus:
            return "Addition Expression";
        case ast_minus:
            return "Subtraction Expression";
        case ast_times:
            return "Multiplication Expression";
        case ast_divide:
            return "Division Expression";
        case ast_eq:
            return "Equal Comparison";
        case ast_neq:
            return "Not Equal Comparison";
        case ast_lt:
            return "Less Than Comparison";
        case ast_le:
            return "Less Than or Equal Comparison";
        case ast_gt:
            return "Greater Than Comparison";
        case ast_ge:
            return "Greater Than or Equal Comparison";
        case ast_and:
            return "Logical AND";
        case ast_or:
            return "Logical OR";
        case ast_not:
            return "Logical NOT";
        case ast_uminus:
            return "Unary Minus";
        case ast_eof:
            return "End of File";
        default:
            return "Unknown AST Node";
    }
}

int main(int argc, char* argv[]) {
    // Hardcoded file path
    const char* testFilePath = "C:\\Users\\Dell\\Desktop\\NNU\\Compiler\\assignments\\assignment4\\ParserProject\\ParserProject\\test_input.n23";

    // Create file descriptor
    FileDescriptor* fd = new FileDescriptor(testFilePath);
    if (!fd->IsOpen()) {
        std::cerr << "Error: Could not open file " << testFilePath << std::endl;
        return 1;
    }

    std::cout << "Parsing file: " << testFilePath << std::endl;

    // Create symbol table
    SymbolTable* st = new SymbolTable();

    // Create parser
    Parser* parser = new Parser(fd, st);

    try {
        // Parse declarations one by one
        while (true) {
            AST* decl = parser->parseDecl();
            if (!decl) break;  // End of file or error

            if (decl->type == ast_eof) {
                std::cout << "\nEnd of file reached." << std::endl;
                break;
            }

            // Get descriptive name for the AST node type
            const char* typeName = get_ast_type_name(decl->type);

            //std::cout << "\n AST for " << typeName << ":" << std::endl;
            // Use the built-in print_ast_node function with correct signature
            print_ast_node(stdout, decl);
            std::cout << "" << std::endl;
        }

        std::cout << "\nParsing completed successfully!" << std::endl;
    } catch (const std::exception& e) {
        std::cerr << "Error occurred during parsing: " << e.what() << std::endl;
    }

    // Clean up
    delete parser;
    delete st;
    delete fd;

    std::cout << "\nPress <RETURN> to close this window..." << std::endl;
    getchar();

    return 0;
}
