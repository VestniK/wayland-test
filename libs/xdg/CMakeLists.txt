add_library(xdg)
target_compile_features(xdg PUBLIC cxx_std_26)
target_sources(xdg PUBLIC
  FILE_SET CXX_MODULES
  FILES
    xdg.cppm
)