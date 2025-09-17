


VERSION_STRING="2024.03.15"

isEmpty(VTK_MAJOR_VER) VTK_MAJOR_VER = 9.2
isEmpty(VTK_MINOR_VER) VTK_MINOR_VER = 5
isEmpty(MP) MP = tbb

CONFIG += utf8


CONFIG(release, debug|release): DEFINES += NO_DEBUG_OUT  # リリース時には debugメッセージ非表示
 DEFINES += NEXT_RELEASE  # 次期リリース機能を有効にする。




















DEFINES += WORKAROUND_VTKBUG5057
DEFINES += WORKAROUND_VTKBUG_CUBEAXES_SEGV_WITH_SHADOW
















































!equals(PWD, $${OUT_PWD}) {
    DEFINES += SHADOW_BUILD
}


DEFINES += ENABLE_GUI


contains(DEFINES, CREATE_PHITSVIEW) {
   # To create phits customed source and binary. DISABLE TAB_INPUT, TAB_2DVIEW, TAB_XSVIEW and set target as "phitsview"
    DEFINES += DISABLE_TAB_INPUT  # DISABLE input editor
    DEFINES += DISABLE_TAB_2DVIEW # DISABLE 2DViewer
    DEFINES += DISABLE_TAB_XSVIEW # DISABLE XSViewer
    DEFINES += DISABLE_PANE_COLOR # DISABLE color pane in 3Dviewer.
    DEFINES += INP_AS_PHITS # .inpをphits入力として扱う(フラグがなければAUTO判定)
}

!contains(DEFINES, DISABLE_PANE_TRAJECTORY) {
    QT += multimedia
}




include(geometryviewer/geometryviewer.pri)
!contains(DEFINES, DISABLE_TAB_2DVIEW) {include(sectionalviewer/sectionalviewer.pri)}
!contains(DEFINES, DISABLE_TAB_XSVIEW) {
    include(xsviewer/xsviewer.pri)
    DEFINES += DIRECTUSE_LIBACEXS
    LIBACEXS_DIR = ../component/libacexs/
    LIBACEXS_SRCDIR = $$LIBACEXS_DIR/libsrc # AceXSLib
    include ($$LIBACEXS_DIR/libacexs.pri)
} else {
    DEFINES += NO_ACEXS # Reading xs is disabled because reading ace files without viewer has no sense.
}
!contains(DEFINES, DISASBLE_TAB_INPUT) {include(inputviewer/inputviewer.pri)}


SOURCES += \
    config/detailedcolordialog.cpp \
    config/gradation.cpp \
    config/guiconfig.cpp \
    config/guiconfigdialog.cpp \
    guimain.cpp \
    io/fileconverter.cpp \
    io/texturereader.cpp \
    languages.cpp \
    logcontroller.cpp \
    loghighlighter.cpp \
    mainwindow.cpp \
    memoryindicator.cpp \
    myapplication.cpp \
    option/guioption.cpp \
    settings.cpp \
    subdialog/fontselectdialog.cpp \
    subdialog/licensedialog.cpp \
    subdialog/messagebox.cpp \
    subdialog/systeminfodialog.cpp \
    simulationobject.cpp \
    tabitem.cpp \
    utils/guiutils.cpp \
    utils/font_utils.cpp \
    utils/winfont_utils.cpp \
    utils/linfont_utils.cpp \
    utils/macfont_utils.cpp \


HEADERS  += \
    config/detailedcolordialog.hpp \
    config/gradation.hpp \
    config/guiconfig.hpp \
    config/guiconfigdialog.hpp \
    guiglobals.hpp \
    io/fileconverter.hpp \
    io/texturereader.hpp \
    languages.hpp \
    logcontroller.hpp \
    loghighlighter.hpp \
    mainwindow.hpp \
    memoryindicator.hpp \
    myapplication.hpp \
    option/guioption.hpp \
    qvtkopenglwrapperwidget.hpp \
    settings.hpp \
    simulationobject.hpp \
    subdialog/fontselectdialog.hpp \
    subdialog/licensedialog.hpp \
    subdialog/messagebox.hpp \
    subdialog/systeminfodialog.hpp \
    tabitem.hpp \
    verticaltabwidget.hpp \
    utils/guiutils.hpp \
    utils/font_utils.hpp \
    utils/winfont_utils.hpp \
    utils/linfont_utils.hpp \
    utils/macfont_utils.hpp \

FORMS    += \
    config/detailedcolordialog.ui \
    config/guiconfigdialog.ui \
    logcontroller.ui \
    mainwindow.ui \
    memoryindicator.ui \
    subdialog/fontselectdialog.ui \
    subdialog/licensedialog.ui \
    subdialog/systeminfodialog.ui \


contains(DEFINES, ENABLE_TCP) {
    QT += network
    message("TCP is enabled")
    SOURCES += \
        io/commandclass.cpp \
        io/commandexecutor.cpp \
        io/tcpcommunicator.cpp

    HEADERS += \
        io/commandclass.hpp \
        io/commandexecutor.hpp \
        io/tcpcommunicator.hpp
}

PROJECT = ..
include($$PROJECT/core/core.pri)



include(../component/vtk/vtkCustom.pri)

lessThan(VTK_MAJOR_VER, 9) {
    include("vtk8.pri")
} else {
    include("vtk9.pri")
}



isEmpty(VTK_LIB_DIR) {
isEmpty(VTK_INC_DIR) {


    BUILD_MODE=release
    CONFIG(debug,debug|release) {BUILD_MODE=debug}
    win32{
        # compiler
        COMPILER=msvc # MSVC 64bit
        !contains(QMAKE_TARGET.arch, x86_64) {COMPILER=msvc32} # MSVC 32bit
		VTK_LIB_DIR = C:\vtk\vtk$${VTK_MAJOR_VER}.$${VTK_MINOR_VER}.$${MP}.$${BUILD_MODE}.$${COMPILER}/lib
		VTK_BIN_DIR = C:\vtk\vtk$${VTK_MAJOR_VER}.$${VTK_MINOR_VER}.$${MP}.$${BUILD_MODE}.$${COMPILER}/bin
        VTK_INC_DIR = C:\vtk\vtk$${VTK_MAJOR_VER}.$${VTK_MINOR_VER}.$${MP}.$${BUILD_MODE}.$${COMPILER}/include/vtk-$$VTK_MAJOR_VER
    }
    unix{
        VTK_INC_DIR=/opt/vtk/vtk$${VTK_MAJOR_VER}.$${VTK_MINOR_VER}.$${MP}.$${BUILD_MODE}/include/vtk-$$VTK_MAJOR_VER
        VTK_LIB_DIR=/opt/vtk/vtk$${VTK_MAJOR_VER}.$${VTK_MINOR_VER}.$${MP}.$${BUILD_MODE}/lib
    }
    #warning("\""$$VTK_DIR"\""" is set to VTK_DIR since it is not specified on the qmake command line.")
}
}  # end isEmpty VTK_LIB_DIR nor VTK_LIB_DIR



QT       += core gui widgets
TEMPLATE = app
CONFIG += c++17
CONFIG +=sdk_no_version_check

DEFINES += VERSION_STR_MAKE=$${VERSION_STRING}

TARGET = gxsview
contains(DEFINES, CREATE_PHITSVIEW) {
    TARGET = phig3d
    win32:RC_ICONS += resources/logo/phig3d_logo.ico
    macx:ICON = resources/logo/phig3d_logo.icns
} else {
    win32:RC_ICONS += resources/logo/gxsview_logo.ico
    macx:ICON = resources/logo/gxsview_logo.icns
}

CONFIG(debug,debug|release) {
    TARGET   = $${TARGET}.debug
    unix{
        }

} else {
    TARGET   = $$TARGET
}
DEFINES += TARGET_MAKE=$$TARGET

target.path = ../tests/bin/
INSTALLS += target


RESOURCES += \
    resources/css/darkorange/darkorangestyle.qrc \
    resources/css/qdarkstyle/qdarkstyle.qrc \
    resources/lang/languages.qrc \
    resources/icon/icons.qrc \
    resources/logo/logo.qrc

DEFINES += DISABLE_VTK_WARNING
DEFINES += QT_DEPRECATED_WARNINGS
DEFINES += QT_NO_VERSION_TAGGING
LIBS += -L$$VTK_LIB_DIR
INCLUDEPATH += ../  $$VTK_INC_DIR


win32{
	QMAKE_CXXFLAGS += /utf-8 /wd4503 /wd4267
	LIBS += -lAdvapi32 -lOpengl32
	LIBS += -L$$VTK_BIN_DIR
        LIBS += -LC:\tbb\lib -ltbb
	!lessThan(VTK_MAJOR_VER, 9) {LIBS += -lUser32 -lgdi32 -lWs2_32 -lPsapi -lDbghelp}
}

unix:{
    QMAKE_LFLAGS += "-Wl,-rpath,$$VTK_LIB_DIR"
}


unix:!macx {
    LIBS += -lfontconfig
	# gcc7 requires libstdc++fs
    linux-g++ {
        lessThan(QMAKE_GCC_MAJOR_VERSION, 8) {
            message("GCC former than 8 requires libstdc++fs")
            LIBS += -lstdc++fs
        }
    }
}

macx {
    INCLUDEPATH += /usr/local/include
    LIBS += -L/usr/local/lib
    INCLUDEPATH += /opt/homebrew/include
    LIBS += -L/opt/homebrew/lib
    LIBS += -L/opt/tbb/tbb.release/lib
    QMAKE_CXX=/usr/bin/clang++
    QMAKE_CC=/usr/bin/clang
    QMAKE_MACOSX_DEPLOYMENT_TARGET=10.15
    QMAKE_APPLE_DEVICE_ARCHS=$$QMAKE_HOST.arch
    QMAKE_INFO_PLIST = resources/macos/$$TARGET/Info.plist
} # end mac




CONFIG(release, release|debug) {
    message("REAL_TARGET:$${TARGET}")
    message("REAL_VERSION:$${VERSION_STRING}")
}

message("VTK_LIB="$${VTK_LIB_DIR})
message("VTK_INC="$${VTK_INC_DIR})
DEFINES += NO_DEBUG_OUT
