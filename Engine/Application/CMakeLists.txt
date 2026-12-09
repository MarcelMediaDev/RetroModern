# ======================================================================================================================
#  RetroModern Engine
# ----------------------------------------------------------------------------------------------------------------------
#  Author:      Marcel Ratajewski
#  Date:        2026-12-09
#  File:        Engine/Application/CMakeLists.txt
#  Description: Adds the shared application lifecycle sources to the rm_engine library.
# ======================================================================================================================

target_sources(rm_engine PRIVATE
    Application.h
    Application.cpp
    PrimitiveShowcase.h
    PrimitiveShowcase.cpp)
