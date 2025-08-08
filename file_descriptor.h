#ifndef FILE_DESCRIPTOR_H
#define FILE_DESCRIPTOR_H

#include <iostream>
#include <cstdio>
#include <cstring>
#include <cstdlib>

#define BUFFER_SIZE 512

class FileDescriptor {
private:
    FILE* fp;
    int line_number;
    int char_number;
    int buf_size;
    char* buffer;
    char* file;

public:
    FileDescriptor(const char* FileName);
    ~FileDescriptor();
    void Close();
    char* GetFileName();
    bool IsOpen();
    char* GetCurrLine();
    int GetLineNum();
    int GetCharNum();
    //int GetCurrLine();
    char GetChar();
    void UngetChar(char c);
    void ReportError(const char* msg);
};

#endif
