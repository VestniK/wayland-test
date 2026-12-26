add_subdirectory(types)

find_package(capy REQUIRED)
find_package(corosio REQUIRED)
find_package(Catch2 REQUIRED)
find_package(spdlog REQUIRED)
find_package(thinsys REQUIRED)

find_package(PkgConfig REQUIRED)
pkg_check_modules(UDEV REQUIRED IMPORTED_TARGET libudev)

cpp_unit(
  NAME gamepad
  STD cxx_std_26
  LIBS
    sync
    thinsys-io
    PkgConfig::UDEV
    spdlog::spdlog
    boost_capy
    boost_corosio
    gamepad-types
  TEST_LIBS
    Catch2::Catch2
    Catch2::Catch2WithMain
  TEST_ARGS --order rand --rng-seed time
)
option(TRACE_GAMEPAD_EVENTS Off "Enable all gamepad events tracing")
if (TRACE_GAMEPAD_EVENTS)
  target_compile_definitions(gamepad PRIVATE SPDLOG_ACTIVE_LEVEL=trace)
endif()
