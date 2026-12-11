# ======================================================================================================================
#  RetroModern Engine
# ----------------------------------------------------------------------------------------------------------------------
#  Author:      Marcel Ratajewski
#  Date:        2026-12-11
#  File:        Engine/Gameplay/CMakeLists.txt
#  Description: Adds the gameplay module (player controllers, interaction) to the rm_engine library.
# ======================================================================================================================

target_sources(rm_engine PRIVATE
    Interaction.h
    Interaction.cpp
    PlayerControllers.h
    PlayerControllers.cpp)
