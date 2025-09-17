QT += testlib
QT -= gui

CONFIG += qt console warn_on depend_includepath testcase
CONFIG -= app_bundle

TEMPLATE = app

include ($$PWD/../../../testconfig.pri)

SOURCES +=  tst_meshtallydata.cpp

include ($$PWD/../../../../core/fielddata/meshtallydata.pri)

HEADERS += \


SOURCES += \
