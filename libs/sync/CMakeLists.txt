find_package(Catch2 REQUIRED)
find_package(capy REQUIRED)

cpp_unit(
  NAME sync
  STD cxx_std_26
  LIBS
    boost_capy
  TEST_LIBS
    Catch2::Catch2
    Catch2::Catch2WithMain
  TEST_ARGS --order rand --rng-seed time
)

target_compile_options(sync INTERFACE -Wno-error=interference-size -Wno-interference-size)
