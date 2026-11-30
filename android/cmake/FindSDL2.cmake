# Android build compatibility for dependencies that still call find_package(SDL2).
# The root project has already configured SDL2 through FetchContent.
# Reuse that same target instead of searching for a desktop-installed SDL2 SDK.
if(NOT ANDROID OR NOT TARGET SDL2::SDL2)
    message(FATAL_ERROR "Android SDL2 finder requires the SDL2::SDL2 target configured by the root project")
endif()

set(SDL2_FOUND TRUE)
set(SDL2_LIBRARIES SDL2::SDL2)
get_target_property(SDL2_INCLUDE_DIRS SDL2::SDL2 INTERFACE_INCLUDE_DIRECTORIES)
if(NOT SDL2_INCLUDE_DIRS)
    message(FATAL_ERROR "SDL2::SDL2 does not expose its include directories")
endif()
