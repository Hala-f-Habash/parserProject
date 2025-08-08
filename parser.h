#ifndef PARSER_H
#define PARSER_H

#include <stdexcept>
#include "scanner.h"
#include "stable.h"
#include "ast.h"

class Parser {
public:  // Changed from private to public
    SCANNER* scanner;
    SymbolTable* symbolTable;
    TOKEN* currentToken;

    void getNextToken();
    bool match(LEXEME_TYPE expectedType);
    void reportError(const char* message);

    // Recursive descent parsing methods
    AST* parseProgram();
    AST* parseDecl();  // Now public
    AST* parseVarDecl();
    AST* parseConstDecl();
    AST* parseRoutineDecl();
    AST* parseFormalParams();
    AST* parseType();
    AST* parseStatement();
    AST* parseAssignStmt();
    AST* parseIfStmt();
    AST* parseWhileStmt();
    AST* parseForStmt();
    AST* parseReadStmt();
    AST* parseWriteStmt();
    AST* parseCallStmt();
    AST* parseReturnStmt();
    AST* parseBlock();
    AST* parseExpression();

       AST* parseOrExpression();
       AST* parseAndExpression();
       AST* parseEqualityExpression();
       AST* parseRelationalExpression();
       AST* parseSimpleExpression();
       AST* parseTerm();
       AST* parseFactor();
       AST* parseAssignOrCallStmt();
       AST* parseFunctionCall(STEntry* id);

    ste_list* parseFormalList();

public:
    Parser(FileDescriptor* fd, SymbolTable* st);
    ~Parser();

    // Main parsing method
    AST* parse();
};

#endif
