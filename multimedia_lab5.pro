QT       += core gui multimedia
greaterThan(QT_MAJOR_VERSION, 4): QT += widgets

CONFIG += c++17

# You can make your code fail to compile if it uses deprecated APIs.
# In order to do so, uncomment the following line.
#DEFINES += QT_DISABLE_DEPRECATED_BEFORE=0x060000    # disables all the APIs deprecated before Qt 6.0.0

SOURCES += \
    equalizerwidget.cpp \
    main.cpp \
    mainwindow.cpp \
    processedaudiosource.cpp \
    wavewidget.cpp

HEADERS += \
    equalizerwidget.h \
    mainwindow.h \
    processedaudiosource.h \
    wavewidget.h

FORMS += \
    equalizerwidget.ui \
    mainwindow.ui

TRANSLATIONS += \
    multimedia_lab5_ru_RU.ts
CONFIG += lrelease
CONFIG += embed_translations

# Default rules for deployment.
qnx: target.path = /tmp/$${TARGET}/bin
else: unix:!android: target.path = /opt/$${TARGET}/bin
!isEmpty(target.path): INSTALLS += target

# ==========================================
# JUCE Configuration
# ==========================================

INCLUDEPATH += $$PWD/JUCE/modules

DEFINES += JUCE_GLOBAL_MODULE_SETTINGS_INCLUDED=1 \
           JUCE_MODULE_AVAILABLE_juce_core=1 \
           JUCE_MODULE_AVAILABLE_juce_dsp=1

SOURCES += $$PWD/JUCE/modules/juce_core/juce_core.cpp
SOURCES += $$PWD/JUCE/modules/juce_core/juce_core_CompilationTime.cpp
SOURCES += $$PWD/JUCE/modules/juce_events/juce_events.cpp
SOURCES += $$PWD/JUCE/modules/juce_data_structures/juce_data_structures.cpp
SOURCES += $$PWD/JUCE/modules/juce_audio_basics/juce_audio_basics.cpp
SOURCES += $$PWD/JUCE/modules/juce_audio_formats/juce_audio_formats.cpp
SOURCES += $$PWD/JUCE/modules/juce_audio_devices/juce_audio_devices.cpp
SOURCES += $$PWD/JUCE/modules/juce_dsp/juce_dsp.cpp

win32 {
    LIBS += -lole32 \
            -loleaut32 \
            -lshell32 \
            -luser32 \
            -lgdi32 \
            -ladvapi32 \
            -lwinmm \
            -limm32 \
            -lversion
}

# ==========================================
# RNNoise Configuration
# ==========================================

win32:LIBS += -lWs2_32

