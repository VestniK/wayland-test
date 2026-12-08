#include <boost/corosio/posix_stream_descriptor.hpp>

#include <libs/wlwnd/event_loop.hpp>
#include <libs/wlwnd/ui_category.hpp>

event_loop::event_loop(const char* display) : display_{wl_display_connect(display)} {
  if (!display_)
    throw std::system_error{errno, std::system_category(), "wl_display_connect"};
}

void event_loop::dispatch() noexcept { wl_display_dispatch(display_.get()); }

void event_loop::dispatch_pending() noexcept { wl_display_dispatch_pending(display_.get()); }

boost::capy::task<void> event_loop::dispatch_once(boost::corosio::io_context::executor_type exec) {
  if (wl_display_prepare_read(&get_display()) != 0) {
    dispatch_pending();
    co_return;
  }
  wl_display_flush(&get_display());
  boost::corosio::posix_stream_descriptor conn{exec};
  if (auto ec = conn.assign(wl_display_get_fd(&get_display())))
    throw std::system_error{ec, "corosio::posix_stream_descriptor::assign"};
  try {
    co_await conn.wait(boost::corosio::wait_type::read);
  } catch (...) {
    (void)conn.release();
    wl_display_cancel_read(&get_display());
    throw;
  }
  (void)conn.release();
  wl_display_read_events(&get_display());
  heartbeat_.beat();
  dispatch_pending();
  co_return;
}
