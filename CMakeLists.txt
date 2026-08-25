cmake_minimum_required(VERSION 3.20)
project(MayaSelfCollision VERSION 0.2.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(MAYA_LOCATION "" CACHE PATH "Autodesk Maya installation directory")
if(NOT MAYA_LOCATION)
    if(DEFINED ENV{MAYA_LOCATION})
        file(TO_CMAKE_PATH "$ENV{MAYA_LOCATION}" MAYA_LOCATION)
    else()
        message(FATAL_ERROR "Set MAYA_LOCATION to the Maya installation directory.")
    endif()
endif()

find_path(MAYA_INCLUDE_DIR maya/MFnPlugin.h
    PATHS "${MAYA_LOCATION}/include"
    NO_DEFAULT_PATH
    REQUIRED)

if(WIN32)
    set(MAYA_LIBRARY_DIR "${MAYA_LOCATION}/lib")
    set(MAYA_PLUGIN_SUFFIX ".mll")
elseif(APPLE)
    set(MAYA_LIBRARY_DIR "${MAYA_LOCATION}/Maya.app/Contents/MacOS")
    set(MAYA_PLUGIN_SUFFIX ".bundle")
else()
    set(MAYA_LIBRARY_DIR "${MAYA_LOCATION}/lib")
    set(MAYA_PLUGIN_SUFFIX ".so")
endif()

find_library(MAYA_OPENMAYA_LIBRARY OpenMaya
    PATHS "${MAYA_LIBRARY_DIR}"
    NO_DEFAULT_PATH
    REQUIRED)
find_library(MAYA_OPENMAYA_ANIM_LIBRARY OpenMayaAnim
    PATHS "${MAYA_LIBRARY_DIR}"
    NO_DEFAULT_PATH
    REQUIRED)
find_library(MAYA_OPENMAYA_RENDER_LIBRARY OpenMayaRender
    PATHS "${MAYA_LIBRARY_DIR}"
    NO_DEFAULT_PATH
    REQUIRED)
find_library(MAYA_FOUNDATION_LIBRARY Foundation
    PATHS "${MAYA_LIBRARY_DIR}"
    NO_DEFAULT_PATH
    REQUIRED)
find_library(MAYA_CLEW_LIBRARY clew
    PATHS "${MAYA_LIBRARY_DIR}"
    NO_DEFAULT_PATH
    REQUIRED)

add_library(selfcol SHARED
    src/pluginMain.cpp
    src/SelfCollisionDeformer.cpp
    src/gpu/SelfCollisionGPUDeformer.cpp
    src/topology/MeshTopology.cpp
    src/collision/SpatialHash.cpp
    src/solver/SelfCollisionSolver.cpp)

target_include_directories(selfcol PRIVATE
    "${MAYA_INCLUDE_DIR}"
    "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_link_libraries(selfcol PRIVATE
    "${MAYA_OPENMAYA_LIBRARY}"
    "${MAYA_OPENMAYA_ANIM_LIBRARY}"
    "${MAYA_OPENMAYA_RENDER_LIBRARY}"
    "${MAYA_FOUNDATION_LIBRARY}"
    "${MAYA_CLEW_LIBRARY}")
target_compile_definitions(selfcol PRIVATE REQUIRE_IOSTREAM _BOOL)

if(MSVC)
    target_compile_options(selfcol PRIVATE /W4 /permissive- /EHsc)
else()
    target_compile_options(selfcol PRIVATE -Wall -Wextra -Wpedantic)
endif()

set_target_properties(selfcol PROPERTIES
    PREFIX ""
    SUFFIX "${MAYA_PLUGIN_SUFFIX}"
    OUTPUT_NAME "selfcol")

add_custom_command(TARGET selfcol POST_BUILD
    COMMAND "${CMAKE_COMMAND}" -E copy_if_different
        "${CMAKE_CURRENT_SOURCE_DIR}/kernels/selfcol_passthrough.cl"
        "$<TARGET_FILE_DIR:selfcol>/selfcol_passthrough.cl"
    COMMAND "${CMAKE_COMMAND}" -E copy_if_different
        "${CMAKE_CURRENT_SOURCE_DIR}/kernels/build_spatial_hash.cl"
        "$<TARGET_FILE_DIR:selfcol>/build_spatial_hash.cl"
    COMMENT "Copying SelfCol OpenCL kernels next to the plug-in")

install(TARGETS selfcol
    RUNTIME DESTINATION plug-ins
    LIBRARY DESTINATION plug-ins)
install(FILES
    kernels/selfcol_passthrough.cl
    kernels/build_spatial_hash.cl
    DESTINATION plug-ins)
install(DIRECTORY scripts/ DESTINATION scripts)
