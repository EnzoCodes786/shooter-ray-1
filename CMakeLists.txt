cmake_minimum_required(VERSION 3.20)
project(Carillon LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)
endif()

# raylib 5.5: a local copy when there is one, otherwise it is downloaded and built.
set(RAYLIB_DIR "C:/raylib" CACHE PATH "Folder with include/raylib.h and lib/libraylib.a")

set(SHADER_DIR ${CMAKE_SOURCE_DIR}/assets/shaders)
set(SHADER_HEADER ${CMAKE_BINARY_DIR}/generated/EmbeddedShaders.h)
file(GLOB SHADERS CONFIGURE_DEPENDS ${SHADER_DIR}/*)
add_custom_command(OUTPUT ${SHADER_HEADER}
  COMMAND ${CMAKE_COMMAND} "-DSRC=${SHADER_DIR}" "-DDST=${SHADER_HEADER}" -P ${CMAKE_SOURCE_DIR}/cmake_embed.cmake
  DEPENDS ${SHADERS} ${CMAKE_SOURCE_DIR}/cmake_embed.cmake VERBATIM)

file(GLOB_RECURSE SOURCES CONFIGURE_DEPENDS src/*.cpp)
if(WIN32)
  enable_language(RC)
  list(APPEND SOURCES ${CMAKE_SOURCE_DIR}/src/Carillon.rc) # name and version in the file properties
endif()
add_executable(Carillon ${SOURCES} ${SHADER_HEADER})
target_include_directories(Carillon PRIVATE $<$<COMPILE_LANGUAGE:CXX>:${CMAKE_SOURCE_DIR}/src> $<$<COMPILE_LANGUAGE:CXX>:${CMAKE_BINARY_DIR}/generated>) # windres cannot take paths with spaces
# The executable lands next to assets/, ready to start. A folder directly inside the project also works.
set(CARILLON_OUT "${CMAKE_SOURCE_DIR}" CACHE PATH "Folder for Carillon.exe")
set_target_properties(Carillon PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${CARILLON_OUT}")

if(MINGW AND EXISTS "${RAYLIB_DIR}/include/raylib.h" AND EXISTS "${RAYLIB_DIR}/lib/libraylib.a")
  target_include_directories(Carillon SYSTEM PRIVATE "$<$<COMPILE_LANGUAGE:CXX>:${RAYLIB_DIR}/include>")
  target_link_libraries(Carillon PRIVATE "${RAYLIB_DIR}/lib/libraylib.a")
else()
  include(FetchContent)
  set(BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
  FetchContent_Declare(raylib URL https://github.com/raysan5/raylib/archive/refs/tags/5.5.tar.gz)
  FetchContent_MakeAvailable(raylib)
  target_link_libraries(Carillon PRIVATE raylib)
endif()
target_link_libraries(Carillon PRIVATE opengl32 gdi32 winmm)

if(MINGW)
  target_compile_options(Carillon PRIVATE -Wall -Wextra -Wno-missing-field-initializers -Wno-misleading-indentation)
  target_link_options(Carillon PRIVATE -static)
endif()
