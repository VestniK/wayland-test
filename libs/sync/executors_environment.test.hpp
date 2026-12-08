#pragma once

#include <future>
#include <memory>

#include <boost/capy/ex/run_async.hpp>
#include <boost/capy/ex/thread_pool.hpp>

#include <catch2/reporters/catch_reporter_event_listener.hpp>
#include <catch2/reporters/catch_reporter_registrars.hpp>

namespace detail {

template <typename R>
struct promise_handler {
  std::promise<R> promise;

  template <typename T>
  void operator()(T&& val) {
    promise.set_value(std::forward<T>(val));
  }
  void operator()()
    requires std::is_void_v<R>
  {
    promise.set_value();
  }
  void operator()(std::exception_ptr err) { promise.set_exception(err); }
};

template <boost::capy::Executor Ex, typename R, typename Alloc>
class future_wrapper : public boost::capy::run_async_wrapper<Ex, promise_handler<R>, Alloc> {
public:
  future_wrapper(Ex ex, std::stop_token st, std::promise<R> prom, std::future<R> fut, Alloc a)
      : boost::capy::run_async_wrapper<Ex, promise_handler<R>, Alloc>{
            ex, std::move(st), promise_handler<R>{std::move(prom)}, std::move(a)
        },
        res_{std::move(fut)} {}

  template <boost::capy::ContextRunnable Task>
  std::future<R> operator()(Task t) && {
    static_cast<boost::capy::run_async_wrapper<Ex, promise_handler<R>, Alloc>&&>(*this)(std::move(t));
    return std::move(res_);
  }

private:
  std::future<R> res_;
};

} // namespace detail

class executors_environment : public Catch::EventListenerBase {
public:
  using Catch::EventListenerBase::EventListenerBase;

  void testRunStarting(const Catch::TestRunInfo&) override;
  void testRunEnded(const Catch::TestRunStats&) override;

  static boost::capy::thread_pool::executor_type pool_executor();

  template <typename R>
  static auto run() {
    std::promise<R> prom;
    std::future<R> fut = prom.get_future();
    auto* mr = pool_executor().context().get_frame_allocator();
    return detail::future_wrapper<boost::capy::thread_pool::executor_type, R, std::pmr::memory_resource*>{
        pool_executor(), std::stop_token{}, std::move(prom), std::move(fut), mr
    };
  }

private:
  struct environment_data;

  static std::unique_ptr<environment_data> environment_data_instance;
};
