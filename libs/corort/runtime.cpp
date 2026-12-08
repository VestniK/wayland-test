#include <filesystem>
#include <print>
#include <span>
#include <thread>
#include <variant>

#include <boost/capy/ex/run_async.hpp>
#include <boost/capy/task.hpp>

#include <spdlog/cfg/env.h>
#include <spdlog/sinks/stdout_color_sinks.h>
#include <spdlog/sinks/systemd_sink.h>
#include <spdlog/spdlog.h>

#include <libs/corort/executors.hpp>

namespace {

void setup_logger(const std::string& app_name) {
  auto journald = std::make_shared<spdlog::sinks::systemd_sink_mt>(app_name, true);
  spdlog::default_logger()->sinks() = {journald};
#if !defined(NDEBUG)
  auto term = std::make_shared<spdlog::sinks::stderr_color_sink_mt>(spdlog::color_mode::automatic);
  spdlog::default_logger()->sinks().push_back(term);
#endif
  spdlog::cfg::load_env_levels();
}

} // namespace

namespace co {

extern boost::capy::task<int> main(io_executor io_exec, pool_executor pool_exec, std::span<char*> args);
extern unsigned min_threads;

} // namespace co

int main(int argc, char** argv) {
  setup_logger(std::filesystem::path{argv[0]}.filename().string());

  boost::corosio::io_context io;
  boost::capy::thread_pool pool{std::max(co::min_threads, std::thread::hardware_concurrency()) - 1};

  std::variant<std::monostate, int, std::exception_ptr> rc;
  boost::capy::run_async(
    io.get_executor(),
    [&rc](int res) {rc = res;},
    [&rc](std::exception_ptr ep) {rc = std::move(ep);}
  )(co::main(io.get_executor(), pool.get_executor(), {argv, argv + argc}));

  io.run();
  pool.stop();
  pool.join();

  switch (rc.index()) {
  case 0:
    std::println(stderr, "Interrupted");
    break;
  case 1:
    return std::get<int>(rc);
  case 2:
    std::rethrow_exception(std::get<std::exception_ptr>(rc));
  }
  return EXIT_FAILURE;
}
