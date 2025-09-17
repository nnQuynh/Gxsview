QT += testlib
QT -= gui

CONFIG += qt console warn_on depend_includepath testcase
CONFIG -= app_bundle

TEMPLATE = app

include ($$PWD/../../../../testconfig.pri)


HEADERS += \
    $$PWD/../../../../../core/geometry/cell/track.hpp \
    $$PWD/../../../../../core/utils/numeric_utils.hpp \


SOURCES +=  tst_testtrack.cpp \
    $$PWD/../../../../../core/geometry/cell/track.cpp \
    $$PWD/../../../../../core/utils/numeric_utils.cpp \
