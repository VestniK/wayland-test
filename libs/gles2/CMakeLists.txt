find_package(Catch2 REQUIRED)
find_package(glm REQUIRED)
find_package(OpenGL REQUIRED COMPONENTS OpenGL)

add_library(gles2)
target_compile_features(gles2 PUBLIC cxx_std_26)
target_link_libraries(gles2 PUBLIC
  memtricks
  OpenGL::OpenGL
  glm::glm
)
target_sources(gles2 PUBLIC
  FILE_SET CXX_MODULES
  FILES
    gles2.cppm
    attrib.cppm
    resource_handle.cppm
    resource.cppm
    textures.cppm
    uniform.cppm
)

add_executable(gles2.test)
set_property(TARGET gles2.test PROPERTY CXX_SCAN_FOR_MODULES On)
target_link_libraries(gles2.test PRIVATE
  gles2
  Catch2::Catch2
  Catch2::Catch2WithMain
)
target_sources(gles2.test PRIVATE
  gl_resource.test.cpp
)
add_test(NAME gles2.test-test COMMAND gles2.test --order rand --rng-seed time)
