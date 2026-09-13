find_package(OpenGL REQUIRED COMPONENTS EGL)
find_package(spdlog REQUIRED)

add_library(eglctx)
target_compile_features(eglctx PRIVATE cxx_std_26)
target_link_libraries(eglctx PUBLIC
  OpenGL::EGL
  spdlog::spdlog
  wlwnd
  Wayland::egl
)

target_sources(eglctx PUBLIC
  FILE_SET CXX_MODULES
  FILES
    egl.cppm
    eglctx.cppm
    gles_context.cppm
)
