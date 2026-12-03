# Invoking the CMake build from the command line is a two step process, first, *generate* a build by running the following:
#
#   cmake -S . -B build-cmake -DCMAKE_BUILD_TYPE=Release
#
# Where `Release` can be replaced with `Debug`, which contains debugging definitions.
# Once a build is created, proceed with *compilation*:
#
#   cmake --build build-cmake --target RenderProject --config Release
#
# This creates the executable in the build-cmake directory. You only need to *regenerate* a build if you modify this CMakeLists.txt file.
# For any other changes to the source code, simply recompile.


cmake_minimum_required(VERSION 3.12)
project(RenderProject LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Note, we do this for glm because it's a header-only library and because we shipped it with the project
# normally you would use find_package(<package_name>) for libraries with actual objects
set(GLM_INCLUDE_DIRS "${CMAKE_CURRENT_SOURCE_DIR}/libs/glm-0.9.7.2")

find_package(SDL2 REQUIRED)
set(THREADS_PREFER_PTHREAD_FLAG TRUE)
find_package(Threads REQUIRED)

set(sdwFiles
    libs/sdw/CanvasPoint.cpp
    libs/sdw/CanvasTriangle.cpp
    libs/sdw/Colour.cpp
    libs/sdw/DrawingWindow.cpp
    libs/sdw/ModelTriangle.cpp
    libs/sdw/RayTriangleIntersection.cpp
    libs/sdw/TextureMap.cpp
    libs/sdw/TexturePoint.cpp
    libs/sdw/Utils.cpp
)

set(studentFiles
    src/MainApplication.cpp
    src/Renderer.cpp
    src/ColourSpectrumRenderer.cpp
    src/RedNoiseRenderer.cpp
    src/OBJLoader.cpp
    src/WireframeRenderer.cpp
    src/RasterisationRenderer.cpp
    src/RayTracingRenderer.cpp
)

add_executable(RenderProject
    ${sdwFiles}
    ${studentFiles}
)

target_include_directories(RenderProject PRIVATE
    ${SDL2_INCLUDE_DIRS}
    ${GLM_INCLUDE_DIRS}
    "${CMAKE_CURRENT_SOURCE_DIR}/libs/sdw"
)

if (MSVC)
    target_compile_options(RenderProject
        PRIVATE
        /W3
        /Zc:wchar_t
    )

    set(DEBUG_OPTIONS /Zi /Od)
    set(RELEASE_OPTIONS /GF /Gy /O2)
else ()
    target_compile_options(RenderProject
        PRIVATE
        -Wall
        -Wextra
        -Wcast-align
        -Wfatal-errors
        -Werror=return-type
        -Wno-unused-parameter
        -Wno-unused-variable
        -Wno-ignored-attributes
    )

    set(DEBUG_OPTIONS -O0 -fno-omit-frame-pointer -g)
    set(RELEASE_OPTIONS -O3)

endif()


target_compile_options(RenderProject PRIVATE "$<$<CONFIG:RelWithDebInfo>:${RELEASE_OPTIONS}>")
target_compile_options(RenderProject PRIVATE "$<$<CONFIG:Release>:${RELEASE_OPTIONS}>")
target_compile_options(RenderProject PRIVATE "$<$<CONFIG:Debug>:${DEBUG_OPTIONS}>")

if (TARGET SDL2::SDL2main)
    target_link_libraries(RenderProject PRIVATE SDL2::SDL2main)
endif ()

if (TARGET SDL2::SDL2)
    target_link_libraries(RenderProject PRIVATE SDL2::SDL2)
else ()
    target_link_libraries(RenderProject PRIVATE ${SDL2_LIBRARIES})
endif ()
target_link_libraries(RenderProject PRIVATE Threads::Threads)
