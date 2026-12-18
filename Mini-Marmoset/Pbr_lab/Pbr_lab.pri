INCLUDEPATH += $$quote($$PWD)

HEADERS += $$quote($$PWD/PbrLab.h)

SOURCES += $$quote($$PWD/PbrLab.cpp)

DISTFILES += \
    $$PWD/shaders/cubemap.frag \
    $$PWD/shaders/cubemap.vert \
    $$PWD/shaders/pbr.vert \
    $$PWD/shaders/pbr.frag \
    $$PWD/shaders/light.vert \
    $$PWD/shaders/light.frag \
    $$PWD/shaders/skybox.frag \
    $$PWD/shaders/skybox.vert
