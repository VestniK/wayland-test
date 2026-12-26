#pragma once

#include <boost/capy/ex/context_awaitable_promise_base.hpp>
#include <boost/capy/ex/frame_allocator.hpp>

#include <cassert>
#include <concepts>
#include <coroutine>
#include <exception>
#include <optional>
#include <type_traits>
#include <utility>

namespace lsync::detail {

template <typename T>
class sequence_promise;

template <typename T>
class item_awaitable;

} // namespace sync::detail

namespace lsync {

template <typename T>
class [[nodiscard]] sequence {
  static_assert(
      (!std::is_const_v<T> && !std::is_volatile_v<T>) && std::is_object_v<T>,
      "sequence<T> requires a cv-unqualified object type"
  );

public:
  using promise_type = detail::sequence_promise<T>;

  sequence(const sequence&) = delete;
  sequence& operator=(const sequence&) = delete;

  sequence(sequence&& other) noexcept : handle_{std::exchange(other.handle_, nullptr)} {}

  sequence& operator=(sequence&& other) noexcept {
    if (this != &other) {
      if (handle_)
        handle_.destroy();
      handle_ = std::exchange(other.handle_, nullptr);
    }
    return *this;
  }

  ~sequence() {
    if (handle_)
      handle_.destroy();
  }

  detail::item_awaitable<T> next();

private:
  using handle_type = std::coroutine_handle<promise_type>;

  explicit sequence(handle_type handle) noexcept : handle_{handle} {}

private:
  friend promise_type;
  friend detail::item_awaitable<T>;

  handle_type handle_;
};

} // namespace sync

namespace lsync::detail {

template <typename T>
class sequence_promise : public boost::capy::context_awaitable_promise_base<sequence_promise<T>> {
private:
  struct transfer_awaiter {
    sequence_promise* promise;

    bool await_ready() const noexcept { return false; }

    std::coroutine_handle<> await_suspend(std::coroutine_handle<>) const noexcept {
      return promise->continuation();
    }

    void await_resume() const noexcept {}
  };

public:
  lsync::sequence<T> get_return_object() noexcept {
    return lsync::sequence<T>{std::coroutine_handle<sequence_promise>::from_promise(*this)};
  }

  auto initial_suspend() noexcept {
    struct awaiter {
      sequence_promise* promise;

      bool await_ready() const noexcept { return false; }
      void await_suspend(std::coroutine_handle<>) const noexcept {}

      void await_resume() const noexcept {
        boost::capy::set_current_frame_allocator(promise->environment()->frame_allocator);
      }
    };
    return awaiter{this};
  }

  transfer_awaiter final_suspend() noexcept { return {this}; }

  template <std::convertible_to<T> U>
  transfer_awaiter yield_value(U&& value) {
    value_.emplace(std::forward<U>(value));
    return {this};
  }

  void return_void() noexcept {}
  void unhandled_exception() noexcept { exception_ = std::current_exception(); }

public:
  std::optional<T> value_;
  std::exception_ptr exception_;
};

template <typename T>
class [[nodiscard]] item_awaitable {
public:
  explicit item_awaitable(lsync::sequence<T>& owner) noexcept
      : owner_{&owner}, handle_{std::exchange(owner.handle_, nullptr)} {}

  item_awaitable(const item_awaitable&) = delete;
  item_awaitable& operator=(const item_awaitable&) = delete;
  item_awaitable& operator=(item_awaitable&&) = delete;

  item_awaitable(item_awaitable&& other) noexcept
      : owner_{std::exchange(other.owner_, nullptr)}, handle_{std::exchange(other.handle_, nullptr)} {}

  ~item_awaitable() {
    if (handle_)
      handle_.destroy();
  }

  bool await_ready() const noexcept { return !handle_ || handle_.done(); }

  std::coroutine_handle<>
  await_suspend(std::coroutine_handle<> continuation, const boost::capy::await_context* env) noexcept {
    assert(handle_);
    handle_.promise().set_continuation(continuation);
    handle_.promise().set_environment(env);
    return handle_;
  }

  std::optional<T> await_resume() {
    auto handle = std::exchange(handle_, nullptr);
    if (auto* owner = std::exchange(owner_, nullptr))
      owner->handle_ = handle;
    if (!handle)
      return std::nullopt;

    auto& promise = handle.promise();
    if (promise.exception_)
      std::rethrow_exception(promise.exception_);
    if (handle.done())
      return std::nullopt;
    return std::exchange(promise.value_, std::nullopt);
  }

private:
  lsync::sequence<T>* owner_;
  std::coroutine_handle<sequence_promise<T>> handle_;
};

} // namespace sync::detail

namespace lsync {

template <typename T>
detail::item_awaitable<T> sequence<T>::next() {
  assert(handle_);
  return detail::item_awaitable<T>{*this};
}

} // namespace sync
