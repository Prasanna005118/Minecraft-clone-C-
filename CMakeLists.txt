cmake_minimum_required(VERSION 3.16)
project(MinecraftClone CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)
endif()

find_package(PkgConfig REQUIRED)
pkg_check_modules(SDL2 REQUIRED IMPORTED_TARGET sdl2)
pkg_check_modules(SDL2_TTF REQUIRED IMPORTED_TARGET SDL2_ttf)
pkg_check_modules(GLEW REQUIRED IMPORTED_TARGET glew)
pkg_check_modules(GL REQUIRED IMPORTED_TARGET gl)
pkg_check_modules(PNG REQUIRED IMPORTED_TARGET libpng)

file(GLOB_RECURSE SOURCES CONFIGURE_DEPENDS ${CMAKE_SOURCE_DIR}/src/*.cpp)

add_executable(minecraft-clone ${SOURCES})
target_include_directories(minecraft-clone PRIVATE ${CMAKE_SOURCE_DIR}/src)
target_link_libraries(minecraft-clone PRIVATE
    PkgConfig::SDL2
    PkgConfig::SDL2_TTF
    PkgConfig::GLEW
    PkgConfig::GL
    PkgConfig::PNG
    ${CMAKE_DL_LIBS}
)
target_compile_options(minecraft-clone PRIVATE -Wall -Wextra)

include(CTest)
if(BUILD_TESTING)
  add_executable(physics-tests
      tests/PhysicsTests.cpp
      src/Physics/Physics.cpp
      src/World/Chunk.cpp
      src/World/World.cpp)
  target_include_directories(physics-tests PRIVATE ${CMAKE_SOURCE_DIR}/src)
  target_link_libraries(physics-tests PRIVATE PkgConfig::GLEW PkgConfig::GL)
  target_compile_options(physics-tests PRIVATE -Wall -Wextra)
  add_test(NAME physics-tests COMMAND physics-tests)
endif()

option(BUILD_BENCHMARKS "Build deterministic CPU-side engine benchmarks" ON)
if(BUILD_BENCHMARKS)
  add_executable(engine-benchmarks
      benchmarks/EngineBenchmarks.cpp
      src/Physics/Physics.cpp
      src/World/WorldGenerator.cpp
      src/World/Chunk.cpp
      src/World/World.cpp)
  target_include_directories(engine-benchmarks PRIVATE ${CMAKE_SOURCE_DIR}/src)
  target_link_libraries(engine-benchmarks PRIVATE PkgConfig::SDL2 PkgConfig::GLEW PkgConfig::GL)
  target_compile_options(engine-benchmarks PRIVATE -O2 -Wall -Wextra)
endif()

add_custom_command(TARGET minecraft-clone POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        ${CMAKE_SOURCE_DIR}/shaders
        $<TARGET_FILE_DIR:minecraft-clone>/shaders)
add_custom_command(TARGET minecraft-clone POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        ${CMAKE_SOURCE_DIR}/assets
        $<TARGET_FILE_DIR:minecraft-clone>/assets)
