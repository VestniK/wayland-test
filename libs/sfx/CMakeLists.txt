find_package(Catch2 REQUIRED)
find_package(thinsys REQUIRED)

add_library(sfx)
target_compile_features(sfx PUBLIC cxx_std_26)
target_link_libraries(sfx PUBLIC
  thinsys-io
  memtricks
)
target_sources(sfx PUBLIC
  FILE_SET CXX_MODULES
  FILES
    archive.cppm
    sfx.cppm
    zip.cppm
)

add_executable(sfx.test)
set_property(TARGET sfx.test PROPERTY CXX_SCAN_FOR_MODULES On)
target_link_libraries(sfx.test PRIVATE
  sfx
  Catch2::Catch2
  Catch2::Catch2WithMain
)
target_sources(sfx.test PRIVATE
  sfx.test.cpp
)
zip_sfx(sfx.test
  a.txt
  b.txt
)
add_test(NAME sfx.test-test COMMAND sfx.test --order rand --rng-seed time)
