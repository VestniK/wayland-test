module;

#include <wayland-egl.h>

#include <EGL/egl.h>

#include <spdlog/spdlog.h>

#include <libs/sync/channel.hpp>

#include <libs/wlwnd/renderer.hpp>
#include <libs/wlwnd/vsync_frames.hpp>
#include <libs/wlwnd/wlutil.hpp>

export module eglctx:gles_context;

import :egl;

export class gles_context {
public:
  gles_context(wl_display& display, wl_surface& surf, size sz);
  ~gles_context() noexcept;

  gles_context(const gles_context&) = delete;
  gles_context& operator=(const gles_context&) = delete;
  gles_context(gles_context&&) = delete;
  gles_context& operator=(gles_context&&) = delete;

  [[nodiscard]] size get_size() const noexcept;
  bool resize(size sz);
  egl::surface& egl_surface() noexcept { return egl_surface_; }

private:
  egl::surface egl_surface_;
  wl::unique_ptr<wl_egl_window> egl_wnd_;
};

export template <renderer Renderer, typename... A>
  requires std::constructible_from<Renderer, A...>
animation_function make_gles_animation_function(A&&... a) {
  return [... args = std::forward<A>(a)](
             wl_display& display, wl_surface& surf, vsync_frames& frames,
             value_update_channel<size>& resize_channel
         ) mutable {
    gles_context ctx(display, surf, resize_channel.get_current());
    spdlog::debug("OpenGL ES2 context created");

    ctx.egl_surface().swap_buffers();
    Renderer render{std::move(args)...};
    render.resize(ctx.get_size());

    for (auto frame_time : frames.iter()) {
      if (const auto sz = resize_channel.get_update()) {
        ctx.resize(sz.value());
        render.resize(sz.value());
      }

      render.draw(frame_time);
      ctx.egl_surface().swap_buffers();
    }
    spdlog::debug("rendering finished");
  };
}

namespace {

egl::context make_egl_context(wl_display& display) {
  egl::display egl_display{display};
  egl_display.bind_api(EGL_OPENGL_ES_API);
  EGLint count;
  // clang-format off
  const EGLint cfg_attr[] = {
      EGL_SURFACE_TYPE, EGL_WINDOW_BIT,
      EGL_RED_SIZE, 8,
      EGL_GREEN_SIZE, 8,
      EGL_BLUE_SIZE, 8,
      EGL_ALPHA_SIZE, 8,
      EGL_DEPTH_SIZE, 24,
      EGL_STENCIL_SIZE, 8,
      EGL_RENDERABLE_TYPE, EGL_OPENGL_ES2_BIT,
      EGL_NONE};
  // clang-format on
  EGLConfig cfg;
  if (eglChooseConfig(egl_display.native_handle(), cfg_attr, &cfg, 1, &count) == EGL_FALSE)
    throw std::system_error{eglGetError(), egl::category(), "eglChooseConfig"};

  eglSwapInterval(egl_display.native_handle(), 0);
  return egl::context{std::move(egl_display), cfg};
}

} // namespace

gles_context::gles_context(wl_display& display, wl_surface& surf, size sz)
    : egl_surface_(make_egl_context(display)), egl_wnd_{wl_egl_window_create(&surf, sz.width, sz.height)} {
  egl_surface_.set_window(*egl_wnd_);
  egl_surface_.make_current();
}

gles_context::~gles_context() noexcept { egl_surface_.release_thread(); }

[[nodiscard]] size gles_context::get_size() const noexcept {
  size sz;
  wl_egl_window_get_attached_size(egl_wnd_.get(), &sz.width, &sz.height);
  return sz;
}

bool gles_context::resize(size sz) {
  if (egl_wnd_ && get_size() == sz)
    return false;

  wl_egl_window_resize(egl_wnd_.get(), sz.width, sz.height, 0, 0);
  egl_surface_.make_current();
  return true;
}
