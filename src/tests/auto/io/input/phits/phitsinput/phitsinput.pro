QT += testlib
QT -= gui

CONFIG += qt console warn_on depend_includepath testcase
CONFIG -= app_bundle

TEMPLATE = app


include ($$PWD/../../../../../testconfig.pri)
include ($$PWD/../../../../../../core/io/input/phits/phitsinput.pri)

SOURCES +=  tst_phitsinputtest.cpp
