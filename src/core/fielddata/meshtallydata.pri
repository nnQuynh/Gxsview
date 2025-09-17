
include ($$PROJECT/core/io/input/phits/phitsmeshtallyfile.pri)
include ($$PROJECT/core/fielddata/meshtallyheader.pri)

HEADERS *= \
    $$PROJECT/core/fielddata/meshtallydata.hpp \
    $$PROJECT/core/fielddata/abstractmeshfieldvalues.hpp \
    $$PROJECT/core/fielddata/xyzmeshtallydata.hpp \
    $$PROJECT/core/utils/system_utils.hpp \
    $$PROJECT/core/utils/file_utils.hpp \
    $$PROJECT/core/io/input/mcnp/mcnpmeshtallyfile.hpp \
    $$PROJECT/core/io/input/common/commoncards.hpp \

SOURCES *= \
    $$PROJECT/core/fielddata/meshtallydata.cpp \
    $$PROJECT/core/fielddata/abstractmeshfieldvalues.cpp \
    $$PROJECT/core/fielddata/xyzmeshtallydata.cpp \
    $$PROJECT/core/utils/system_utils.cpp \
    $$PROJECT/core/utils/file_utils.cpp \
    $$PROJECT/core/io/input/mcnp/mcnpmeshtallyfile.cpp \
    $$PROJECT/core/io/input/common/commoncards.cpp \
