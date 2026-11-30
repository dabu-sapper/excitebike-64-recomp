# Android development scaffold

This is an untested ARM64 Android application scaffold, not a playable release.
Use JDK 17, Gradle 8.9, Android SDK 35 and NDK 27.2.12479018.
From this directory, fetch the matching SDL Java sources:

    git clone --depth 1 --branch release-2.30.12 https://github.com/libsdl-org/SDL.git vendor/SDL

The native CMake build must also use SDL 2.30.12. The root project still requires
host-generated RecompiledFuncs and Android-compatible runtime dependencies.
Do not upload the ROM or generated game data to the public repository.
ROM picker integration, runtime storage paths, assets packaging and native
build verification remain pending. No APK has been built.
