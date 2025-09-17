QT       += core gui

greaterThan(QT_MAJOR_VERSION, 4): QT += widgets

CONFIG += c++17

win32{
	QMAKE_CXXFLAGS += /utf-8 /wd4503 /wd4267
        LIBS += -lOpenGL32
}


INCLUDEPATH += ../

SOURCES += \
    checkgllicensedialog.cpp \
    checkglmessagecatalogue.cpp \
    checkglwindow.cpp \
    customopenglwidget.cpp \
    main.cpp \
    ../gui/utils/guiutils.cpp \
    ../core/utils/string_utils.cpp \
    ../core/utils/system_utils.cpp \
    ../core/utils/system_memutils.cpp

HEADERS += \
    checkgllicensedialog.hpp \
    checkglmessagecatalogue.hpp \
    checkglwindow.hpp \
    customopenglwidget.hpp \
    ../gui/utils/guiutils.hpp \
    ../core/utils/string_utils.hpp \
    ../core/utils/system_utils.hpp \
    ../core/utils/system_memutils.hpp

FORMS += \
    checkgllicensedialog.ui \
    checkglwindow.ui

TRANSLATIONS += \
    checkGL_ja_JP.ts

macx {
    INCLUDEPATH += /usr/local/include
    LIBS += -L/usr/local/lib
    INCLUDEPATH += /opt/homebrew/include
    LIBS += -L/opt/homebrew/lib
    QMAKE_APPLE_DEVICE_ARCHS=$$QMAKE_HOST.arch
} # end mac


# Default rules for deployment.
qnx: target.path = /tmp/$${TARGET}/bin
else: unix:!android: target.path = /opt/$${TARGET}/bin
!isEmpty(target.path): INSTALLS += target
