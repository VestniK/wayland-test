find_package(Catch2 REQUIRED)

add_library(testmatchers)
target_compile_features(testmatchers PUBLIC cxx_std_26)
target_link_libraries(testmatchers PUBLIC
  Catch2::Catch2
)
target_sources(testmatchers PUBLIC
  FILE_SET CXX_MODULES
  FILES
    testmatchers.cppm
    expected.cppm
    ordering.cppm
    ranges.cppm
)
