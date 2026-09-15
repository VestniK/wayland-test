find_package(freetype REQUIRED)
find_package(PNG NO_MODULE REQUIRED)
find_package(spdlog REQUIRED)
find_package(thinsys REQUIRED)

add_library(img)
target_compile_features(img PUBLIC cxx_std_26)
target_link_libraries(img PUBLIC
  geom
  Freetype::Freetype
  thinsys-io
  PNG::PNG
  spdlog::spdlog
)
target_sources(img PUBLIC
  FILE_SET CXX_MODULES
  FILES
    img.cppm
    load.cppm
    pixel_fmt.cppm
    reader.cppm
    text.cppm
)
