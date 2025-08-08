#include "parser.h"
#include <iostream>
#include <cstring>

Parser::Parser(FileDescriptor* fd, SymbolTable* st) {
    symbolTable = st;
    scanner = new SCANNER(fd);
    currentToken = nullptr;
    getNextToken(); //scan for first token from scan in scanner
}

Parser::~Parser() {
    delete scanner;

}

void Parser::getNextToken() {
    currentToken = scanner->Scan();
}

bool Parser::match(LEXEME_TYPE expectedType) {
    if (currentToken && currentToken->type == expectedType) {
        getNextToken();
        return true;
    }
    return false;
}

void Parser::reportError(const char* message) {
    // Use the getter method to access the FileDescriptor
    scanner->GetFileDescriptor()->ReportError(message);
    throw std::runtime_error(message);
}

AST* Parser::parse() {//to start from S
    try {
        return parseProgram();
    } catch (const std::exception& e) {
        std::cerr << "Parse error: " << e.what() << std::endl;
        return nullptr;
    }
}

AST* Parser::parseProgram() {
    AST* result = nullptr;

    while (currentToken && currentToken->type != lx_eof) {//take decl =>program-><deecl-list>
        result = parseDecl();
        if (!result) {
            getNextToken();
        }
    }

    if (!currentToken) {
        return nullptr;
    }

    return make_ast_node(ast_eof);//reach end of file
}
/********************************************************************************************************************/

AST* Parser::parseDecl() { // check the first word in the declaration to know the type
    if (!currentToken) return nullptr;

    switch (currentToken->type) { //check var /constant/function/procedure
        case kw_var:
            return parseVarDecl();
        case kw_constant:
            return parseConstDecl();
        case kw_function:
        case kw_procedure:
            return parseRoutineDecl();
        default:
            return parseStatement();
    }
}

/********************************************************************************************************************/
AST* Parser::parseVarDecl() { //example:  var x: integer
    if (!match(kw_var)) {
        reportError("Expected 'var' keyword");
        return nullptr;
    }

    if (currentToken->type != lx_identifier) {//check that after (var)is identifier
        reportError("Expected identifier after 'var'");
        return nullptr;
    }

    char* varName = strdup(currentToken->str_ptr);//store identifier
    getNextToken();

    if (!match(Ix_colon)) {
        reportError("Expected ':' after variable name");
        return nullptr;
    }

    j_type varType; // j type contains the types , to follow (var id : ....)

    if (currentToken->type == kw_integer) {
        varType = STE_INT;
    } else if (currentToken->type == kw_boolean) {
        varType = STE_BOOLEAN;
    } else if (currentToken->type == kw_string) {
        varType = STE_STRING;
    } else if (currentToken->type == kw_float) {
        varType = STE_FLOAT;
    } else {
        reportError("Expected type after ':'");
        return nullptr;
    }

    getNextToken();

    if (!match(lx_semicolon)) {
        reportError("Expected ';' after variable declaration");
        return nullptr;
    } // done check the formula of variables declaration

    bool added = symbolTable->AddEntry(varName, varType);// id and type
    if(!added){
        reportError("redeclaration");
        return nullptr;
    }
    STEntry* entry = symbolTable->FindEntry(varName);// entry in ST

    return make_ast_node(ast_var_decl, entry, varType);//send the entry in ST (the var name founded, and the vartype)
}

/********************************************************************************************************************/

AST* Parser::parseConstDecl() {// constant id=4;
    if (!match(kw_constant)) {
        reportError("Expected 'constant' keyword");
        return nullptr;
    }

    if (currentToken->type != lx_identifier) {
        reportError("Expected identifier after 'constant'");
        return nullptr;
    }

    char* constName = strdup(currentToken->str_ptr);
    getNextToken();

    if (!match(lx_eq)) {
        reportError("Expected '=' after constant name");
        return nullptr;
    }

    if (currentToken->type != lx_integer) {
        reportError("Expected integer value for constant");
        return nullptr;
    }

    int constValue = currentToken->int_value;
    getNextToken();

    if (!match(lx_semicolon)) {
        reportError("Expected ';' after constant declaration");
        return nullptr;
    }

    bool added = symbolTable->AddEntry(constName, STE_INT);
    if(!added){
        reportError("redeclaration");
        return nullptr;
    }
    STEntry* entry = symbolTable->FindEntry(constName);

    // Create AST node
    return make_ast_node(ast_const_decl, entry, constValue);
}

/********************************************************************************************************************/

AST* Parser::parseRoutineDecl() {
    bool isFunction = (currentToken->type == kw_function);
    getNextToken();

    if (currentToken->type != lx_identifier) {
        reportError("Expected identifier after 'function' or 'procedure'");
        return nullptr;
    }

    char* routineName = strdup(currentToken->str_ptr);
    getNextToken();

    if (!match(lx_Iparen)) {
        reportError("Expected '(' after routine name");
        return nullptr;
    }

    symbolTable->enter_scope();

    // Parse formal list
    ste_list* formals = parseFormalList();

    if (!match(lx_rparen)) {
        reportError("Expected ')' after formal parameters");
        return nullptr;
    }

    j_type resultType = STE_NONE;

    // parse the function type
    if (isFunction) {
        if (!match(Ix_colon)) {
            reportError("Expected ':' after ')' in function declaration");
            return nullptr;
        }

        if (currentToken->type == kw_integer) {
            resultType = STE_INT;
        } else if (currentToken->type == kw_boolean) {
            resultType = STE_BOOLEAN;
        } else if (currentToken->type == kw_string) {
            resultType = STE_STRING;
        } else if (currentToken->type == kw_float) {
            resultType = STE_FLOAT;
        } else {
            reportError("Expected return type after ':'");
            return nullptr;
        }

        getNextToken();
    }

    bool added = symbolTable->AddEntry(routineName, STE_ROUTINE);
    if(!added){
        reportError("redeclaration");
        return nullptr;
    }
    STEntry* entry = symbolTable->FindEntry(routineName);

    // Parse routine block(body)
    AST* body = parseBlock();

    symbolTable->exit_scope();

    return make_ast_node(ast_routine_decl, entry, formals, resultType, body);
}

ste_list* Parser::parseFormalList() {
    if (currentToken->type == lx_rparen) {
        return nullptr;
    }

    ste_list* result = nullptr;

    do {
        if (currentToken->type != lx_identifier) {
            reportError("Expected parameter name");
            return nullptr;
        }

        char* paramName = strdup(currentToken->str_ptr);
        getNextToken();

        if (!match(Ix_colon)) {
            reportError("Expected ':' after parameter name");
            return nullptr;
        }

        j_type paramType;

        if (currentToken->type == kw_integer) {
            paramType = STE_INT;
        } else if (currentToken->type == kw_boolean) {
            paramType = STE_BOOLEAN;
        } else if (currentToken->type == kw_string) {
            paramType = STE_STRING;
        } else if (currentToken->type == kw_float) {
            paramType = STE_FLOAT;
        } else {
            reportError("Expected type after ':'");
            return nullptr;
        }

        getNextToken();

        bool added =symbolTable->AddEntry(paramName, paramType);
        if(!added){
            reportError("redeclaration");
            return nullptr;
        }
        STEntry* entry = symbolTable->FindEntry(paramName);

        result = cons_ste(entry, result);

    } while (match(lx_comma));

    return result;
}

AST* Parser::parseStatement() {
    if (!currentToken) return nullptr;

    switch (currentToken->type) {
        case lx_identifier:
            return parseAssignOrCallStmt();
        case kw_if:
            return parseIfStmt();
        case kw_while:
            return parseWhileStmt();
        case kw_for:
            return parseForStmt();
        case kw_read:
            return parseReadStmt();
        case kw_write:
            return parseWriteStmt();
        case kw_return:
            return parseReturnStmt();
        case kw_begin:
            return parseBlock();
        default:
            reportError("Expected statement");
            return nullptr;
    }
}

AST* Parser::parseAssignOrCallStmt() {
    if (currentToken->type != lx_identifier) {
            reportError("Expected identifier at start of assignment");
            return nullptr;
        }

        char* varName = strdup(currentToken->str_ptr);
        getNextToken();

        // Look up the variable in the symbol table
        STEntry* entry = symbolTable->FindEntry(varName);
        if (!entry) {
            reportError("Undeclared variable");
            return nullptr;
        }
    if (!currentToken) {
        reportError("Expected ':=' or '(' after identifier");
        return nullptr;
    }

    if (currentToken->type == lx_colon_eq) {
        // Assignment: id := expr
        getNextToken(); // consume ':='
        AST* expr = parseExpression();
        if (!match(lx_semicolon)) {
                reportError("Expected ';' after assignment");
                return nullptr;
            }
        return make_ast_node(ast_assign, entry, expr);
    } else if (currentToken->type == lx_Iparen) {
        // Function call: id(<arg_list>)
        return parseFunctionCall(entry);
    } else {
        reportError("Expected ':=' or '(' after identifier");
        return nullptr;
    }
}
AST* Parser::parseFunctionCall(STEntry* idToken) {
    if (currentToken->type != lx_Iparen) {
        reportError("Expected '(' in function call");
        return nullptr;
    }
    getNextToken(); // consume '('

    ast_list* args = nullptr;
    ast_list** current = &args; // pointer to the tail pointer

    if (currentToken->type != lx_rparen) {
        do {
            AST* expr = parseExpression();
            *current = cons_ast(expr, nullptr); // add to list
            current = &((*current)->tail);

            if (currentToken && currentToken->type == lx_comma) {
                getNextToken(); // consume ','
            } else {
                break;
            }
        } while (currentToken);
    }

    if (!currentToken || currentToken->type != lx_rparen) {
        reportError("Expected ')' at end of argument list");
        return nullptr;
    }

    getNextToken(); // consume ')'

    return make_ast_node(ast_call, idToken, args);
}

AST* Parser::parseIfStmt() {
    if (!match(kw_if)) {
        reportError("Expected 'if' keyword");
        return nullptr;
    }

    AST* predicate = parseExpression();

    if (!match(kw_then)) {
        reportError("Expected 'then' after if condition");
        return nullptr;
    }

    // Parse the consequent (then part)
    AST* consequent = nullptr;

    // single stmt or block after then
    if (currentToken->type == kw_begin) {
        consequent = parseBlock();
    } else {
        consequent = parseStatement();
    }

    AST* alternative = nullptr;
    if (match(kw_else)) {
        // Handle both single statements and blocks in the else clause
        if (currentToken->type == kw_begin) {
            alternative = parseBlock();
        } else {
            alternative = parseStatement();
        }
    }

    if (!match(kw_fi)) {
        reportError("Expected 'fi' to end if statement");
        return nullptr;
    }

    if (!match(lx_semicolon)) {
        reportError("Expected ';' after 'fi'");
        return nullptr;
    }

    return make_ast_node(ast_if, predicate, consequent, alternative);
}

AST* Parser::parseWhileStmt() {
    if (!match(kw_while)) {
        reportError("Expected 'while' keyword");
        return nullptr;
    }

    AST* predicate = parseExpression();

    if (!match(kw_do)) {
        reportError("Expected 'do' after while condition");
        return nullptr;
    }

    AST* body = nullptr;
    if (currentToken->type == kw_begin) {
        body = parseBlock();
    } else {
        body = parseStatement();
    }

    if (!match(kw_od)) {
        reportError("Expected 'od' to end while statement");
        return nullptr;
    }

    if (!match(lx_semicolon)) {
        reportError("Expected ';' after 'od'");
        return nullptr;
    }

    return make_ast_node(ast_while, predicate, body);
}

AST* Parser::parseForStmt() {
    if (!match(kw_for)) {
        reportError("Expected 'for' keyword");
        return nullptr;
    }

    if (currentToken->type != lx_identifier) {
        reportError("Expected identifier after 'for'");
        return nullptr;
    }

    char* varName = strdup(currentToken->str_ptr);
    getNextToken();

    // Look up the variable in the symbol table
    STEntry* entry = symbolTable->FindEntry(varName);
    if (!entry) {
        reportError("Undeclared variable");
        return nullptr;
    }

    if (!match(lx_colon_eq)) {
        reportError("Expected ':=' after for variable");
        return nullptr;
    }

    AST* lowerBound = parseExpression();

    if (!match(kw_to)) {
        reportError("Expected 'to' in for statement");
        return nullptr;
    }

    AST* upperBound = parseExpression();

    if (!match(kw_do)) {
        reportError("Expected 'do' in for statement");
        return nullptr;
    }

    AST* body = nullptr;
    if (currentToken->type == kw_begin) {
        body = parseBlock();
    } else {
        body = parseStatement();
    }

    if (!match(kw_od)) {
        reportError("Expected 'od' to end for statement");
        return nullptr;
    }

    if (!match(lx_semicolon)) {
        reportError("Expected ';' after 'od'");
        return nullptr;
    }

    return make_ast_node(ast_for, entry, lowerBound, upperBound, body);
}

AST* Parser::parseReadStmt() {
    if (!match(kw_read)) {
        reportError("Expected 'read' keyword");
        return nullptr;
    }

    if (!match(lx_Iparen)) {
        reportError("Expected '(' after 'read'");
        return nullptr;
    }

    if (currentToken->type != lx_identifier) {
        reportError("Expected identifier in read statement");
        return nullptr;
    }

    char* varName = strdup(currentToken->str_ptr);
    getNextToken();

    // Look up the variable in the symbol table
    STEntry* entry = symbolTable->FindEntry(varName);
    if (!entry) {
        reportError("Undeclared variable");
        return nullptr;
    }

    if (!match(lx_rparen)) {
        reportError("Expected ')' in read statement");
        return nullptr;
    }

    if (!match(lx_semicolon)) {
        reportError("Expected ';' after read statement");
        return nullptr;
    }

    return make_ast_node(ast_read, entry);
}

AST* Parser::parseWriteStmt() {
    if (!match(kw_write)) {
        reportError("Expected 'write' keyword");
        return nullptr;
    }

    if (!match(lx_Iparen)) {
        reportError("Expected '(' after 'write'");
        return nullptr;
    }

    if (currentToken->type != lx_identifier) {
        reportError("Expected identifier in write statement");
        return nullptr;
    }

    char* varName = strdup(currentToken->str_ptr);
    getNextToken();

    // find the variable if stored in st or not
    STEntry* entry = symbolTable->FindEntry(varName);
    if (!entry) {
        reportError("Undeclared variable");
        return nullptr;
    }

    if (!match(lx_rparen)) {
        reportError("Expected ')' in write statement");
        return nullptr;
    }

    if (!match(lx_semicolon)) {
        reportError("Expected ';' after write statement");
        return nullptr;
    }

    return make_ast_node(ast_write, entry);
}

AST* Parser::parseCallStmt() {
    if (currentToken->type != lx_identifier) {
        reportError("Expected procedure name");
        return nullptr;
    }

    char* procName = strdup(currentToken->str_ptr);
    getNextToken();

    // Look up the procedure in the symbol table
    STEntry* entry = symbolTable->FindEntry(procName);
    if (!entry) {
        reportError("Undeclared procedure");
        return nullptr;
    }

    if (!match(lx_Iparen)) {
        reportError("Expected '(' after procedure name");
        return nullptr;
    }

    // Parse argument list (simplified)
    ast_list* args = nullptr;

    if (currentToken->type != lx_rparen) {
        AST* arg = parseExpression();
        args = cons_ast(arg, args);

        while (match(lx_comma)) {
            arg = parseExpression();
            args = cons_ast(arg, args);
        }
    }

    if (!match(lx_rparen)) {
        reportError("Expected ')' after arguments");
        return nullptr;
    }

    if (!match(lx_semicolon)) {
        reportError("Expected ';' after procedure call");
        return nullptr;
    }

    return make_ast_node(ast_call, entry, args);
}

AST* Parser::parseReturnStmt() {
    if (!match(kw_return)) {
        reportError("Expected 'return' keyword");
        return nullptr;
    }

    if (!match(lx_Iparen)) {
        reportError("Expected '(' after 'return'");
        return nullptr;
    }

    AST* expr = parseExpression();

    if (!match(lx_rparen)) {
        reportError("Expected ')' after return expression");
        return nullptr;
    }

    if (!match(lx_semicolon)) {
        reportError("Expected ';' after return statement");
        return nullptr;
    }

    return make_ast_node(ast_return, expr);
}

AST* Parser::parseBlock() {
    if (!match(kw_begin)) {
        reportError("Expected 'begin' keyword");
        return nullptr;
    }

    symbolTable->enter_scope();

    // Parse local variable declarations
    ste_list* vars = nullptr;
    while (currentToken && currentToken->type == kw_var) {
        AST* varDecl = parseVarDecl();
        if (varDecl) {
            // Get the variable name from the AST node
            STEntry* entry = varDecl->f.a_var_decl.name;
            if (entry) {
                vars = cons_ste(entry, vars);
            }
        }
    }

    // Parse statements
    ast_list* stmts = nullptr;
    while (currentToken && currentToken->type != kw_end) {
        AST* stmt = parseStatement();
        if (stmt) {
            stmts = cons_ast(stmt, stmts);
        }
    }

    if (!match(kw_end)) {
        reportError("Expected 'end' to close block");
        return nullptr;
    }

    if (!match(lx_semicolon)) {
        reportError("Expected ';' after 'end'");
        return nullptr;
    }

    // Exit the scope for local variables
    symbolTable->exit_scope();

    return make_ast_node(ast_block, vars, stmts);
}


AST* Parser::parseExpression() {
    return parseOrExpression();
}

AST* Parser::parseOrExpression() {
    AST* left = parseAndExpression();

    while (currentToken && currentToken->type == kw_or) {
        getNextToken();
        AST* right = parseAndExpression();
        left = make_ast_node(ast_or, left, right);
    }

    return left;
}

AST* Parser::parseAndExpression() {
    AST* left = parseEqualityExpression();

    while (currentToken && currentToken->type == kw_and) {
        getNextToken();
        AST* right = parseEqualityExpression();
        left = make_ast_node(ast_and, left, right);
    }

    return left;
}

AST* Parser::parseEqualityExpression() {
    AST* left = parseRelationalExpression();

    while (currentToken && (currentToken->type == lx_eq || currentToken->type == lx_neq)) {
        LEXEME_TYPE op = currentToken->type;
        getNextToken();
        AST* right = parseRelationalExpression();

        if (op == lx_eq)
            left = make_ast_node(ast_eq, left, right);
        else
            left = make_ast_node(ast_neq, left, right);
    }

    return left;
}

AST* Parser::parseRelationalExpression() {
    AST* left = parseSimpleExpression();

    while (currentToken && (currentToken->type == lx_lt || currentToken->type == lx_le ||
                            currentToken->type == lx_gt || currentToken->type == lx_ge)) {
        LEXEME_TYPE op = currentToken->type;
        getNextToken();
        AST* right = parseSimpleExpression();

        switch (op) {
            case lx_lt: left = make_ast_node(ast_lt, left, right); break;
            case lx_le: left = make_ast_node(ast_le, left, right); break;
            case lx_gt: left = make_ast_node(ast_gt, left, right); break;
            case lx_ge: left = make_ast_node(ast_ge, left, right); break;
            default: break;
        }
    }

    return left;
}

AST* Parser::parseSimpleExpression() {
    AST* left = parseTerm();

    while (currentToken && (currentToken->type == lx_plus || currentToken->type == lx_minus)) {
        LEXEME_TYPE op = currentToken->type;
        getNextToken();
        AST* right = parseTerm();

        if (op == lx_plus)
            left = make_ast_node(ast_plus, left, right);
        else
            left = make_ast_node(ast_minus, left, right);
    }

    return left;
}

AST* Parser::parseTerm() {
    AST* left = parseFactor();

    while (currentToken && (currentToken->type == lx_star || currentToken->type == lx_slash)) {
        LEXEME_TYPE op = currentToken->type;
        getNextToken();
        AST* right = parseFactor();

        if (op == lx_star)
            left = make_ast_node(ast_times, left, right);
        else
            left = make_ast_node(ast_divide, left, right);
    }

    return left;
}

AST* Parser::parseFactor() {
    if (!currentToken) {
        reportError("Unexpected end of input");
        return nullptr;
    }

    switch (currentToken->type) {
        case lx_identifier: {
            char* varName = strdup(currentToken->str_ptr);
            getNextToken();

            // Look up the variable in the symbol table
            STEntry* entry = symbolTable->FindEntry(varName);
            if (!entry) {
                reportError("Undeclared variable");
                return nullptr;
            }

            return make_ast_node(ast_var, entry);
        }

        case lx_integer: {
            int value = currentToken->int_value;
            getNextToken();
            return make_ast_node(ast_integer, value);
        }

        case lx_float: {
            float value = currentToken->float_value;
            getNextToken();
            return make_ast_node(ast_float, value);
        }

        case lx_string: {
            char* value = strdup(currentToken->str_ptr);
            getNextToken();
            return make_ast_node(ast_string, value);
        }

        case kw_true: {
            getNextToken();
            return make_ast_node(ast_boolean, 1);
        }

        case kw_false: {
            getNextToken();
            return make_ast_node(ast_boolean, 0);
        }

        case lx_Iparen: {
            getNextToken();
            AST* expr = parseExpression();

            if (!match(lx_rparen)) {
                reportError("Expected ')'");
                return nullptr;
            }

            return expr;
        }

        case kw_not: {
            getNextToken();
            return make_ast_node(ast_not, parseFactor());
        }

        case lx_minus: {
            getNextToken();
            return make_ast_node(ast_uminus, parseFactor());
        }

        default:
            reportError("Unexpected token in expression");
            return nullptr;
    }
}

