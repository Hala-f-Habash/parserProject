#ifndef STENTRY_H
#define STENTRY_H

#include <cstdio>
#include <cstring>

//#define MAX_IDENTIFIER_LENGTH 63
//#define DEFAULT_TABLE_SIZE 19


typedef enum {
    STE_NONE, STE_INT, STE_STRING, STE_FLOAT, STE_DOUBLE, STE_CHAR, STE_BOOLEAN, STE_ROUTINE,
} j_type;

static const char *j_type_STR[] = {
    "None", "int", "char*", "float", "double", "char", "boolean", "routine"
};

class STEntry {
public:
    char Name[64];
    j_type Type;
    STEntry *Next;

    STEntry();
    STEntry(const char *name, j_type type);
    const char* toString() const;
    void print(FILE *fp) const;
    static j_type getType(const char *str);
};

#endif
