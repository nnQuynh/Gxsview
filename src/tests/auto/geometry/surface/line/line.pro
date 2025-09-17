QT += testlib
QT -= gui

CONFIG += qt console warn_on depend_includepath testcase
CONFIG -= app_bundle

TEMPLATE = app

include ($$PWD/../../../../testconfig.pri)
include ($$PWD/../../../../../core/geometry/surface/line.pri)

SOURCES +=  tst_test_line.cpp \
           $$PWD/../../../../../core/utils/numeric_utils.cpp \
