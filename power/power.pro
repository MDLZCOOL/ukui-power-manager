QT       += widgets dbus gui core
TEMPLATE = lib
CONFIG   += plugin

TARGET = $$qtLibraryTarget(power)
DESTDIR = ../..
target.path = $$[QT_INSTALL_LIBS]/ukui-control-center
INSTALLS += target

INCLUDEPATH += \
               $$PROJECT_ROOTDIR \
               /usr/include/ukcc/interface \
            /usr/include/ukcc/widgets \
            /usr/include/ukcc      



LIBS     += -L$$[QT_INSTALL_LIBS] -lgsettings-qt6 -lupower-glib -lukcc

CONFIG +=  \
          link_pkgconfig \
          c++11

PKGCONFIG += gsettings-qt6 \
             gio-2.0 \
             gio-unix-2.0 \
             upower-glib \
             kysdk-qtwidgets \
             kysdk-sysinfo

FORMS +=

HEADERS += \
        power.h \
        powermacrodata.h\
        interface.h


SOURCES += \
    power.cpp\

TRANSLATIONS += \
    translations/zh_CN.ts \
    translations/bo_CN.ts \
    translations/zh_HK.ts \
    translations/en_US.ts \
    translations/ug.ts \
    translations/ky.ts \
    translations/kk.ts \
    translations/mn.ts \
    translations/tr.ts 

QM_FILES_INSTALL_PATH = /usr/share/ukui-power-manager/power/translations/

# CONFIG += lrelase not work for qt5.6, add those from lrelease.prf for compatibility
qtPrepareTool(QMAKE_LRELEASE, lrelease)
lrelease.name = lrelease
lrelease.input = TRANSLATIONS
lrelease.output = ${QMAKE_FILE_IN_BASE}.qm
lrelease.commands = $$QMAKE_LRELEASE ${QMAKE_FILE_IN} -qm ${QMAKE_FILE_OUT}
lrelease.CONFIG = no_link
QMAKE_EXTRA_COMPILERS += lrelease
PRE_TARGETDEPS += compiler_lrelease_make_all

for (translation, TRANSLATIONS) {
    translation = $$basename(translation)
    QM_FILES += $$OUT_PWD/$$replace(translation, \\..*$, .qm)
}
qm_files.files = $$QM_FILES
qm_files.path = $$QM_FILES_INSTALL_PATH
qm_files.CONFIG = no_check_exist
INSTALLS += qm_files

DEFINES += QM_FILES_INSTALL_PATH='\\"$${QM_FILES_INSTALL_PATH}\\"'

