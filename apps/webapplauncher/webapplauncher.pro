TEMPLATE = app
TARGET = webapp-launcher

QT = core dbus network

include(../../defaults.pri)

INCLUDEPATH += $$PWD/../../common $$PWD/../browser

SOURCES += main.cpp \
    webapplauncher.cpp \
    webapplauncherservice.cpp \
    ../../common/browserappinfo.cpp \
    ../browser/webappinstance.cpp

HEADERS += webapplauncher.h \
    webapplauncherservice.h \
    ../../common/browserappinfo.h \
    ../browser/webappinstance.h

target.path = /usr/libexec/sailfish-browser
INSTALLS += target
