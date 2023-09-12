QT       += core dbus x11extras
QT       -= gui
greaterThan(QT_MAJOR_VERSION, 4): QT += widgets
include($$PWD/../common/common.pri)
TARGET = ukui-powermanagement-service
TEMPLATE = app

CONFIG += console c++11 link_pkgconfig
CONFIG -= app_bundle

LIBS += -lukui-log4qt -lpci

DESTDIR = .
INCLUDEPATH += .
DEFINES += MODULE_NAME=\\\"pm\\\"
inst1.files += conf/org.ukui.powermanagement.service
inst1.path = /usr/share/dbus-1/system-services/
inst2.files += conf/org.ukui.powermanagement.conf
inst2.path = /etc/dbus-1/system.d/

target.source += $$TARGET
target.path = /usr/bin
INSTALLS += \
    target \
    inst1 \
    inst2 \

HEADERS += \
    brightness-control/brightnessnode.h \
    dev-power-control/devpowercontrol.h \
    powerconfig.h \
    sysdbusregister.h \
    dev-power-control/devicepowerinfo.h \
    dev-power-control/i2cdevice.h \
    dev-power-control/pcidevice.h \
    dev-power-control/satadevice.h \

SOURCES += \
    brightness-control/brightnessnode.cpp \
    dev-power-control/devpowercontrol.cpp \
    main.cpp \
    powerconfig.cpp \
    sysdbusregister.cpp \
    dev-power-control/devicepowerinfo.cpp \
    dev-power-control/i2cdevice.cpp \
    dev-power-control/pcidevice.cpp \
    dev-power-control/satadevice.cpp \

