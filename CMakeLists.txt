cmake_minimum_required(VERSION 3.20)
project(BatcaveSimulation LANGUAGES CXX)

if(NOT WIN32 OR NOT MSVC OR NOT CMAKE_SIZEOF_VOID_P EQUAL 8)
  message(FATAL_ERROR "This project uses bundled Windows x64 MSVC libraries.")
endif()

set(BATCAVE_DEPS "${CMAKE_CURRENT_SOURCE_DIR}/include/libs")
add_executable(BatcaveSimulation
  src/main.cpp
  src/app/batcaveApp.cpp
  src/gameplay/cameraCollision.cpp
  src/gameplay/octree.cpp
  src/gameplay/picking.cpp
  src/render/geometry.cpp
  src/render/postProcess.cpp
  src/render/shader.cpp
  src/render/skyBox.cpp
  src/render/ui.cpp
  src/assets/objLoader.cpp
  src/assets/texture.cpp
  src/app/scene.cpp
)
target_compile_features(BatcaveSimulation PRIVATE cxx_std_17)
target_compile_options(BatcaveSimulation PRIVATE /utf-8)
target_compile_definitions(BatcaveSimulation PRIVATE NOMINMAX "$<$<CONFIG:Debug>:GLFW_DLL>")
target_include_directories(BatcaveSimulation PRIVATE
  src/app src/assets src/gameplay src/render "${BATCAVE_DEPS}/include")
target_link_libraries(BatcaveSimulation PRIVATE opengl32
  "${BATCAVE_DEPS}/lib/glew32.lib"
  debug "${BATCAVE_DEPS}/lib/glfw3dll.lib"
  optimized "${BATCAVE_DEPS}/lib/glfw3.lib")
set_target_properties(BatcaveSimulation PROPERTIES
  VS_DEBUGGER_WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}")
add_custom_command(TARGET BatcaveSimulation POST_BUILD
  COMMAND "${CMAKE_COMMAND}" -E copy_if_different
    "${BATCAVE_DEPS}/bin/glew32.dll" "$<TARGET_FILE_DIR:BatcaveSimulation>"
  COMMAND "${CMAKE_COMMAND}" -E copy_if_different
    "${BATCAVE_DEPS}/bin/glfw3.dll" "$<TARGET_FILE_DIR:BatcaveSimulation>"
  VERBATIM)
