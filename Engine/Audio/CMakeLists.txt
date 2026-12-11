# ======================================================================================================================
#  RetroModern Engine
# ----------------------------------------------------------------------------------------------------------------------
#  Author:      Marcel Ratajewski
#  Date:        2026-12-09
#  File:        Engine/Audio/CMakeLists.txt
#  Description: Adds the audio module to the rm_engine library. miniaudio and stb_vorbis stay private to this module.
# ======================================================================================================================

target_sources(rm_engine PRIVATE
    AudioDecoder.h
    AudioDecoder.cpp
    AudioWorld.h
    AudioWorld.cpp)

target_link_libraries(rm_engine PRIVATE rm_dep_miniaudio rm_dep_stb)
