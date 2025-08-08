TEMPLATE = app
CONFIG += console c++11
CONFIG -= app_bundle
CONFIG -= qt

SOURCES += main.cpp \
    ast.cpp \
    file_descriptor.cpp \
    scanner.cpp \
    stable.cpp \
    stlist.cpp \
    parser.cpp

HEADERS += \
    ast.h \
    file_descriptor.h \
    scanner.h \
    stable.h \
    stentry.h \
    stlist.h \
    parser.h

DISTFILES += \
    test_input.n23

