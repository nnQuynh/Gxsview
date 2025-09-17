!QUADRIC_PRI{
QUADRIC_PRI=1


include ($$PWD/surface.pri)

HEADERS *= \
    $$PROJECT/core/geometry/surface/quadric.hpp \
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


SOURCES *= \
    $$PROJECT/core/geometry/surface/quadric.cpp \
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

}
