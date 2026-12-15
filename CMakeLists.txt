cmake_minimum_required(VERSION 3.22.1)
project(companion_mod LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(FetchContent)

set(GH_BASE "https://github")
set(IMGUI_PATH ".com/ocornut/imgui.git")
set(DOBBY_PATH ".com/jmpews/Dobby.git")

FetchContent_Declare(
    imgui
    GIT_REPOSITORY "${GH_BASE}${IMGUI_PATH}"
    GIT_TAG v1.91.5
)
FetchContent_MakeAvailable(imgui)

FetchContent_Declare(
    dobby
    GIT_REPOSITORY "${GH_BASE}${DOBBY_PATH}"
    GIT_TAG master
)
set(DOBBY_BUILD_SHARED OFF CACHE BOOL "" FORCE)
set(DOBBY_GENERATE_SHARED OFF CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(dobby)

add_library(companion_mod SHARED
    main.cpp
    ${imgui_SOURCE_DIR}/imgui.cpp
    ${imgui_SOURCE_DIR}/imgui_draw.cpp
    ${imgui_SOURCE_DIR}/imgui_tables.cpp
    ${imgui_SOURCE_DIR}/imgui_widgets.cpp
    ${imgui_SOURCE_DIR}/backends/imgui_impl_opengl3.cpp
)

target_include_directories(companion_mod PRIVATE
    ${imgui_SOURCE_DIR}
    ${imgui_SOURCE_DIR}/backends
)

find_library(log-lib log)
find_library(android-lib android)
find_library(egl-lib EGL)
find_library(gles-lib GLESv3)

target_link_libraries(companion_mod
    dobby
    ${log-lib}
    ${android-lib}
    ${egl-lib}
    ${gles-lib}
)
