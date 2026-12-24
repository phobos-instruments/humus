# Before pack discovery, so packs can link them.
add_library(msfa STATIC
  third_party/msfa/sin.cc
  third_party/msfa/exp2.cc
  third_party/msfa/freqlut.cc
  third_party/msfa/env.cc
  third_party/msfa/pitchenv.cc
  third_party/msfa/lfo.cc
  third_party/msfa/fm_core.cc
  third_party/msfa/fm_op_kernel.cc
  third_party/msfa/patch.cc
  third_party/msfa/dx7note.cc)
target_include_directories(msfa SYSTEM PUBLIC third_party/msfa)
add_library(nuked_opn2 STATIC third_party/nuked-opn2/ym3438.c)
target_include_directories(nuked_opn2 SYSTEM PUBLIC third_party/nuked-opn2)
add_library(nuked_opm STATIC third_party/nuked-opm/opm.c)
target_include_directories(nuked_opm SYSTEM PUBLIC third_party/nuked-opm)
add_library(nuked_opl3 STATIC third_party/nuked-opl3/opl3.c)
target_include_directories(nuked_opl3 SYSTEM PUBLIC third_party/nuked-opl3)
add_library(resid STATIC
  third_party/resid/sid.cc
  third_party/resid/voice.cc
  third_party/resid/wave.cc
  third_party/resid/envelope.cc
  third_party/resid/filter.cc
  third_party/resid/extfilt.cc
  third_party/resid/pot.cc)
target_include_directories(resid SYSTEM PUBLIC third_party/resid)
add_library(nsfplay_sound STATIC
  third_party/nsfplay/xgm/devices/Sound/nes_apu.cpp
  third_party/nsfplay/xgm/devices/Sound/nes_dmc.cpp
  third_party/nsfplay/xgm/devices/Sound/nes_vrc6.cpp
  third_party/nsfplay/xgm/devices/Sound/nes_vrc7.cpp
  third_party/nsfplay/xgm/devices/Sound/nes_fds.cpp
  third_party/nsfplay/xgm/devices/Sound/nes_mmc5.cpp
  third_party/nsfplay/xgm/devices/Sound/nes_n106.cpp
  third_party/nsfplay/xgm/devices/Sound/nes_fme7.cpp
  third_party/nsfplay/xgm/devices/Sound/legacy/emu2413.c
  third_party/nsfplay/xgm/devices/Sound/legacy/emu2149.c
  third_party/nsfplay/humus_cpu_stubs.cpp)
target_include_directories(nsfplay_sound SYSTEM PUBLIC third_party/nsfplay/xgm/devices/Sound)
# Vendored verbatim, warnings and all, so upstream can be re-synced.
if(NOT MSVC)
  target_compile_options(msfa PRIVATE -w)
  target_compile_options(nuked_opn2 PRIVATE -w)
  target_compile_options(nuked_opm PRIVATE -w)
  target_compile_options(nuked_opl3 PRIVATE -w)
  target_compile_options(resid PRIVATE -w)
  target_compile_options(nsfplay_sound PRIVATE -w)
endif()

# MP3, the one format JUCE decodes but cannot write. Encode only: no mpglib,
# no SSE, no assembly, and a hand-written config.h - third_party/lame/README.md
# says which files and why.
file(GLOB HUM_LAME_SOURCES CONFIGURE_DEPENDS
     "${CMAKE_CURRENT_SOURCE_DIR}/third_party/lame/libmp3lame/*.c")
add_library(mp3lame STATIC ${HUM_LAME_SOURCES})
target_compile_definitions(mp3lame PRIVATE HAVE_CONFIG_H=1)
target_include_directories(mp3lame SYSTEM
  PUBLIC third_party/lame/include
  PRIVATE third_party/lame third_party/lame/libmp3lame)
if(NOT MSVC)
  target_compile_options(mp3lame PRIVATE -w)
else()
  target_compile_options(mp3lame PRIVATE /W0)
endif()

# The timecode half of xwax as Mixxx maintains it (xwax is GPL-3.0-only, the
# Traktor MK2 files Mixxx added are GPL-2.0-or-later), combined under AGPLv3
# section 13. See third_party/xwax/README.md for why we do not decode control
# records ourselves. Built with warnings off: it is upstream code kept
# unmodified so it can be updated by copying files over.
#
# Only the folder above it is public, so a consumer writes "xwax/timecoder.h"
# and the fork's own complex.h, types.h and debug.h never shadow anything else.
add_library(xwax_timecode STATIC
  third_party/xwax/timecoder.c
  third_party/xwax/timecoder_mk2.c
  third_party/xwax/lut.c
  third_party/xwax/lut_mk2.c
  third_party/xwax/filters.c
  third_party/xwax/pitch_kalman.c
  third_party/xwax/fmatrix.c
  third_party/xwax/ringbuffer.c)
target_include_directories(xwax_timecode SYSTEM PRIVATE third_party/xwax)
target_include_directories(xwax_timecode SYSTEM PUBLIC third_party)
set_target_properties(xwax_timecode PROPERTIES C_STANDARD 11 POSITION_INDEPENDENT_CODE ON)
if(MSVC)
  target_compile_options(xwax_timecode PRIVATE /W0)
  # timecoder.c includes <unistd.h> and uses nothing from it; MSVC has no such
  # header, so an empty one beside the vendored source keeps that source
  # unmodified. Only this build sees it.
  target_include_directories(xwax_timecode SYSTEM PRIVATE third_party/xwax/msvc)
else()
  target_compile_options(xwax_timecode PRIVATE -w)
endif()

# The optional ed25519 file is the point: the hub licenses use that flavour.
add_library(monocypher STATIC
  third_party/monocypher/monocypher.c
  third_party/monocypher/monocypher-ed25519.c)
target_include_directories(monocypher SYSTEM PUBLIC third_party/monocypher)

# The memory-safe image decoder behind the pictures on the patcher canvas.
# Only PNG, GIF and JPEG and what they need are compiled; the module list is
# PUBLIC so the one caller sees the same declarations the build compiled.
add_library(wuffs STATIC third_party/wuffs/wuffs-build.cpp)
target_include_directories(wuffs SYSTEM PUBLIC third_party/wuffs)
target_compile_definitions(wuffs PUBLIC
  WUFFS_CONFIG__MODULES
  WUFFS_CONFIG__MODULE__AUX__BASE
  WUFFS_CONFIG__MODULE__AUX__IMAGE
  WUFFS_CONFIG__MODULE__BASE
  WUFFS_CONFIG__MODULE__ADLER32
  WUFFS_CONFIG__MODULE__CRC32
  WUFFS_CONFIG__MODULE__DEFLATE
  WUFFS_CONFIG__MODULE__ZLIB
  WUFFS_CONFIG__MODULE__LZW
  WUFFS_CONFIG__MODULE__GIF
  WUFFS_CONFIG__MODULE__JPEG
  WUFFS_CONFIG__MODULE__PNG)
target_compile_features(wuffs PUBLIC cxx_std_17)
if(MSVC)
  target_compile_options(wuffs PRIVATE /w)
else()
  target_compile_options(wuffs PRIVATE -w)
endif()

# Vendored here, fetched by the source distribution (docs/dev/build.md).
set(HUM_LINK_VENDORED "${CMAKE_CURRENT_SOURCE_DIR}/third_party/ableton_link")
if(EXISTS "${HUM_LINK_VENDORED}/include/ableton/Link.hpp")
  set(HUM_LINK_INCLUDES "${HUM_LINK_VENDORED}/include"
                        "${HUM_LINK_VENDORED}/asio/include")
else()
  message(STATUS "Ableton Link is not in the tree - fetching it")
  FetchContent_Declare(
    AbletonLink
    GIT_REPOSITORY https://github.com/Ableton/link.git
    GIT_TAG        e9a2e414d63f55f1aad158370b007a6fbdc1eeb9
    GIT_SUBMODULES modules/asio-standalone
    SOURCE_SUBDIR  cmake_include
  )
  FetchContent_MakeAvailable(AbletonLink)
  set(HUM_LINK_INCLUDES "${abletonlink_SOURCE_DIR}/include"
                        "${abletonlink_SOURCE_DIR}/modules/asio-standalone/asio/include")
endif()

add_library(ableton_link INTERFACE)
target_include_directories(ableton_link SYSTEM INTERFACE ${HUM_LINK_INCLUDES})

if(UNIX)
  target_compile_definitions(ableton_link INTERFACE LINK_PLATFORM_UNIX=1)
endif()
if(APPLE)
  target_compile_definitions(ableton_link INTERFACE LINK_PLATFORM_MACOSX=1)
elseif(WIN32)
  target_compile_definitions(ableton_link INTERFACE LINK_PLATFORM_WINDOWS=1)
elseif(CMAKE_SYSTEM_NAME MATCHES "Linux|kFreeBSD|GNU")
  target_compile_definitions(ableton_link INTERFACE LINK_PLATFORM_LINUX=1)
  target_link_libraries(ableton_link INTERFACE atomic pthread)
endif()
