cmake_minimum_required(VERSION 3.22.1)
project(companion_mod LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(FetchContent)

set(GH_BASE "https://github")
set(PL_PATH ".com/LiteLDev/preloader-android.git")

FetchContent_Declare(
    preloader_android
    GIT_REPOSITORY "${GH_BASE}${PL_PATH}"
    GIT_TAG v0.2.2
)
FetchContent_MakeAvailable(preloader_android)

add_library(companion_mod SHARED
    main.cpp
)

target_link_libraries(companion_mod PRIVATE
    preloader_android
)
