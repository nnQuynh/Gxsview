
include ($$PWD/../inputdata.pri)

HEADERS *= \
    $$PROJECT/core/io/input/mcnp/mcnpinput.hpp \
    $$PROJECT/core/io/input/mcnp/mcnpcards.hpp \
    $$PROJECT/core/io/input/mcnp/modecard.hpp \


SOURCES *= \
    $$PROJECT/core/io/input/mcnp/mcnpinput.cpp \
    $$PROJECT/core/io/input/mcnp/mcnpcards.cpp \
    $$PROJECT/core/io/input/mcnp/modecard.cpp \
