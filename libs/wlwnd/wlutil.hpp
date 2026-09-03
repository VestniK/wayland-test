#pragma once

#include <memory>
#include <string_view>

#include <ivi-application.h>
#include <wayland-client.h>
#include <xdg-shell.h>

#include <libs/geom/geom.hpp>

struct wl_egl_window;
struct wl_egl_window;
extern "C" {
void wl_egl_window_destroy(struct wl_egl_window* egl_window);
}

namespace wl {

using std::literals::operator""sv;

struct deleter {
  void operator()(wl_buffer* ptr) noexcept;
  void operator()(wl_callback* ptr) noexcept;
  void operator()(wl_compositor* ptr) noexcept;
  void operator()(wl_display* ptr) noexcept;
  void operator()(wl_egl_window* ptr) noexcept { wl_egl_window_destroy(ptr); }
  void operator()(wl_event_queue* ptr) noexcept;
  void operator()(wl_keyboard* ptr) noexcept;
  void operator()(wl_output* ptr) noexcept;
  void operator()(wl_pointer* ptr) noexcept;
  void operator()(wl_registry* ptr) noexcept;
  void operator()(wl_seat* ptr) noexcept;
  void operator()(wl_shell* ptr) noexcept;
  void operator()(wl_shell_surface* ptr) noexcept;
  void operator()(wl_shm* ptr) noexcept;
  void operator()(wl_shm_pool* ptr) noexcept;
  void operator()(wl_subcompositor* ptr) noexcept;
  void operator()(wl_subsurface* ptr) noexcept;
  void operator()(wl_surface* ptr) noexcept;

  void operator()(ivi_application* ptr) noexcept;
  void operator()(ivi_surface* ptr) noexcept;
  void operator()(xdg_wm_base* ptr) noexcept;
  void operator()(xdg_surface* ptr) noexcept;
  void operator()(xdg_toplevel* ptr) noexcept;
};
template <typename T>
using unique_ptr = std::unique_ptr<T, deleter>;

template <typename Service>
struct service_trait;

template <>
struct service_trait<wl_compositor> {
  static constexpr auto name = "wl_compositor"sv;
  static constexpr const wl_interface* iface = &wl_compositor_interface;
};

template <>
struct service_trait<wl_shell> {
  static constexpr auto name = "wl_shell"sv;
  static constexpr const wl_interface* iface = &wl_shell_interface;
};

template <>
struct service_trait<wl_shm> {
  static constexpr auto name = "wl_shm"sv;
  static constexpr const wl_interface* iface = &wl_shm_interface;
};

template <>
struct service_trait<wl_output> {
  static constexpr auto name = "wl_output"sv;
  static constexpr const wl_interface* iface = &wl_output_interface;
};

template <>
struct service_trait<ivi_application> {
  static constexpr auto name = "ivi_application"sv;
  static constexpr const wl_interface* iface = &ivi_application_interface;
};

template <>
struct service_trait<xdg_wm_base> {
  static constexpr auto name = "xdg_wm_base"sv;
  static constexpr const wl_interface* iface = &xdg_wm_base_interface;
};

template <typename Service>
auto bind(wl_registry* reg, uint32_t id, uint32_t ver) {
  return unique_ptr<Service>{
      reinterpret_cast<Service*>(wl_registry_bind(reg, id, service_trait<Service>::iface, ver))
  };
}

enum class fixed_t : wl_fixed_t {};
inline int to_int(fixed_t val) noexcept { return wl_fixed_to_int(static_cast<wl_fixed_t>(val)); }
inline double to_double(fixed_t val) noexcept { return wl_fixed_to_double(static_cast<wl_fixed_t>(val)); }
inline fixed_t to_fixed(int val) noexcept { return fixed_t{wl_fixed_from_int(val)}; }
inline fixed_t to_fixed(double val) noexcept { return fixed_t{wl_fixed_from_double(val)}; }

template <typename T>
constexpr bool operator==(basic_size<T> lhs, basic_size<T> rhs) {
  return lhs.width == rhs.width && lhs.height == rhs.height;
}

enum class millimeters : int32_t {};
using physical_size = basic_size<millimeters>;

} // namespace wl
