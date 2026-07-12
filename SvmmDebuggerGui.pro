QT       += core gui

greaterThan(QT_MAJOR_VERSION, 4): QT += widgets

CONFIG += c++11
#CONFIG += debug
TEMPLATE=lib
# You can make your code fail to compile if it uses deprecated APIs.
# In order to do so, uncomment the following line.
#DEFINES += QT_DISABLE_DEPRECATED_BEFORE=0x060000    # disables all the APIs deprecated before Qt 6.0.0

SOURCES += \
    cpuwidget.cpp \
    disassemblyscrollhandler.cpp \
    ipportform.cpp \
    main.cpp \
    mainwindow.cpp

HEADERS += \
    SvmmRegisters.h \
    cpuwidget.h \
    disassemblyscrollhandler.h \
    ipportform.h \
    mainwindow.h

FORMS += \
    cpuwidget.ui \
    ipportform.ui \
    mainwindow.ui

# Default rules for deployment.
qnx: target.path = /tmp/$${TARGET}/bin
else: unix:!android: target.path = /opt/$${TARGET}/bin
!isEmpty(target.path): INSTALLS += target

RESOURCES +=
