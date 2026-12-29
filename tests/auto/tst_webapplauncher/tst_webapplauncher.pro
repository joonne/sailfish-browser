TARGET = tst_webapplauncher

include(../test_common.pri)

INCLUDEPATH += $$SRCDIR/webapplauncher $$SRCDIR/../common

SOURCES += tst_webapplauncher.cpp \
           $$SRCDIR/webapplauncher/webapplauncher.cpp \
           $$SRCDIR/../common/browserappinfo.cpp

HEADERS += $$SRCDIR/webapplauncher/webapplauncher.h \
           $$SRCDIR/../common/browserappinfo.h
