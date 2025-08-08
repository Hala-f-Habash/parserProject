#ifndef SYMBOLTABLE_H
#define SYMBOLTABLE_H

#include "stlist.h"
#include <vector>

//#define DEFAULT_TABLE_SIZE 19

class SymbolTable {
private:
    unsigned long Size;
    STList *Table;
    int fold_caseflag;
    unsigned long number_entries, number_probes, number_hits, max_search_dist;
    std::vector<int> scope_markers; // Tracks the start of each scope level
    int current_scope; // Current scope level (0 = global)

    void init(unsigned long size);
    long ElfHash(const char *str) const;

public:
    SymbolTable(int fold_caseflag_flag = 1, unsigned long size = 19);
    ~SymbolTable();

    void Reset(unsigned long size);
    bool AddEntry(const char *name, j_type type);
    STEntry* FindEntry(const char *name);
    void FindAndPrintEntry(const char *name, FILE *fp);
    void PrintAll(FILE *fp) const;
    void Clear();
    void PrintStats(FILE *fp = stdout) const;

    // Scoping functions
    void enter_scope(); // Enter a new scope
    void exit_scope(); // Exit the current scope

    // Helper functions for AST module
    static int ste_const_value(STEntry* e);
    static char* ste_name(STEntry* e);
    static j_type ste_var_type(STEntry* e);
};

char getRandChar(bool isFirst = false);
void getRandIdentifier(char *str, j_type &type);
int getIdentifier(FILE *fp, char *str, j_type &type);

#endif
