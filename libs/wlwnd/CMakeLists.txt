find_package(Catch2 REQUIRED)
find_package(capy REQUIRED)
find_package(corosio REQUIRED)
find_package(spdlog REQUIRED)
find_package(thinsys REQUIRED)

cpp_unit(
  NAME wlwnd
  STD cxx_std_26
  LIBS
    anime
    sync
    geom
    Wayland::client
    boost_capy
    boost_corosio
    spdlog::spdlog
    thinsys-io
    xdg
  TEST_LIBS
    Catch2::Catch2
    Catch2::Catch2WithMain
  TEST_ARGS --order rand --rng-seed time
)
target_wl_protocol(wlwnd
  NAME xdg-shell
  URL https://gitlab.freedesktop.org/wayland/wayland-protocols/-/raw/1.49/stable/xdg-shell/xdg-shell.xml?ref_type=tags
  SHA256 7ba7f9c8473deee674cb1f154a18abd0bb0cc072604fc055b0c15e459fc4c7df
)
target_wl_protocol(wlwnd
  NAME ivi-application
  URL https://raw.githubusercontent.com/COVESA/wayland-ivi-extension/2.3.2/protocol/ivi-application.xml
  SHA256 34affef72f270d9bac7f4f4ff9176be157940923dc7f0d7622fc66683bc116dd
)

set_property(TARGET wlwnd PROPERTY CXX_SCAN_FOR_MODULES On)
