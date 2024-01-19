INCLUDEPATH += -I $$PWD/

HEADERS += \
    $$PWD/global-define.h \
    $$PWD/upmpreprocessor.h \

SOURCES += \
    $$PWD/upmpreprocessor.cpp

PKGCONFIG += gsettings-qt   \
