QT += testlib
QT -= gui

CONFIG += qt console warn_on depend_includepath testcase
CONFIG -= app_bundle
DEFINES += USE_CSGJS

TEMPLATE = app


include ($$PWD/../../../../testconfig.pri)
include ($$PWD/../../../../../core/formula/logical/lpolynomial.pri)
include ($$PWD/../../../../../core/geometry/surface/surface.pri)
include ($$PWD/../../../../../core/geometry/surface/surfacemap.pri)
include ($$PWD/../../../../../core/geometry/surface/plane.pri)
include ($$PWD/../../../../../core/geometry/surface/sphere.pri)
include ($$PWD/../../../../../core/geometry/surface/cylinder.pri)
include ($$PWD/../../../../../core/geometry/surface/cone.pri)
include ($$PWD/../../../../../core/geometry/surface/torus.pri)
include ($$PWD/../../../../../component/csgjs-cpp/csgjs.pri)

SRCS +=



SOURCES *=  tst_createcsgmodel.cpp \
    $$PWD/../../../../../core/geometry/surf_utils.cpp \
    $$PROJECT/core/geometry/surface/quadricbs/quadricbs_utils.cpp \
    $$PROJECT/core/geometry/surface/quadricbs/bs_ellipsoid.cpp \
    $$PROJECT/core/geometry/surface/quadricbs/bs_ellipticalcone.cpp \
    $$PROJECT/core/geometry/surface/quadricbs/bs_ellipticcylinder.cpp \
    $$PROJECT/core/geometry/surface/quadricbs/bs_ellipticparaboloid.cpp \
    $$PROJECT/core/geometry/surface/quadricbs/bs_emptyorwholespace.cpp \
    $$PROJECT/core/geometry/surface/quadricbs/bs_hyperboliccylinder.cpp \
    $$PROJECT/core/geometry/surface/quadricbs/bs_hyperbolicparaboloid.cpp \
    $$PROJECT/core/geometry/surface/quadricbs/bs_hyperboloid1.cpp \
    $$PROJECT/core/geometry/surface/quadricbs/bs_hyperboloid2.cpp \
    $$PROJECT/core/geometry/surface/quadricbs/bs_intersectiongplanes.cpp \
    $$PROJECT/core/geometry/surface/quadricbs/bs_paraboliccylinder.cpp \
    $$PROJECT/core/geometry/surface/quadricbs/bs_parallelplanes.cpp \
    $$PROJECT/core/geometry/surface/quadricbs/bs_plane.cpp \
    $$PROJECT/core/geometry/surface/quadriccsg/csg_ellipsoid.cpp \
    $$PROJECT/core/geometry/surface/quadriccsg/csg_hyperboloid1.cpp \
    $$PROJECT/core/geometry/surface/quadriccsg/csg_ellipticalcone.cpp \
    $$PROJECT/core/geometry/surface/quadriccsg/csg_hyperboloid2.cpp \
    $$PROJECT/core/geometry/surface/quadriccsg/csg_ellipticcylinder.cpp \
    $$PROJECT/core/geometry/surface/quadriccsg/csg_ellipticparaboloid.cpp \
    $$PROJECT/core/geometry/surface/quadriccsg/csg_hyperboliccylinder.cpp \
    $$PROJECT/core/geometry/surface/quadriccsg/csg_hyperbolicparaboloid.cpp \
    $$PROJECT/core/geometry/surface/quadriccsg/csg_intersectingplanes.cpp \
    $$PROJECT/core/geometry/surface/quadriccsg/csg_paraboliccylinder.cpp \
    $$PROJECT/core/geometry/surface/quadriccsg/csg_parallelplanes.cpp \
    $$PROJECT/core/geometry/surface/quadriccsg/csg_plane.cpp \
    $$PROJECT/core/math/math_utils.cpp \

HEADERS *= \
    $$PWD/../../../../../core/geometry/surf_utils.hpp \
    $$PROJECT/core/geometry/surface/quadricbs/quadricbs_utils.hpp \
    $$PROJECT/core/geometry/surface/quadricbs/bs_ellipsoid.hpp \
    $$PROJECT/core/geometry/surface/quadricbs/bs_ellipticalcone.hpp \
    $$PROJECT/core/geometry/surface/quadricbs/bs_ellipticcylinder.hpp \
    $$PROJECT/core/geometry/surface/quadricbs/bs_ellipticparaboloid.hpp \
    $$PROJECT/core/geometry/surface/quadricbs/bs_emptyorwholespace.hpp \
    $$PROJECT/core/geometry/surface/quadricbs/bs_hyperboliccylinder.hpp \
    $$PROJECT/core/geometry/surface/quadricbs/bs_hyperbolicparaboloid.hpp \
    $$PROJECT/core/geometry/surface/quadricbs/bs_hyperboloid1.hpp \
    $$PROJECT/core/geometry/surface/quadricbs/bs_hyperboloid2.hpp \
    $$PROJECT/core/geometry/surface/quadricbs/bs_intersectiongplanes.hpp \
    $$PROJECT/core/geometry/surface/quadricbs/bs_paraboliccylinder.hpp \
    $$PROJECT/core/geometry/surface/quadricbs/bs_parallelplanes.hpp \
    $$PROJECT/core/geometry/surface/quadricbs/bs_plane.hpp \
    $$PROJECT/core/geometry/surface/quadriccsg/csg_ellipsoid.hpp \
    $$PROJECT/core/geometry/surface/quadriccsg/csg_hyperboloid1.hpp \
    $$PROJECT/core/geometry/surface/quadriccsg/csg_ellipticalcone.hpp \
    $$PROJECT/core/geometry/surface/quadriccsg/csg_hyperboloid2.hpp \
    $$PROJECT/core/geometry/surface/quadriccsg/csg_ellipticcylinder.hpp \
    $$PROJECT/core/geometry/surface/quadriccsg/csg_ellipticparaboloid.hpp \
    $$PROJECT/core/geometry/surface/quadriccsg/csg_hyperboliccylinder.hpp \
    $$PROJECT/core/geometry/surface/quadriccsg/csg_hyperbolicparaboloid.hpp \
    $$PROJECT/core/geometry/surface/quadriccsg/csg_intersectingplanes.hpp \
    $$PROJECT/core/geometry/surface/quadriccsg/csg_paraboliccylinder.hpp \
    $$PROJECT/core/geometry/surface/quadriccsg/csg_parallelplanes.hpp \
    $$PROJECT/core/geometry/surface/quadriccsg/csg_plane.hpp \
    $$PROJECT/core/math/math_utils.hpp \
