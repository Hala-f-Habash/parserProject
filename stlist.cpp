#include "stlist.h"
#include <cstring>
#include <cctype>

//size of array of types now equal 8
#define TYPE_SIZE 8

STEntry::STEntry() : Type(STE_NONE), Next(nullptr) {
    Name[0] = '\0';
}

STEntry::STEntry(const char *name, j_type type) : Type(type), Next(nullptr) {
    strncpy(Name, name, 63);
    Name[63] = '\0';
}

const char* STEntry::toString() const {
    static char str[128];
    if (Type < STE_NONE || Type >= TYPE_SIZE)
        snprintf(str, sizeof(str), "(%s,InvalidType)", Name);
    else
        snprintf(str, sizeof(str), "(%s,%s)", Name, j_type_STR[Type]);
    return str;
}

void STEntry::print(FILE *fp) const {
    fprintf(fp, "%s", toString());
}

j_type STEntry::getType(const char *str) {
    for (int i = 0; i < 8; i++) {
        if (strcmp(j_type_STR[i], str) == 0)
            return static_cast<j_type>(i);
    }
    return STE_NONE;
}

// STList constructor and methods
STList::STList() : Counter(0), Head(nullptr) {}

STList::~STList() {
    Clear();
}


STEntry* STList::FindEntry(const char *name, bool fold_caseflag) {
    STEntry* current = Head;
    while (current) {
        if ((fold_caseflag && strcasecmp(current->Name, name) == 0) ||
            (!fold_caseflag && strcmp(current->Name, name) == 0))
            return current;
        current = current->Next;
    }
    return nullptr;
}

bool STList::AddEntry(const char *name, j_type type, bool fold_caseflag) {
    if (FindEntry(name, fold_caseflag) != nullptr) return false;
    STEntry *newEntry = new STEntry(name, type);
    newEntry->Next = Head;
    Head = newEntry;
    Counter++;
    return true;
}

void STList::PrintAll(FILE *fp) const {
    STEntry *current = Head;
    while (current != nullptr) {
        current->print(fp);
        fprintf(fp, "\n");
        current = current->Next;
    }
}

int STList::Count() const {
    return Counter;
}

void STList::Clear() {
    while (Head != nullptr) {
        STEntry *temp = Head;
        Head = Head->Next;
        delete temp;
    }
    Counter = 0;
}

