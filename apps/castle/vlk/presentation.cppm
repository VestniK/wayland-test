module;

#include <limits>
#include <span>

#include <vulkan/vulkan.hpp>
#include <vulkan/vulkan_raii.hpp>

export module vlk:presentation;

import :vma;

namespace vlk {

export class swapchain {
public:
  class frame;

  class available_framebuffer {
  public:
    available_framebuffer() noexcept = default;
    available_framebuffer(
        vk::ImageView msaa_view, vk::ImageView swapchain_view, vk::Image msaa_image, vk::Image swapchain_image,
        vk::Semaphore done_sem, uint32_t idx
    ) noexcept
        : msaa_view_{msaa_view}, swapchain_view_{swapchain_view}, msaa_image_{msaa_image},
          swapchain_image_{swapchain_image}, done_sem_{done_sem}, idx_{idx} {}

    available_framebuffer(const available_framebuffer&) = delete;
    available_framebuffer& operator=(const available_framebuffer&) = delete;

    available_framebuffer(available_framebuffer&&) noexcept = default;
    available_framebuffer& operator=(available_framebuffer&&) noexcept = default;

    ~available_framebuffer() noexcept = default;

    vk::ImageView color_view() const noexcept { return msaa_view_; }
    vk::ImageView swapchain_view() const noexcept { return swapchain_view_; }
    vk::Image color_image() const noexcept { return msaa_image_; }
    vk::Image swapchain_image() const noexcept { return swapchain_image_; }
    const vk::Semaphore& render_done_sem() const noexcept { return done_sem_; }

    void present(const vk::SwapchainKHR& swpchain, const vk::Queue& presentation_queue) const {
      const auto ec = make_error_code(presentation_queue.presentKHR(
          vk::PresentInfoKHR{}.setWaitSemaphores(done_sem_).setSwapchains(swpchain).setPImageIndices(&idx_)
      ));
      if (ec)
        throw std::system_error(ec, "vkQueuePresentKHR");
    }

  private:
    vk::ImageView msaa_view_;
    vk::ImageView swapchain_view_;
    vk::Image msaa_image_;
    vk::Image swapchain_image_;
    vk::Semaphore done_sem_;
    uint32_t idx_;
  };

public:
  swapchain() noexcept;
  swapchain(
      const vk::raii::Device& device, vma_allocator alloc, const vk::SwapchainCreateInfoKHR& swapchain_info,
      vk::SampleCountFlagBits samples
  );
  ~swapchain() noexcept;

  swapchain(swapchain&&) noexcept;
  swapchain& operator=(swapchain&&) noexcept;

  swapchain(const swapchain&) noexcept = delete;
  swapchain& operator=(const swapchain&) noexcept = delete;

  void clear() noexcept;

  vk::Format image_format() const noexcept { return swapchain_image_format_; }
  vk::Extent2D extent() const noexcept { return swapchain_extent_; }

  available_framebuffer acqure_framebuffer(const vk::Semaphore& image_available) const;

  void present(available_framebuffer&& fb, const vk::Queue& presentation_queue) const {
    fb.present(*swapchain_, presentation_queue);
  }

private:
  vk::raii::SwapchainKHR swapchain_{nullptr};
  allocated_resource<vk::Image> multisampling_img_;
  vk::raii::ImageView multisampling_view_{nullptr};
  std::vector<frame> frames_;
  vk::Format swapchain_image_format_;
  vk::Extent2D swapchain_extent_;
};

export class render_target {
public:
  render_target() noexcept = default;

  render_target(
      const vk::raii::Device& dev, vma_allocator alloc, vk::raii::Queue presentation_queue,
      vk::raii::SurfaceKHR surf, const vk::SwapchainCreateInfoKHR& swapchain_info,
      vk::SampleCountFlagBits samples
  )
      : presentation_queue_{std::move(presentation_queue)}, surf_{std::move(surf)},
        swapchain_{dev, alloc, swapchain_info, samples} {}

  void resize(
      const vk::raii::Device& dev, vma_allocator alloc, vk::SampleCountFlagBits samples,
      const vk::SwapchainCreateInfoKHR& swapchain_info, vk::Extent2D sz
  );

  vk::SurfaceKHR surface() const noexcept { return *surf_; }

  vk::Extent2D extent() const noexcept { return swapchain_.extent(); }

  vk::Format image_format() const noexcept { return swapchain_.image_format(); }

  class frame {
  public:
    frame() noexcept = default;
    frame(const render_target* parent, vk::Semaphore ready_to_present)
        : parent_{parent}, fb_{parent->swapchain_.acqure_framebuffer(ready_to_present)} {}

    vk::ImageView color_view() const { return fb_.color_view(); }
    vk::ImageView swapchain_view() const { return fb_.swapchain_view(); }
    vk::Image color_image() const { return fb_.color_image(); }
    vk::Image swapchain_image() const { return fb_.swapchain_image(); }
    vk::Semaphore render_done_sem() { return fb_.render_done_sem(); }

    void present() && { parent_->swapchain_.present(std::move(fb_), *parent_->presentation_queue_); }

  private:
    const render_target* parent_ = nullptr;
    swapchain::available_framebuffer fb_;
  };

  frame start_frame(vk::Semaphore ready_to_present) const { return {this, ready_to_present}; }

private:
  vk::raii::Queue presentation_queue_{nullptr};
  vk::raii::SurfaceKHR surf_{nullptr};
  swapchain swapchain_;
};

} // namespace vlk

namespace vlk {

class swapchain::frame {
public:
  constexpr frame() noexcept = default;

  frame(
      const vk::raii::Device& dev, vk::ImageView multisampling_view, vk::Image multisampling_image,
      vk::Image image, vk::Extent2D extent, vk::Format fmt
  )
      : view_{
            dev, vk::ImageViewCreateInfo{}
                     .setImage(image)
                     .setViewType(vk::ImageViewType::e2D)
                     .setFormat(fmt)
                     .setSubresourceRange(
                         vk::ImageSubresourceRange{}
                             .setAspectMask(vk::ImageAspectFlagBits::eColor)
                             .setLevelCount(1)
                             .setLayerCount(1)
                     )
        },
        image_{image}, msaa_view_{multisampling_view}, msaa_image_{multisampling_image},
        render_finished_{dev, vk::SemaphoreCreateInfo{}} {}

  static std::vector<frame> from_images(
      const vk::raii::Device& dev, vk::ImageView multisampling_view, vk::Image multisampling_image,
      std::span<const vk::Image> images, vk::Extent2D extent, vk::Format fmt
  ) {
    std::vector<frame> res;
    res.reserve(images.size());
    for (vk::Image img : images)
      res.push_back({dev, multisampling_view, multisampling_image, img, extent, fmt});
    return res;
  }

  vk::ImageView image_view() const noexcept { return *view_; }
  vk::Image image() const noexcept { return image_; }
  vk::ImageView multisampling_view() const noexcept { return msaa_view_; }
  vk::Image multisampling_image() const noexcept { return msaa_image_; }
  vk::Semaphore render_done_sem() const noexcept { return *render_finished_; }

private:
  vk::raii::ImageView view_{nullptr};
  vk::Image image_{};
  vk::ImageView msaa_view_{};
  vk::Image msaa_image_{};
  vk::raii::Semaphore render_finished_{nullptr};
};

swapchain::swapchain() noexcept = default;

swapchain::swapchain(
    const vk::raii::Device& device, vma_allocator alloc, const vk::SwapchainCreateInfoKHR& swapchain_info,
    vk::SampleCountFlagBits samples
)
    : swapchain_{device, swapchain_info},
      multisampling_img_{
          alloc.allocate_color_attachment(swapchain_info.imageFormat, samples, swapchain_info.imageExtent)
      },
      swapchain_image_format_{swapchain_info.imageFormat}, swapchain_extent_{swapchain_info.imageExtent} {
  multisampling_view_ = device.createImageView(
      vk::ImageViewCreateInfo{}
          .setImage(multisampling_img_.resource())
          .setViewType(vk::ImageViewType::e2D)
          .setFormat(swapchain_image_format_)
          .setSubresourceRange(
              vk::ImageSubresourceRange{}
                  .setAspectMask(vk::ImageAspectFlagBits::eColor)
                  .setLevelCount(1)
                  .setLayerCount(1)
          )
  );
  frames_ = frame::from_images(
      device, *multisampling_view_, multisampling_img_.resource(), swapchain_.getImages(),
      swapchain_info.imageExtent, swapchain_info.imageFormat
  );
}

swapchain::~swapchain() noexcept = default;

swapchain::swapchain(swapchain&&) noexcept = default;
swapchain& swapchain::operator=(swapchain&&) noexcept = default;

void swapchain::clear() noexcept {
  frames_.clear();
  swapchain_.clear();
}

swapchain::available_framebuffer swapchain::acqure_framebuffer(const vk::Semaphore& image_available) const {
  const auto [res, idx] = swapchain_.acquireNextImage(std::numeric_limits<uint32_t>::max(), image_available);
  auto ec = make_error_code(res);
  if (ec)
    throw std::system_error(ec, "vkAcquireNextImageKHR");
  assert(idx < frames_.size());
  return {frames_[idx].multisampling_view(), frames_[idx].image_view(), frames_[idx].multisampling_image(),
          frames_[idx].image(),             frames_[idx].render_done_sem(), idx};
}

void render_target::resize(
    const vk::raii::Device& dev, vma_allocator alloc, vk::SampleCountFlagBits samples,
    const vk::SwapchainCreateInfoKHR& swapchain_info, vk::Extent2D sz
) {
  swapchain_.clear();
  swapchain_ = swapchain{dev, alloc, swapchain_info, samples};
}

} // namespace vlk