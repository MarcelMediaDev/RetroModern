# ======================================================================================================================
#  RetroModern Engine
# ----------------------------------------------------------------------------------------------------------------------
#  Author:      Marcel Ratajewski
#  Date:        2026-12-09
#  File:        Engine/Input/CMakeLists.txt
#  Description: Adds the input module sources to the rm_platform library.
# ======================================================================================================================

target_sources(rm_platform PRIVATE
    DevelopmentInput.h
    DevelopmentInput.cpp
    Input.h
    InputMap.h
    InputMap.cpp
    InputNames.h
    InputNames.cpp
    InputState.h
    InputState.cpp
    InputTypes.h
    SdlInputTranslation.h
    SdlInputTranslation.cpp)
