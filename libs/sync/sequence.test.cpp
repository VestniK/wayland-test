#include <boost/capy/concept/context_awaitable.hpp>
#include <boost/capy/ex/run.hpp>
#include <boost/capy/ex/this_coro.hpp>
#include <boost/capy/task.hpp>

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_container_properties.hpp>
#include <catch2/matchers/catch_matchers_range_equals.hpp>

#include <stdexcept>
#include <string>

#include "executors_environment.test.hpp"
#include "sequence.hpp"

namespace {

boost::capy::task<int> twice(int x) { co_return 2 * x; }

lsync::sequence<int> start_generation() {
  auto exec = co_await boost::capy::this_coro::executor;
  for (int i = 1; i <= 5; ++i)
    co_yield co_await boost::capy::run(exec)(twice(i));
}

lsync::sequence<int> empty_sequence() { co_return; }

lsync::sequence<int> throwing_sequence() {
  co_yield 1;
  throw std::runtime_error{"generator failed"};
}

template <typename T>
boost::capy::task<std::vector<T>> collect(lsync::sequence<T> values) {
  std::vector<T> result;
  while (auto value = co_await values.next())
    result.push_back(std::move(*value));
  co_return result;
}

boost::capy::task<std::vector<int>> consume_first_two() {
  auto sequence = start_generation();
  std::vector<int> result;
  result.push_back((co_await sequence.next()).value());
  result.push_back((co_await sequence.next()).value());
  auto remaining = co_await collect(std::move(sequence));
  result.insert(result.end(), remaining.begin(), remaining.end());
  co_return result;
}

boost::capy::task<int> consume_empty_twice() {
  auto sequence = empty_sequence();
  if (co_await sequence.next())
    co_return 1;
  if (co_await sequence.next())
    co_return 2;
  co_return 0;
}

boost::capy::task<std::string> consume_large_text() {
  auto sequence = []() -> lsync::sequence<std::string> { co_yield std::string(1024, 'x'); }();
  auto value = co_await sequence.next();
  REQUIRE(value);
  co_return std::move(*value);
}

using Catch::Matchers::IsEmpty;
using Catch::Matchers::RangeEquals;

} // namespace

static_assert(boost::capy::ContextAwaitable<lsync::detail::item_awaitable<int>>);
static_assert(!std::copy_constructible<lsync::sequence<int>>);
static_assert(std::move_constructible<lsync::sequence<int>>);

SCENARIO("a sequence produces values across executor switches") {
  auto values = executors_environment::run<std::vector<int>>()(collect(start_generation()));
  // The generator and its consumer inherit the same pool executor. Every
  // twice() invocation is posted separately to the two-thread pool.
  REQUIRE_THAT(values.get(), RangeEquals({2, 4, 6, 8, 10}));
}

SCENARIO("a sequence supports empty, incremental, and repeated-end iteration") {
  GIVEN("an empty sequence") {
    auto future = executors_environment::run<std::vector<int>>()(collect(empty_sequence()));
    REQUIRE_THAT(future.get(), IsEmpty());
  }

  GIVEN("a nonempty sequence") {
    auto future = executors_environment::run<std::vector<int>>()(collect(start_generation()));
    REQUIRE_THAT(future.get(), RangeEquals({2, 4, 6, 8, 10}));
  }
}

SCENARIO("sequence values are consumed one at a time") {
  auto values = executors_environment::run<std::vector<int>>()(consume_first_two());
  REQUIRE_THAT(values.get(), RangeEquals({2, 4, 6, 8, 10}));
}

SCENARIO("an empty next awaitable can be awaited repeatedly") {
  auto result = executors_environment::run<int>()(consume_empty_twice());
  REQUIRE(result.get() == 0);
}

SCENARIO("a sequence propagates exceptions after previously yielded values") {
  auto result = executors_environment::run<std::vector<int>>()(collect(throwing_sequence()));
  REQUIRE_THROWS_WITH(result.get(), "generator failed");
}

SCENARIO("a sequence restores frame allocation after yielding") {
  auto text = executors_environment::run<std::string>()(consume_large_text());
  REQUIRE(text.get() == std::string(1024, 'x'));
}

SCENARIO("destroying a suspended sequence destroys its coroutine locals") {
  auto strong = std::make_shared<std::string>(std::string(1024, 'x'));
  auto weak = std::weak_ptr{strong};
  {
    auto sequence = [strong = std::move(strong)]() -> lsync::sequence<int> {
      std::string value(1024, 'x');
      co_yield value.size();
    }();
  }
  REQUIRE(weak.lock() == nullptr);
}
