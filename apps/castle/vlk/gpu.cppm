module;

#include <algorithm>
#include <ranges>

#include <spdlog/spdlog.h>

#include <libs/memtricks/projections.hpp>
#include <libs/memtricks/sorted_array.hpp>

#include <vulkan/vulkan.hpp>
#include <vulkan/vulkan_raii.hpp>

export module vlk:gpu;

import :cmds;
import :vma;

namespace vlk {

export class device_queue_families {
public:
  static std::optional<device_queue_families> find(vk::PhysicalDevice dev, vk::SurfaceKHR surf);

  device_queue_families() noexcept = default;
  device_queue_families(uint32_t graphics, uint32_t presentation) noexcept
      : families_{graphics, presentation}, graphics_{0}, presentation_{1} {}

  std::span<const uint32_t> families() const noexcept { return families_; }
  uint32_t graphics() const noexcept { return families_[graphics_]; }
  uint32_t presentation() const noexcept { return families_[presentation_]; }

private:
  std::array<uint32_t, 2> families_{};
  size_t graphics_{0};
  size_t presentation_{0};
};

export class gpu {
public:
  gpu() noexcept = default;
  gpu(vk::raii::Instance&& inst, vk::raii::PhysicalDevice&& dev, device_queue_families families);

  const vk::raii::Device& dev() const noexcept { return device_; }
  vma_allocator allocator() const noexcept { return vma_allocator{alloc_}; }

  vk::raii::Queue create_graphics_queue() const { return device_.getQueue(families_.graphics(), 0); }
  vk::raii::Queue create_presentation_queue() const { return device_.getQueue(families_.presentation(), 0); }

  vk::PhysicalDeviceMemoryProperties memory_properties() const noexcept {
    return phydev_.getMemoryProperties();
  }
  vk::PhysicalDeviceLimits limits() const noexcept { return phydev_.getProperties().limits; }

  vk::SampleCountFlagBits find_max_usable_samples() const noexcept;

  std::optional<vk::Format> find_compatible_format_for(vk::SurfaceKHR surf) const;

  vk::SwapchainCreateInfoKHR
  make_swapchain_info(vk::SurfaceKHR surf, vk::Format img_fmt, vk::Extent2D sz) const;

  template <size_t N>
  vlk::command_buffers<N> create_cmd_buffs() {
    return {device_, families_.graphics()};
  }

  const device_queue_families& queue_families() const noexcept { return families_; }

private:
  vk::raii::Instance instance_{nullptr};
  vk::raii::PhysicalDevice phydev_{nullptr};
  vk::raii::Device device_{nullptr};
  device_queue_families families_{};
  vma_allocator::owned alloc_;
};

export gpu select_suitable_device(vk::raii::Instance inst, vk::SurfaceKHR surf, vk::Extent2D sz);

namespace {

constexpr auto required_device_extensions =
    make_sorted_array<const char*>(std::less<std::string_view>{}, VK_KHR_SWAPCHAIN_EXTENSION_NAME);

vk::raii::Device create_logical_device(const vk::raii::PhysicalDevice& dev, device_queue_families families) {
  const float queue_prio = 1.0f;
  std::array<vk::DeviceQueueCreateInfo, 2> device_queues{
      vk::DeviceQueueCreateInfo{}.setQueueFamilyIndex(families.graphics()).setQueuePriorities(queue_prio),
      vk::DeviceQueueCreateInfo{}.setQueueFamilyIndex(families.presentation()).setQueuePriorities(queue_prio),
  };

  auto vulkan13_features = vk::PhysicalDeviceVulkan13Features{}
                              .setDynamicRendering(true)
                              .setSynchronization2(true);
  auto dev_addr_features =
      vk::PhysicalDeviceBufferDeviceAddressFeatures{}.setBufferDeviceAddress(true).setPNext(&vulkan13_features);
  auto dev_features = vk::PhysicalDeviceFeatures2{}
                          .setFeatures(vk::PhysicalDeviceFeatures{}.setSamplerAnisotropy(true))
                          .setPNext(&dev_addr_features);
  auto device_create_info = vk::DeviceCreateInfo{}
                                .setQueueCreateInfoCount(
                                    families.graphics() == families.presentation() ? 1u : 2u
                                ) // TODO: better duplication needed
                                .setPQueueCreateInfos(device_queues.data())
                                .setPEnabledExtensionNames(required_device_extensions)
                                .setPNext(&dev_features);

  vk::raii::Device device{dev, device_create_info};
  VULKAN_HPP_DEFAULT_DISPATCHER.init(*device);
  return device;
}

bool has_required_extensions(vk::PhysicalDevice dev) {
  spdlog::debug(
      "Checking required extensions on suitable device {}", std::string_view{dev.getProperties().deviceName}
  );

  std::vector<vk::ExtensionProperties> exts = dev.enumerateDeviceExtensionProperties();
  std::ranges::sort(exts, std::less<>{}, &vk::ExtensionProperties::extensionName);

  std::vector<std::string_view> missing_exts;
  std::ranges::set_difference(
      required_device_extensions,
      exts | std::views::transform(as_string_view<&vk::ExtensionProperties::extensionName>),
      std::back_inserter(missing_exts), std::less<std::string_view>{}
  );
  for (auto ext : missing_exts)
    spdlog::debug("\tMissing required extension {}", ext);

  return missing_exts.empty();
}

bool check_device(vk::PhysicalDevice dev) {
  if (dev.getProperties().apiVersion < VK_API_VERSION_1_3)
    return false;
  if (!dev.getFeatures().samplerAnisotropy)
    return false;

  vk::PhysicalDeviceVulkan13Features vulkan13_features;
  auto dev_features = vk::PhysicalDeviceFeatures2{}.setPNext(&vulkan13_features);
  dev.getFeatures2(&dev_features);
  if (!vulkan13_features.dynamicRendering)
    return false;

  return has_required_extensions(dev);
}

bool check_suitable_presentation_params(vk::PhysicalDevice dev, vk::SurfaceKHR surf) {
  if (!std::ranges::any_of(dev.getSurfaceFormatsKHR(surf), [](vk::SurfaceFormatKHR fmt) {
        return fmt.colorSpace == vk::ColorSpaceKHR::eSrgbNonlinear &&
               (fmt.format == vk::Format::eR8G8B8A8Srgb || fmt.format == vk::Format::eB8G8R8A8Srgb);
      }))
    return false;

  if (!std::ranges::contains(dev.getSurfacePresentModesKHR(surf), vk::PresentModeKHR::eMailbox))
    return false;

  return true;
}

vk::SwapchainCreateInfoKHR
make_swapchain_create_info(vk::PhysicalDevice dev, vk::SurfaceKHR surf, vk::Format img_fmt, vk::Extent2D sz) {
  const auto capabilities = dev.getSurfaceCapabilitiesKHR(surf);
  return vk::SwapchainCreateInfoKHR{}
      .setSurface(surf)
      .setMinImageCount(
          std::min(
              capabilities.minImageCount + 1, capabilities.maxImageCount == 0
                                                  ? std::numeric_limits<uint32_t>::max()
                                                  : capabilities.maxImageCount
          )
      )
      .setImageFormat(img_fmt)
      .setImageExtent(
          vk::Extent2D{
              std::clamp(sz.width, capabilities.minImageExtent.width, capabilities.maxImageExtent.width),
              std::clamp(sz.height, capabilities.minImageExtent.height, capabilities.maxImageExtent.height)
          }
      )
      .setImageArrayLayers(1)
      .setImageUsage(vk::ImageUsageFlagBits::eColorAttachment | vk::ImageUsageFlagBits::eTransferDst)
      .setPreTransform(capabilities.currentTransform)
      .setCompositeAlpha(vk::CompositeAlphaFlagBitsKHR::ePreMultiplied)
      .setPresentMode(vk::PresentModeKHR::eMailbox)
      .setClipped(true);
}

} // namespace

std::optional<device_queue_families>
device_queue_families::find(vk::PhysicalDevice dev, vk::SurfaceKHR surf) {
  std::optional<uint32_t> graphics_family;
  std::optional<uint32_t> presentation_family;
  for (const auto& [idx, queue_family] : std::views::enumerate(dev.getQueueFamilyProperties())) {
    if (queue_family.queueFlags & vk::QueueFlagBits::eGraphics)
      graphics_family = idx;
    if (dev.getSurfaceSupportKHR(idx, surf))
      presentation_family = idx;
  }
  if (!graphics_family || !presentation_family)
    return std::nullopt;
  return device_queue_families{*graphics_family, *presentation_family};
}

gpu::gpu(vk::raii::Instance&& inst, vk::raii::PhysicalDevice&& dev, device_queue_families families)
    : instance_{std::move(inst)}, phydev_{std::move(dev)}, device_{create_logical_device(phydev_, families)},
      families_{families}, alloc_{vma_allocator::create(*instance_, *phydev_, *device_)} {}

vk::SampleCountFlagBits gpu::find_max_usable_samples() const noexcept {
  using enum vk::SampleCountFlagBits;
  constexpr vk::SampleCountFlagBits prio_order[] = {e64, e32, e16, e8, e4, e2};

  const auto counts_mask = phydev_.getProperties().limits.framebufferColorSampleCounts;
  const auto it = std::ranges::find_if(prio_order, [&](auto e) { return bool{e & counts_mask}; });
  return it != std::end(prio_order) ? *it : e1;
}

std::optional<vk::Format> gpu::find_compatible_format_for(vk::SurfaceKHR surf) const {
  const auto formats = phydev_.getSurfaceFormatsKHR(surf);
  const auto fmt_it = std::ranges::find_if(formats, [](vk::SurfaceFormatKHR fmt) {
    return fmt.colorSpace == vk::ColorSpaceKHR::eSrgbNonlinear &&
           (fmt.format == vk::Format::eR8G8B8A8Srgb || fmt.format == vk::Format::eB8G8R8A8Srgb);
  });
  if (fmt_it == formats.end())
    return std::nullopt;
  return fmt_it->format;
}

vk::SwapchainCreateInfoKHR
gpu::make_swapchain_info(vk::SurfaceKHR surf, vk::Format img_fmt, vk::Extent2D sz) const {
  auto res = make_swapchain_create_info(*phydev_, surf, img_fmt, sz);
  // TODO: Get rid of this strange patching.
  if (families_.graphics() != families_.presentation()) {
    res.imageSharingMode = vk::SharingMode::eConcurrent;
    res.queueFamilyIndexCount = families_.families().size();
    res.pQueueFamilyIndices = families_.families().data();
  } else {
    res.queueFamilyIndexCount = 1;
    res.pQueueFamilyIndices = families_.families().data();
  }
  return res;
}

vlk::gpu select_suitable_device(vk::raii::Instance inst, vk::SurfaceKHR surf, vk::Extent2D sz) {
  for (vk::raii::PhysicalDevice dev : inst.enumeratePhysicalDevices()) {
    if (check_device(dev) && check_suitable_presentation_params(dev, surf)) {
      if (const auto families = vlk::device_queue_families::find(dev, surf)) {
        spdlog::info("Using Vulkan device: {}", std::string_view{dev.getProperties().deviceName});
        return vlk::gpu{std::move(inst), std::move(dev), *families};
      }
    }
    spdlog::debug("Vulkan device '{}' is rejected", std::string_view{dev.getProperties().deviceName});
  }

  throw std::runtime_error{"No suitable Vulkan device found"};
}

} // namespace vlk
