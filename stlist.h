#ifndef STLIST_H
#define STLIST_H

#include "stentry.h"

class STList {
private:
    int Counter;
    STEntry *Head;


public:
    STList();
    ~STList();

    STEntry* FindEntry(const char *name, bool fold_caseflag);
    bool AddEntry(const char *name, j_type type, bool fold_caseflag);
    void PrintAll(FILE *fp) const;
    int Count() const;
    void Clear();
};

#endif
