cmake_minimum_required(VERSION 3.20)
project(Demiurge VERSION 0.1 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

find_package(SDL3 REQUIRED CONFIG)
find_package(PkgConfig REQUIRED)
pkg_check_modules(EPOXY REQUIRED IMPORTED_TARGET epoxy)

set(IMGUI_DIR ${CMAKE_SOURCE_DIR}/third_party/imgui)
add_library(imgui STATIC
  ${IMGUI_DIR}/imgui.cpp
  ${IMGUI_DIR}/imgui_draw.cpp
  ${IMGUI_DIR}/imgui_tables.cpp
  ${IMGUI_DIR}/imgui_widgets.cpp
  ${IMGUI_DIR}/backends/imgui_impl_sdl3.cpp
  ${IMGUI_DIR}/backends/imgui_impl_opengl3.cpp
)
target_include_directories(imgui PUBLIC ${IMGUI_DIR} ${IMGUI_DIR}/backends)
target_link_libraries(imgui PUBLIC SDL3::SDL3)
target_compile_options(imgui PRIVATE -O2 -w)

file(GLOB_RECURSE DEMIURGE_SOURCES CONFIGURE_DEPENDS ${CMAKE_SOURCE_DIR}/src/*.cpp)
add_executable(demiurge ${DEMIURGE_SOURCES})
target_include_directories(demiurge PRIVATE ${CMAKE_SOURCE_DIR}/src)
target_link_libraries(demiurge PRIVATE imgui SDL3::SDL3 PkgConfig::EPOXY)
# Link-time optimisation for Release: about 10% faster steps, identical results (checked by the headless world hash). -DDEMIURGE_LTO=OFF for quicker dev links.
option(DEMIURGE_LTO "Link-time optimisation in Release builds" ON)
if(DEMIURGE_LTO AND CMAKE_BUILD_TYPE STREQUAL "Release")
  set_property(TARGET demiurge PROPERTY INTERPROCEDURAL_OPTIMIZATION ON)
endif()
target_compile_options(demiurge PRIVATE -Wall -Wextra -Wno-unused-parameter -Wno-missing-field-initializers
  $<$<CONFIG:Release>:-O3> -march=native)

# Ship fonts next to the binary so the app runs from the build directory.
add_custom_command(TARGET demiurge POST_BUILD
  COMMAND ${CMAKE_COMMAND} -E copy_directory ${CMAKE_SOURCE_DIR}/assets $<TARGET_FILE_DIR:demiurge>/assets)
