TARGET = tst_webappinstance

QT += network

include(../test_common.pri)

INCLUDEPATH += $$SRCDIR/browser

SOURCES += tst_webappinstance.cpp \
           $$SRCDIR/browser/webappinstance.cpp

HEADERS += $$SRCDIR/browser/webappinstance.h
