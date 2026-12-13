cmake_minimum_required(VERSION 3.20)
project(SuperMarioBrosWeb C CXX)

if(NOT EMSCRIPTEN)
    message(FATAL_ERROR "This project only builds the browser version. Configure it with the Emscripten toolchain (emcmake cmake).")
endif()

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(REPO_ROOT ${CMAKE_CURRENT_SOURCE_DIR}/..)
set(EM_PORTS -sUSE_SDL=2 -sUSE_FREETYPE=1 -sUSE_VORBIS=1 -sUSE_OGG=1)
add_compile_options(-fwasm-exceptions)
add_link_options(-fwasm-exceptions)

# SFML 3.0.0 sources that don't depend on the platform, plus the web backend that replaces the rest
file(GLOB_RECURSE SFML_WEB_SOURCES CONFIGURE_DEPENDS
    ${CMAKE_CURRENT_SOURCE_DIR}/SFML/src/*.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/Backend/src/*.cpp)

add_library(sfml_web STATIC ${SFML_WEB_SOURCES})
target_include_directories(sfml_web
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/Backend/include
        ${CMAKE_CURRENT_SOURCE_DIR}/SFML/include
        ${REPO_ROOT}/3rdParty/SFML_x64/include
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/SFML/src
        ${CMAKE_CURRENT_SOURCE_DIR}/SFML/extlibs/headers/miniaudio
        ${CMAKE_CURRENT_SOURCE_DIR}/SFML/extlibs/headers/minimp3
        ${CMAKE_CURRENT_SOURCE_DIR}/SFML/extlibs/headers/stb_image)
target_compile_definitions(sfml_web PUBLIC SFML_STATIC PRIVATE SFML_IS_BIG_ENDIAN=0)
target_compile_options(sfml_web PUBLIC ${EM_PORTS} PRIVATE -include ostream -Wno-unknown-pragmas)
target_link_options(sfml_web PUBLIC ${EM_PORTS})

# Engine + game
file(GLOB_RECURSE GAME_SOURCES CONFIGURE_DEPENDS
    ${REPO_ROOT}/Engine/Engine/*.cpp
    ${REPO_ROOT}/SuperMarioBros/*.cpp)

add_executable(SuperMarioBros ${GAME_SOURCES})
target_include_directories(SuperMarioBros PRIVATE
    ${REPO_ROOT}/Engine
    ${REPO_ROOT}/SuperMarioBros
    ${REPO_ROOT}/3rdParty/JSON)
target_link_libraries(SuperMarioBros PRIVATE sfml_web)
target_compile_options(SuperMarioBros PRIVATE -Wno-unknown-pragmas)
target_link_options(SuperMarioBros PRIVATE
    -sMIN_WEBGL_VERSION=2
    -sMAX_WEBGL_VERSION=2
    -sALLOW_MEMORY_GROWTH=1
    -sINITIAL_MEMORY=134217728
    -sSTACK_SIZE=4194304
    -sEXIT_RUNTIME=0
    -sEXPORTED_RUNTIME_METHODS=callMain,HEAPF32
    -lidbfs.js
    --profiling-funcs
    "--pre-js=${CMAKE_CURRENT_SOURCE_DIR}/PersistentStorage.js"
    "--preload-file=${REPO_ROOT}/SuperMarioBros/Resources@/SuperMarioBros/Resources")

set_target_properties(SuperMarioBros PROPERTIES SUFFIX ".js" LINK_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/PersistentStorage.js")
