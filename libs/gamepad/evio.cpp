#include "evio.hpp"

#include <cstring>
#include <format>

#include <boost/capy/buffers.hpp>

namespace evio {

namespace {

template <size_t Extent = std::dynamic_extent>
auto span2buf(std::span<std::byte, Extent> in) {
  return boost::capy::mutable_buffer(in.data(), in.size());
}

} // namespace

input_absinfo load_absinfo(boost::corosio::posix_stream_descriptor& dev, evio::axe axe) {
  input_absinfo axis_limits{};
  if (ioctl(dev.native_handle(), EVIOCGABS(axe.code), &axis_limits) == -1)
    throw std::system_error{
        errno, std::system_category(), std::format("ioctl(EVIOCGNAME({}))", axe.define_name)
    };
  return axis_limits;
}

std::expected<input_absinfo, evio::error>
load_absinfo(boost::corosio::posix_stream_descriptor& dev, gamepad::axis axis, gamepad::dimention coord) {
  return evio::axis2evcode(axis, coord).transform([&](auto axe) { return load_absinfo(dev, axe); });
}

input_id load_dev_id(boost::corosio::posix_stream_descriptor& dev) {
  input_id id;
  if (ioctl(dev.native_handle(), EVIOCGID, &id) == -1)
    throw std::system_error{errno, std::system_category(), "ioctl(EVIOCGID)"};
  return id;
}

std::string load_dev_name(boost::corosio::posix_stream_descriptor& dev) {
  std::string name;
  name.resize(256);
  if (ioctl(dev.native_handle(), EVIOCGNAME(name.size() - 1), name.data()) == -1)
    throw std::system_error{errno, std::system_category(), "ioctl(EVIOCGNAME)"};
  name.resize(std::strlen(name.data()));
  return name;
}

lsync::sequence<std::span<const input_event>> read_events(boost::corosio::posix_stream_descriptor& dev) {
  std::array<input_event, 32> events;
  while (dev.is_open()) {
    size_t bytes_read = 0;
    while (bytes_read == 0 || bytes_read % sizeof(input_event) != 0) {
      // TODO handle EOF properly
      auto [ec, read] =
          co_await dev.read_some(span2buf(std::as_writable_bytes(std::span{events}).subspan(bytes_read)));
      bytes_read += read;
    }
    co_yield std::span{events}.subspan(0, bytes_read / sizeof(input_event));
  }
}

} // namespace evio
