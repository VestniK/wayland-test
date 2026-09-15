find_package(Catch2 REQUIRED)

add_library(testprinters)
target_compile_features(testprinters PUBLIC cxx_std_26)
target_link_libraries(testprinters PUBLIC
  Catch2::Catch2
)
target_sources(testprinters PUBLIC
  FILE_SET CXX_MODULES
  FILES
    expected.cppm
    testprinters.cppm
)