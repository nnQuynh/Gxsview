HEADERS += \
    $$PWD/cellcutter.hpp \
    $$PWD/geometryviewersettings.hpp \
    $$PWD/invalidpointswriter.hpp \
    $$PWD/lightinfo.hpp \
    $$PWD/opacityslider.hpp \
    $$PWD/planeinfo.hpp \
    geometryviewer/axisarrows.hpp \
    geometryviewer/bbcalculator.hpp \
    geometryviewer/camerainfo.hpp \
    geometryviewer/cellobject.hpp \
    geometryviewer/cell3dexporter.hpp \
    geometryviewer/customqvtkwidget.hpp \
    geometryviewer/geometryviewer.hpp \
    geometryviewer/mousevtkpicker.hpp \
    geometryviewer/namecomparefunc.hpp \
    geometryviewer/polyconstructor.hpp \
    geometryviewer/polypainter.hpp \
    geometryviewer/vtkinclude.hpp \
    geometryviewer/polydataalgo.hpp \


SOURCES += \
    $$PWD/cellcutter.cpp \
    $$PWD/geometryviewer.checkoverlapcells.cpp \
    $$PWD/geometryviewersettings.cpp \
    $$PWD/invalidpointswriter.cpp \
    $$PWD/lightinfo.cpp \
    $$PWD/opacityslider.cpp \
    $$PWD/planeinfo.cpp \
    geometryviewer/cellobject.cpp \
    geometryviewer/polyconstructor.cpp \
    geometryviewer/geometryviewer.cpp \
    geometryviewer/camerainfo.cpp \
    geometryviewer/namecomparefunc.cpp \
    geometryviewer/axisarrows.cpp \
    geometryviewer/bbcalculator.cpp \
    geometryviewer/geometryviewer.vtkeventhandler.cpp \
    geometryviewer/customqvtkwidget.cpp \
    geometryviewer/cell3dexporter.cpp \
    geometryviewer/polypainter.cpp \
    geometryviewer/polydataalgo.cpp \

FORMS += \
    $$PWD/geometryviewer.ui \





include(cellexportdialog/cellexportdialog.pri)
include(cellpane/cellpane.pri)
include(settingpane/settingpane.pri)
include(buttonbar/buttonbar.pri)
include(trajectorypane/trajectorypane.pri)

!contains(DEFINES, DISABLE_PANE_COLOR) {
    include(colorpane/colorpane.pri)
}


