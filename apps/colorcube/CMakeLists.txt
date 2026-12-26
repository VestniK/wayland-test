include(target_shaders)

find_package(Catch2 REQUIRED)
find_package(spdlog REQUIRED)
find_package(capy REQUIRED)
find_package(corosio REQUIRED)
find_package(Tracy REQUIRED)

add_executable(colorcube
  main.cpp
  draw_scene.cpp
  draw_scene.hpp
  listen_gamepad.cpp
  listen_gamepad.hpp)
target_sources(colorcube PRIVATE
  FILE_SET CXX_MODULES
  FILES
    controller.cppm
    mesh_data.cppm
    renderer.cppm
    shader_pipeline.cppm
)
target_link_libraries(colorcube PRIVATE
  anime
  boost_capy
  boost_corosio
  spdlog::spdlog
  wlwnd
  xdg
  geom
  eglctx
  cli
  gles2
  corort
  memtricks
  gamepad
  gamepad-types
  Tracy::TracyClient
)
target_compile_features(colorcube PRIVATE cxx_std_26)
target_include_directories(colorcube PRIVATE
  ${PROJECT_SOURCE_DIR}
  ${PROJECT_BINARY_DIR}
)
set_property(TARGET colorcube PROPERTY CXX_SCAN_FOR_MODULES On)

target_shaders(colorcube
  INCLUDE_DIR shaders
  SOURCES
    shaders/basic_vert.glsl
    shaders/basic_frag.glsl
)

target_sources(colorcube PRIVATE
  ${CMAKE_SOURCE_DIR}/conanfile.py
  ${CMAKE_SOURCE_DIR}/.clang-format
)
add_custom_command(TARGET colorcube POST_BUILD
  COMMAND ${CMAKE_OBJCOPY} --only-keep-debug $<TARGET_FILE:colorcube> $<TARGET_FILE:colorcube>.dbg
  COMMAND ${CMAKE_STRIP} --strip-debug --strip-unneeded $<TARGET_FILE:colorcube>
  COMMAND ${CMAKE_OBJCOPY} --add-gnu-debuglink=$<TARGET_FILE:colorcube>.dbg $<TARGET_FILE:colorcube>
)
option(TRACY_ENABLE "Enable tracy telemetry" Off)
if (TRACY_ENABLE)
  target_compile_definitions(colorcube PRIVATE TRACY_ENABLE)
endif()
