module;

#include <vulkan/vulkan.hpp>
#include <vulkan/vulkan_raii.hpp>

export module vlk:buf;

export namespace vlk {

void copy(vk::Queue transfer_queue, vk::CommandBuffer cmd, vk::Buffer src, vk::Buffer dst, size_t count) {
  cmd.begin(vk::CommandBufferBeginInfo{});
  cmd.copyBuffer(src, dst, vk::BufferCopy{}.setSize(count));
  cmd.end();

  transfer_queue.submit(vk::SubmitInfo{}.setCommandBuffers(cmd));
  transfer_queue.waitIdle();
}

} // namespace vlk
