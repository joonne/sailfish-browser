TARGET = tst_webappmanifest

include(../test_common.pri)

INCLUDEPATH += $$SRCDIR/../common

SOURCES += tst_webappmanifest.cpp \
           $$SRCDIR/../common/webappmanifest.cpp

HEADERS += $$SRCDIR/../common/webappmanifest.h
