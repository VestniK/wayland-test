find_package(capy REQUIRED)
find_package(corosio REQUIRED)
find_package(Catch2 REQUIRED)
find_package(spdlog REQUIRED)
find_package(VulkanHeaders REQUIRED COMPONENTS Headers)

add_executable(castle
  draw_scene.cpp
  draw_scene.hpp
  main.cpp
  vulkan_dispatcher.cpp)
target_sources(castle PRIVATE
  FILE_SET CXX_MODULES
  FILES
    prepare_instance.cppm
    scene.cppm
)
target_link_libraries(castle PRIVATE
  boost_capy
  boost_corosio
  cli
  corort
  img
  sfx
  spdlog::spdlog
  vlk
  Vulkan::Headers
  wlwnd
  xdg
)
target_compile_features(castle PRIVATE cxx_std_26)
target_compile_definitions(castle PRIVATE
  VULKAN_HPP_DISPATCH_LOADER_DYNAMIC=1
  VK_USE_PLATFORM_WAYLAND_KHR
)
set_property(TARGET castle PROPERTY CXX_SCAN_FOR_MODULES On)

find_program(GLSLC NAMES glslc REQUIRED)
find_program(LD NAMES ld lld REQUIRED)
find_program(OBJCOPY NAMES objcopy llvm-objcopy REQUIRED)
add_custom_command(
  OUTPUT ${CMAKE_CURRENT_BINARY_DIR}/triangle.frag.o
  COMMAND ${GLSLC} ${CMAKE_CURRENT_SOURCE_DIR}/shaders/triangle.frag -o ${CMAKE_CURRENT_BINARY_DIR}/triangle.frag.spv
  COMMAND ${LD} --format=binary -z noexecstack -r -o triangle.frag.o triangle.frag.spv
  COMMAND ${OBJCOPY} --rename-section .data=.rodata,alloc,load,readonly,data,contents triangle.frag.o
  DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/shaders/triangle.frag
  WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}
)
add_custom_command(
  OUTPUT ${CMAKE_CURRENT_BINARY_DIR}/triangle.vert.o
  COMMAND ${GLSLC} ${CMAKE_CURRENT_SOURCE_DIR}/shaders/triangle.vert -o ${CMAKE_CURRENT_BINARY_DIR}/triangle.vert.spv
  COMMAND ${LD} --format=binary -z noexecstack -r -o triangle.vert.o triangle.vert.spv
  COMMAND ${OBJCOPY} --rename-section .data=.rodata,alloc,load,readonly,data,contents triangle.vert.o
  DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/shaders/triangle.vert
  WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}
)
target_sources(castle PRIVATE
  ${CMAKE_CURRENT_BINARY_DIR}/triangle.frag.o
  ${CMAKE_CURRENT_BINARY_DIR}/triangle.vert.o
  shaders/triangle.frag
  shaders/triangle.vert
)


target_sources(castle PRIVATE
  ${CMAKE_SOURCE_DIR}/conanfile.py
  ${CMAKE_SOURCE_DIR}/.clang-format
)
add_custom_command(TARGET castle POST_BUILD
  COMMAND ${CMAKE_OBJCOPY} --only-keep-debug $<TARGET_FILE:castle> $<TARGET_FILE:castle>.dbg
  COMMAND ${CMAKE_STRIP} --strip-debug --strip-unneeded $<TARGET_FILE:castle>
  COMMAND ${CMAKE_OBJCOPY} --add-gnu-debuglink=$<TARGET_FILE:castle>.dbg $<TARGET_FILE:castle>
)
zip_sfx(castle
  textures/castle-0hit.png
  textures/castle-1hit.png
  textures/castle-2hit.png
  textures/castle-3hit.png

  textures/catapult-platform.png
  textures/catapult-arm.png
  textures/catapult-front-wheel.png
  textures/catapult-rear-wheel.png

  fonts/RuthlessSketch.ttf
)

add_subdirectory(vlk)
