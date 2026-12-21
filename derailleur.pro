QT       += core gui network
QT       += gui-private

greaterThan(QT_MAJOR_VERSION, 4): QT += widgets

CONFIG += c++17

# MSVC build speedups
win32-msvc*: QMAKE_CFLAGS += -MP
win32-msvc*: QMAKE_CXXFLAGS += -MP
win32-msvc*: CONFIG += precompile_header
win32-msvc*: PRECOMPILED_HEADER = derailleur_pch.h

# Get git version as string
GIT_HASH = $$system(git -C $$PWD rev-parse --short HEAD)
isEmpty(GIT_HASH): GIT_HASH = unknown
DEFINES += DR_GIT_HASH=$$GIT_HASH
GIT_HASH_FULL = $$system(git -C $$PWD rev-parse HEAD)
isEmpty(GIT_HASH_FULL): GIT_HASH_FULL = unknown
DEFINES += DR_GIT_HASH_FULL=$$GIT_HASH_FULL

# QRetro
DEFINES += QRETRO_INTERNAL
CONFIG += QRETRO_CONFIG_NO_GAMEPAD
CONFIG += QRETRO_CONFIG_NO_LOCATION
CONFIG += QRETRO_CONFIG_NO_MIDI
CONFIG += QRETRO_CONFIG_NO_SENSORS
CONFIG += QRETRO_CONFIG_NO_SYSTEMINFO
include(QRetro/QRetro.pri)

# Mario Party 64 unpacker/repacker
INCLUDEPATH += $$PWD/partystuffer/include
SOURCES += \
    partystuffer/src/audio.c \
    partystuffer/src/character_name.c \
    partystuffer/src/codec.c \
    partystuffer/src/engine.c \
    partystuffer/src/library.c \
    partystuffer/src/runtime.c \
    partystuffer/src/util.c
HEADERS += \
    partystuffer/include/partystuffer.h

# Classics Live memory search + inspector, without the CL web service
DEFINES += CL_HAVE_NETWORK=0 CL_HAVE_EDITOR=1
include(classicslive-integration/classicslive-integration.pri)

SOURCES += \
    DrChallenge.cpp \
    DrDebug.cpp \
    DrDebugCore.cpp \
    DrDownloader.cpp \
    DrGuest.cpp \
    DrGuestList.cpp \
    DrHost.cpp \
    DrHostPicker.cpp \
    DrInputStore.cpp \
    DrLogger.cpp \
    DrMinigameFilter.cpp \
    DrNetplay.cpp \
    DrNetplayWidget.cpp \
    DrOverlay.cpp \
    DrPaths.cpp \
    DrRandom.cpp \
    DrSettings.cpp \
    DrSettingsPage.cpp \
    DrStartup.cpp \
    DrToolWindow.cpp \
    QRetroInputBackendShared.cpp \
    retro/DrRetro.cpp \
    retro/DrRetroDolphin.cpp \
    hosts/DrHostDolphin.cpp \
    hosts/DrHostRetro.cpp \
    hosts/DrHosts.cpp \
    hosts/impl/MarioParty1Host.cpp \
    hosts/impl/MarioParty2Host.cpp \
    hosts/impl/MarioParty3Host.cpp \
    hosts/impl/MarioParty4Host.cpp \
    hosts/impl/MarioParty5Host.cpp \
    hosts/impl/MarioParty6Host.cpp \
    hosts/impl/MarioParty7Host.cpp \
    hosts/impl/MarioParty8Host.cpp \
    hosts/impl/MarioPartyDSHost.cpp \
    hosts/impl/MarioPartyGcnHost.cpp \
    hosts/impl/MarioPartyN64Host.cpp \
    hosts/impl/SonicShuffleHand.cpp \
    hosts/impl/SonicShuffleHost.cpp \
    guests/DrGuestDolphin.cpp \
    guests/DrGuestGcn.cpp \
    guests/DrGuestRetro.cpp \
    guests/DrGuestWii.cpp \
    guests/DrGuests.cpp \
    guests/impl/BanjoTooie.cpp \
    guests/impl/ConkersBadFurDay.cpp \
    guests/impl/DonkeyKong64.cpp \
    guests/impl/DrMario64.cpp \
    guests/impl/DrRobotniksMeanBeanMachine.cpp \
    guests/impl/FamilyParty30GreatGames.cpp \
    guests/impl/ImaginePartyBabyz.cpp \
    guests/impl/Kirby64.cpp \
    guests/impl/KirbyAirRide.cpp \
    guests/impl/MarioGolf.cpp \
    guests/impl/MarioKart64.cpp \
    guests/impl/MarioKartDoubleDash.cpp \
    guests/impl/MarioKartWii.cpp \
    guests/impl/MarioParty1.cpp \
    guests/impl/MarioParty2.cpp \
    guests/impl/MarioParty3.cpp \
    guests/impl/MarioParty4.cpp \
    guests/impl/MarioParty5.cpp \
    guests/impl/MarioParty6.cpp \
    guests/impl/MarioParty7.cpp \
    guests/impl/MarioParty8.cpp \
    guests/impl/MarioParty9.cpp \
    guests/impl/MarioPartyAdvance.cpp \
    guests/impl/MarioPartyE.cpp \
    guests/impl/MarioPartyGcn.cpp \
    guests/impl/MarioPartyN64.cpp \
    guests/impl/MarioSuperstarBaseball.cpp \
    guests/impl/MarioTennis.cpp \
    guests/impl/MaryKateAndAshleySweet16LicensedToDrive.cpp \
    guests/impl/PokemonStadium.cpp \
    guests/impl/PokemonStadium2.cpp \
    guests/impl/SmashRemix.cpp \
    guests/impl/SonicSecretRings.cpp \
    guests/impl/SonicShuffle.cpp \
    guests/impl/StarFox64.cpp \
    guests/impl/SuperMarioBros3.cpp \
    guests/impl/WiiParty.cpp \
    guests/impl/YoshisIsland.cpp \
    main.cpp \
    mainwindow.cpp

HEADERS += \
    DrChallenge.h \
    DrCommon.h \
    DrDebug.h \
    DrDebugCore.h \
    DrDownloader.h \
    DrGuest.h \
    DrGuestList.h \
    DrHost.h \
    DrHostPicker.h \
    DrInputStore.h \
    DrLogger.h \
    DrMinigameFilter.h \
    DrNetplay.h \
    DrNetplayWidget.h \
    DrOverlay.h \
    DrPaths.h \
    DrRandom.h \
    DrSettings.h \
    DrSettingsPage.h \
    DrStartup.h \
    DrToolWindow.h \
    QRetroInputBackendShared.h \
    retro/DrRetro.h \
    retro/DrRetroDS.h \
    retro/DrRetroDolphin.h \
    retro/DrRetroGcn.h \
    retro/DrRetroMD.h \
    retro/DrRetroN64.h \
    retro/DrRetroNES.h \
    retro/DrRetroWii.h \
    hosts/DrHostDS.h \
    hosts/DrHostDolphin.h \
    hosts/DrHostGcn.h \
    hosts/DrHostN64.h \
    hosts/DrHostRetro.h \
    hosts/DrHostWii.h \
    hosts/DrHosts.h \
    hosts/impl/MarioParty1Host.h \
    hosts/impl/MarioParty2Host.h \
    hosts/impl/MarioParty3Host.h \
    hosts/impl/MarioParty4Host.h \
    hosts/impl/MarioParty5Host.h \
    hosts/impl/MarioParty6Host.h \
    hosts/impl/MarioParty7Host.h \
    hosts/impl/MarioParty8Host.h \
    hosts/impl/MarioPartyDSHost.h \
    hosts/impl/MarioPartyGcnHost.h \
    hosts/impl/MarioPartyN64Host.h \
    hosts/impl/SonicShuffleHand.h \
    hosts/impl/SonicShuffleHost.h \
    guests/DrGuestDolphin.h \
    guests/DrGuestGcn.h \
    guests/DrGuestMD.h \
    guests/DrGuestN64.h \
    guests/DrGuestNES.h \
    guests/DrGuestRetro.h \
    guests/DrGuestWii.h \
    guests/DrGuests.h \
    guests/impl/BanjoTooie.h \
    guests/impl/ConkersBadFurDay.h \
    guests/impl/DonkeyKong64.h \
    guests/impl/DrMario64.h \
    guests/impl/DrRobotniksMeanBeanMachine.h \
    guests/impl/FamilyParty30GreatGames.h \
    guests/impl/ImaginePartyBabyz.h \
    guests/impl/Kirby64.h \
    guests/impl/KirbyAirRide.h \
    guests/impl/MarioGolf.h \
    guests/impl/MarioKart64.h \
    guests/impl/MarioKartDoubleDash.h \
    guests/impl/MarioKartWii.h \
    guests/impl/MarioParty1.h \
    guests/impl/MarioParty2.h \
    guests/impl/MarioParty3.h \
    guests/impl/MarioParty4.h \
    guests/impl/MarioParty5.h \
    guests/impl/MarioParty6.h \
    guests/impl/MarioParty7.h \
    guests/impl/MarioParty8.h \
    guests/impl/MarioParty9.h \
    guests/impl/MarioPartyAdvance.h \
    guests/impl/MarioPartyE.h \
    guests/impl/MarioPartyGcn.h \
    guests/impl/MarioPartyN64.h \
    guests/impl/MarioSuperstarBaseball.h \
    guests/impl/MarioTennis.h \
    guests/impl/MaryKateAndAshleySweet16LicensedToDrive.h \
    guests/impl/PokemonStadium.h \
    guests/impl/PokemonStadium2.h \
    guests/impl/SmashRemix.h \
    guests/impl/SonicSecretRings.h \
    guests/impl/SonicShuffle.h \
    guests/impl/StarFox64.h \
    guests/impl/SuperMarioBros3.h \
    guests/impl/WiiParty.h \
    guests/impl/YoshisIsland.h \
    mainwindow.h

RESOURCES += assets.qrc

win32:exists($$PWD/assets/icon.ico) {
    RC_ICONS = assets/icon.ico
}

# Default rules for deployment.
qnx: target.path = /tmp/$${TARGET}/bin
else: unix:!android: target.path = /opt/$${TARGET}/bin
!isEmpty(target.path): INSTALLS += target
