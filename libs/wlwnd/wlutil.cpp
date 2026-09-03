#include "wlutil.hpp"

#include <ivi-application.h>
#include <wayland-client.h>
#include <xdg-shell.h>

namespace wl {

void deleter::operator()(wl_buffer* ptr) noexcept { wl_buffer_destroy(ptr); }
void deleter::operator()(wl_callback* ptr) noexcept { wl_callback_destroy(ptr); }
void deleter::operator()(wl_compositor* ptr) noexcept { wl_compositor_destroy(ptr); }
void deleter::operator()(wl_display* ptr) noexcept { wl_display_disconnect(ptr); }
void deleter::operator()(wl_event_queue* ptr) noexcept { wl_event_queue_destroy(ptr); }
void deleter::operator()(wl_keyboard* ptr) noexcept { wl_keyboard_destroy(ptr); }
void deleter::operator()(wl_output* ptr) noexcept { wl_output_destroy(ptr); }
void deleter::operator()(wl_pointer* ptr) noexcept { wl_pointer_destroy(ptr); }
void deleter::operator()(wl_registry* ptr) noexcept { wl_registry_destroy(ptr); }
void deleter::operator()(wl_seat* ptr) noexcept { wl_seat_destroy(ptr); }
void deleter::operator()(wl_shell* ptr) noexcept { wl_shell_destroy(ptr); }
void deleter::operator()(wl_shell_surface* ptr) noexcept { wl_shell_surface_destroy(ptr); }
void deleter::operator()(wl_shm* ptr) noexcept { wl_shm_destroy(ptr); }
void deleter::operator()(wl_shm_pool* ptr) noexcept { wl_shm_pool_destroy(ptr); }
void deleter::operator()(wl_subcompositor* ptr) noexcept { wl_subcompositor_destroy(ptr); }
void deleter::operator()(wl_subsurface* ptr) noexcept { wl_subsurface_destroy(ptr); }
void deleter::operator()(wl_surface* ptr) noexcept { wl_surface_destroy(ptr); }

void deleter::operator()(ivi_application* ptr) noexcept { ivi_application_destroy(ptr); }
void deleter::operator()(ivi_surface* ptr) noexcept { ivi_surface_destroy(ptr); }
void deleter::operator()(xdg_wm_base* ptr) noexcept { xdg_wm_base_destroy(ptr); }
void deleter::operator()(xdg_surface* ptr) noexcept { xdg_surface_destroy(ptr); }
void deleter::operator()(xdg_toplevel* ptr) noexcept { xdg_toplevel_destroy(ptr); }

} // namespace wl
