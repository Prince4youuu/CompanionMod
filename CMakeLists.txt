cmake_minimum_required(VERSION 3.22.1)
project(companion_mod LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Build shared library (.so) for LeviLauncher
add_library(companion_mod SHARED
    main.cpp
)

# Link Android logging and OpenGL/EGL libraries for rendering
find_library(log-lib log)
find_library(android-lib android)
find_library(egl-lib EGL)
find_library(gles-lib GLESv3)

target_link_libraries(companion_mod
    ${log-lib}
    ${android-lib}
    ${egl-lib}
    ${gles-lib}
)
