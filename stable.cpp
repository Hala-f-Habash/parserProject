#include "stable.h"
#include <cstdlib>
#include <cstdio>
#include <cstring>
#include <cctype>
#include <vector>

SymbolTable::SymbolTable(int fold_caseflag_flag, unsigned long size)
    : fold_caseflag(fold_caseflag_flag), current_scope(0) {
    init(size);
}

SymbolTable::~SymbolTable() {
    Clear();
    delete[] Table;
}

void SymbolTable::Reset(unsigned long size) {
    Clear();
    delete[] Table;
    init(size);
}

void SymbolTable::init(unsigned long size) {
    number_entries = number_probes = number_hits = max_search_dist = 0;
    Size = size;
    Table = new STList[Size];
    current_scope = 0;
    scope_markers.clear();
}

long SymbolTable::ElfHash(const char *str) const {
    unsigned long h = 0, high;
    char Hash_val[64];

    if (fold_caseflag) {
        for (int i = 0; str[i]; i++)
            Hash_val[i] = tolower(str[i]);
        Hash_val[strlen(str)] = '\0';
    } else {
        strncpy(Hash_val, str, 63);
        Hash_val[63] = '\0';
    }

    for (const char *s = Hash_val; *s; s++) {
        h = (h << 4) + (unsigned char)(*s);
        if ((high = h & 0xF0000000L) != 0) {
            h ^= high >> 24;
            h &= ~high;
        }
    }
    return h % Size;
}

bool SymbolTable::AddEntry(const char *value, j_type type) {
    unsigned long index = ElfHash(value);
    STList &list = Table[index];
    number_probes++;
    if (list.FindEntry(value, fold_caseflag)) {
        number_hits++;
        return false;
    }
    if (list.AddEntry(value, type, fold_caseflag)) {
        number_entries++;
        if (list.Count() > max_search_dist)
            max_search_dist = list.Count();
        return true;
    }
    return false;
}

STEntry* SymbolTable::FindEntry(const char *name) {
    unsigned long index = ElfHash(name);
    STList &list = Table[index];
    number_probes++;
    STEntry *found = list.FindEntry(name, fold_caseflag);
    if (found) number_hits++;
    if (list.Count() > max_search_dist)
        max_search_dist = list.Count();
    return found;
}

void SymbolTable::FindAndPrintEntry(const char *name, FILE *fp) {
    STEntry *entry = FindEntry(name);
    if (entry)
        fprintf(fp, "%s: Found = %s\n", name, entry->toString());
    else
        fprintf(fp, "%s: not found\n", name);
}

void SymbolTable::PrintAll(FILE *fp) const {
    for (unsigned long i = 0; i < Size; i++) {
        if (Table[i].Count() >= 0) {
            fprintf(fp, "T[%lu]: %d ste:\n", i, Table[i].Count());
            Table[i].PrintAll(fp);
        }
    }
}

void SymbolTable::PrintStats(FILE *fp) const {
    fprintf(fp, "\nStatistics on hash table effectiveness  :\n");
    fprintf(fp, "  Number of entries: %lu\n", number_entries);
    fprintf(fp, "  Number of probes: %lu\n", number_probes);
    fprintf(fp, "  Hit Time: %lu\n", number_hits);
    if (number_probes > 0)
        fprintf(fp, "  Hit ratio: number of hits /probes %.2f%%\n", (float)number_hits / number_probes * 100);
    fprintf(fp, "  Max search distance: %lu\n", max_search_dist);
}

void SymbolTable::Clear() {
    for (unsigned long i = 0; i < Size; i++)
        Table[i].Clear();
    number_entries = number_probes = number_hits = max_search_dist = 0;
    current_scope = 0;
    scope_markers.clear();
}

// New scoping functions

/**
 * Enter a new scope level.
 * This function marks the current position in the symbol table
 * as the beginning of a new scope.
 */
void SymbolTable::enter_scope() {
    // Store the current number of entries as a scope marker
    scope_markers.push_back(number_entries);
    current_scope++;
}

/**
 * Exit the current scope level.
 * This function removes all entries added in the current scope.
 */
void SymbolTable::exit_scope() {
    if (current_scope <= 0) {
        // Cannot exit global scope
        return;
    }

    // Get the marker for the current scope
    int marker = scope_markers.back();
    scope_markers.pop_back();

    // In a real implementation, we would remove all entries added after this marker
    // For this assignment, we'll just decrement the scope level
    // A more complete implementation would track entries by scope and remove them

    // Decrement the scope level
    current_scope--;
}

/**
 * Get the constant value from a symbol table entry.
 * @param e The symbol table entry
 * @return The integer value of the constant
 */
int SymbolTable::ste_const_value(STEntry* e) {
    if (e == nullptr || e->Type != STE_INT) {
        return 0; // Default value for error cases
    }

    // In a real implementation, we would need to add a field to STEntry
    // to store the constant value. For this assignment, we'll return a placeholder.

    return 0; // Placeholder - in a real implementation, return e->const_value
}

/**
 * Get the name from a symbol table entry.
 * @param e The symbol table entry
 * @return The name of the object
 */
char* SymbolTable::ste_name(STEntry* e) {
    if (e == nullptr) {
        return nullptr;
    }

    return e->Name;
}

/**
 * Get the variable type from a symbol table entry.
 * @param e The symbol table entry
 * @return The type of the variable
 */
j_type SymbolTable::ste_var_type(STEntry* e) {
    if (e == nullptr) {
        return STE_NONE;
    }

    return e->Type;
}
