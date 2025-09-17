QT += testlib
QT -= gui

CONFIG += qt console warn_on depend_includepath testcase
CONFIG -= app_bundle

TEMPLATE = app
TARGET = tst_cgviewdatatest

include ($$PWD/../../../../testconfig.pri)

SOURCES +=  tst_cgview.cpp   createtestfile.cpp \
    $$PWD/../../../../../core/io/input/cgview/cgviewdata.cpp \
    $$PWD/../../../../../core/utils/message.cpp \
    $$PWD/../../../../../core/utils/system_utils.cpp \
    $$PWD/../../../../../core/utils/string_utils.cpp \
    $$PWD/../../../../../core/utils/file_utils.cpp \
    $$PWD/../../../../../core/utils/numeric_utils.cpp \
    $$PWD/../../../../../core/physics/physconstants.cpp \
    $$PWD/../../../../../core/io/input/pict/csta.cpp \


HEADERS +=  createtestfile.hpp \
    $$PWD/../../../../../core/io/input/cgview/cgviewdata.hpp \
    $$PWD/../../../../../core/utils/message.hpp \
    $$PWD/../../../../../core/utils/system_utils.hpp \
    $$PWD/../../../../../core/utils/string_utils.hpp \
    $$PWD/../../../../../core/utils/file_utils.hpp \
    $$PWD/../../../../../core/utils/numeric_utils.hpp \
    $$PWD/../../../../../core/physics/physconstants.hpp \
    $$PWD/../../../../../core/io/input/pict/csta.hpp \
