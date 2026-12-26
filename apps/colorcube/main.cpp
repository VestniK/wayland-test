#include <iostream>
#include <span>

#include <boost/capy/ex/run_async.hpp>
#include <boost/capy/task.hpp>

#include <apps/colorcube/draw_scene.hpp>
#include <apps/colorcube/listen_gamepad.hpp>

#include <libs/corort/executors.hpp>

import cli;
import colorcube.controller;

using namespace std::literals;

namespace {

struct opts {
  const char* display =
      args::option<const char*>{
          "-d", "--display",
          "Specify wayland display. Current session default is used if nothing is specified."
      }
          .default_value(nullptr);
};

} // namespace

namespace co {

unsigned min_threads = 3;

boost::capy::task<int> main(io_executor io_exec, pool_executor pool_exec, std::span<char*> args) {
  if (get_flag(args, "-h")) {
    args::usage<opts>(args[0], std::cout);
    std::cout << '\n';
    args::args_help<opts>(std::cout);
    co_return EXIT_SUCCESS;
  }
  const auto opt = args::parse<opts>(args);

  scene::controller controller;

  // TODO: previous way: `co_await(draw_scene || listen_gamepad);` looks safer since cancelation
  // of the never ending `listen_gamepad` after `draw_scene` exit was handled by the library.
  std::stop_source stop;
  boost::capy::run_async(io_exec, stop.get_token())(listen_gamepad(io_exec, controller));
  co_await draw_scene(io_exec, pool_exec, controller, opt.display);
  stop.request_stop();

  co_return EXIT_SUCCESS;
}

} // namespace co
