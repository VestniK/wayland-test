include(tool_targets)

find_package(Catch2 REQUIRED)
find_package(thinsys REQUIRED)

add_library(shaders2consts.lib)
target_compile_features(shaders2consts.lib PUBLIC cxx_std_26)
target_link_libraries(shaders2consts.lib PUBLIC
  thinsys-io
)
target_sources(shaders2consts.lib PUBLIC
  FILE_SET CXX_MODULES
  FILES
    include.cppm
    shaders2consts.cppm
    split_shaders.cppm
)

add_executable(shaders2consts main.cpp)
target_compile_features(shaders2consts PUBLIC cxx_std_26)
target_link_libraries(shaders2consts PUBLIC
  cli
  shaders2consts.lib
)
set_property(TARGET shaders2consts PROPERTY CXX_SCAN_FOR_MODULES On)
tool_target(shaders2consts)

add_executable(shaders2consts.test)
set_property(TARGET shaders2consts.test PROPERTY CXX_SCAN_FOR_MODULES On)
target_link_libraries(shaders2consts.test PRIVATE
  shaders2consts.lib
  testmatchers
  testprinters
  Catch2::Catch2
  Catch2::Catch2WithMain
)
target_sources(shaders2consts.test PRIVATE
  include.test.cpp
  split_shaders.test.cpp
)
add_test(NAME shaders2consts.test-test COMMAND shaders2consts.test --order rand --rng-seed time)
