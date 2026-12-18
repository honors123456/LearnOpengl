TEMPLATE = app
TARGET = Mini-Marmoset

HEADERS += $$quote($$PWD/stb_image.h)
SOURCES += $$quote($$PWD/main.cpp) \
    stb_image_impl.cpp

INCLUDEPATH += $$quote($$PWD)

QT += quick qml gui quickcontrols2
CONFIG += c++17 warn_on
CONFIG -= console app_bundle

win32: RC_ICONS = $$quote($$PWD/assets/icons/mini-marmoset.ico)

DISTFILES += \
    $$quote($$PWD/ui/qmldir) \
    $$files($$PWD/ui/*.qml) \
    AGENTS.md README.md docs/ROADMAP.md docs/PRODUCT.md docs/DESIGN.md

QML_IMPORT_PATH += $$quote($$PWD/ui)
External = $$quote($$PWD/External)
Eigen = $$quote($$PWD/Eigen)

INCLUDEPATH += $$External/include
INCLUDEPATH += $$Eigen/include


CONFIG(debug, debug|release) {
    LAB_BUILD_VARIANT = debug
} else {
    LAB_BUILD_VARIANT = release
}

win32-msvc: QMAKE_CXXFLAGS += /execution-charset:utf-8

DESTDIR = $$PWD/bin
LAB_BUILD_DIR = $$PWD/build/qmake/$$LAB_BUILD_VARIANT
OBJECTS_DIR = $$LAB_BUILD_DIR/obj
MOC_DIR = $$LAB_BUILD_DIR/moc
RCC_DIR = $$LAB_BUILD_DIR/rcc
UI_DIR = $$LAB_BUILD_DIR/ui
win32-msvc {
    QMAKE_LFLAGS += /PDB:$$quote($$LAB_BUILD_DIR/Mini-Marmoset.pdb)
    QMAKE_LFLAGS += /ILK:$$quote($$LAB_BUILD_DIR/Mini-Marmoset.ilk)
}

RESOURCES += $$quote($$PWD/ui/workbench.qrc)
include($$PWD/Shader/Shader.pri)
include($$PWD/Logging/Logging.pri)
include($$PWD/Geometry/Geometry.pri)

include($$PWD/Pbr_lab/Pbr_lab.pri)
include($$PWD/Deferred_lab/Deferred_lab.pri)
include($$PWD/Ssao_lab/Ssao_lab.pri)
include($$PWD/Gpu_lab/Gpu_lab.pri)
include($$PWD/Shadow_lab/Shadow_lab.pri)
include($$PWD/Profile_lab/Profile_lab.pri)
