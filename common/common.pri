INCLUDEPATH += -I $$PWD/

HEADERS += \
    $$PWD/UKUIGSettings/ukui-qgsettings.h   \
    $$PWD/UKUIGSettings/qconftype.h


SOURCES += \
    $$PWD/UKUIGSettings/ukui-qgsettings.cpp   \
    $$PWD/UKUIGSettings/qconftype.cpp

PKGCONFIG += gsettings-qt   \
             glib-2.0 \
             gio-2.0
