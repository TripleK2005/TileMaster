cmake_minimum_required(VERSION 3.20)
project(TileMasterAI LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Fetch raylib
include(FetchContent)
set(RAYLIB_VERSION 5.0)
FetchContent_Declare(
  raylib
  GIT_REPOSITORY https://github.com/raysan5/raylib.git
  GIT_TAG master
)
set(BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(raylib)

# Fetch ONNX Runtime (Windows x64 Prebuilt)
set(ONNXRUNTIME_VERSION 1.17.1)
FetchContent_Declare(
  onnxruntime
  URL https://github.com/microsoft/onnxruntime/releases/download/v${ONNXRUNTIME_VERSION}/onnxruntime-win-x64-${ONNXRUNTIME_VERSION}.zip
)
FetchContent_GetProperties(onnxruntime)
if(NOT onnxruntime_POPULATED)
  FetchContent_Populate(onnxruntime)
endif()

file(GLOB_RECURSE SRC_FILES CONFIGURE_DEPENDS
    src/*.cpp
)

add_executable(TileMasterAI ${SRC_FILES})

# Include headers
target_include_directories(TileMasterAI PRIVATE src)
target_include_directories(TileMasterAI PRIVATE ${onnxruntime_SOURCE_DIR}/include)

# Link raylib
find_package(raylib QUIET)
if(raylib_FOUND)
  target_link_libraries(TileMasterAI PRIVATE raylib)
else()
  target_link_libraries(TileMasterAI PRIVATE raylib)
endif()

# Link ONNX Runtime
target_link_libraries(TileMasterAI PRIVATE ${onnxruntime_SOURCE_DIR}/lib/onnxruntime.lib)

# Windows specific: set subsystem/console icon etc. (optional)
if(WIN32)
  # Ensure resources folder is available at runtime
  set_target_properties(TileMasterAI PROPERTIES VS_DEBUGGER_WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}")
endif()

# Copy assets to build dir for convenience
add_custom_command(TARGET TileMasterAI POST_BUILD
  COMMAND ${CMAKE_COMMAND} -E copy_directory
          ${CMAKE_SOURCE_DIR}/assets
          $<TARGET_FILE_DIR:TileMasterAI>/assets)

# Copy ONNX Runtime DLL to build dir
add_custom_command(TARGET TileMasterAI POST_BUILD
  COMMAND ${CMAKE_COMMAND} -E copy_if_different
          ${onnxruntime_SOURCE_DIR}/lib/onnxruntime.dll
          $<TARGET_FILE_DIR:TileMasterAI>/)
