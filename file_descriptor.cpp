//#include "file_descriptor.h"

//FileDescriptor::FileDescriptor(const char* FileName) {
//    fp = fopen(FileName, "r");
//    if (!fp) {
//        std::cerr << "Error: Could not open file " << FileName << std::endl;
//        buffer = nullptr;
//        return;
//    }
//    file = strdup(FileName);
//    buf_size = BUFFER_SIZE;
//    buffer = new char[buf_size];
//    line_number = 1;
//    char_number = 0;
//}

//FileDescriptor::~FileDescriptor() {
//    Close();
//    if (file) free(file);
//    if (buffer) delete[] buffer;
//}

//char* FileDescriptor::GetCurrLine() {
//    if (!fp || feof(fp)) return nullptr;
//    char_number = 0;
//    if (fgets(buffer, buf_size, fp)) {
//        return buffer;
//    }
//    return nullptr;
//}

//char FileDescriptor::GetChar() {
//    if (!fp) return EOF;
//    return fgetc(fp);
//}

//void FileDescriptor::Close() {
//    if (fp && fp != stdin) {
//        fclose(fp);
//        fp = nullptr;
//    }
//}
//bool FileDescriptor::IsOpen() {
//    return fp != nullptr;
//}
//void FileDescriptor::UngetChar(char c) {
//    if (char_number > 0) {
//        char_number--;
//    }
//}

//void FileDescriptor::ReportError(const char* msg) {
//    std::cerr << "Error: \"" << msg << "\" on line " << line_number << " of " << file << std::endl;
//}
#include "file_descriptor.h"

FileDescriptor::FileDescriptor(const char* FileName) {
    if (!FileName) {
        std::cerr << "Error: Null file name provided!" << std::endl;
        fp = nullptr;
        buffer = nullptr;
        file = nullptr;
        return;
    }

    file = strdup(FileName);
    fp = fopen(file, "r");

    if (!fp) {
        std::cerr << "Error: Could not open file " << file << std::endl;
        buffer = nullptr;
        return;
    }

    buf_size = BUFFER_SIZE;
    buffer = new char[buf_size];
    line_number = 1;
    char_number = 0;
}

FileDescriptor::~FileDescriptor() {
    Close();
    if (file) free(file);
    if (buffer) delete[] buffer;
}

void FileDescriptor::Close() {
    if (fp && fp != stdin) {
        fclose(fp);
        fp = nullptr;
    }
}

char* FileDescriptor::GetFileName() {
    return file;
}

bool FileDescriptor::IsOpen() {
    return fp != nullptr;
}

char* FileDescriptor::GetCurrLine() {
    if (!fp || feof(fp)) return nullptr;

    char_number = 0;
    if (fgets(buffer, buf_size, fp)) {
        line_number++;
        return buffer;
    }
    return nullptr;
}

int FileDescriptor::GetLineNum() {
    return line_number;
}

int FileDescriptor::GetCharNum() {
    return char_number;
}

char FileDescriptor::GetChar() {
    if (!fp) return EOF;

    if (buffer[char_number] == '\0') {
        if (!GetCurrLine()) return EOF;
    }

    return buffer[char_number++];
}

void FileDescriptor::UngetChar(char c) {
    if (char_number > 0) {
        char_number--;
    }
}

void FileDescriptor::ReportError(const char* msg) {
    if (!buffer) {
        std::cerr << "\033[31m" << "Error: Buffer is empty, cannot report error!"<< "\033[0m"  << std::endl;
        return;
    }

    std::cerr << "\033[32m" ;
    std::cerr << buffer;// << std::endl;
     std::cerr<< "\033[0m";

    std::cerr << std::string(char_number - 1, ' ') << "^" << std::endl;

    std::cerr << "\033[31m" << "Error: \"" << msg << "\" on line " << line_number-1 <<" char num : "<<char_number<< " of " << file << "\033[0m" << std::endl;
    std::cerr<< std::endl;
}

