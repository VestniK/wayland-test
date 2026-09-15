module;

#include <memory>
#include <span>

#include <spdlog/spdlog.h>

#include <png.h>

#include <thinsys/io/io.hpp>

#include <libs/geom/geom.hpp>

export module img:load;

import :pixel_fmt;
import :reader;

export namespace img {

reader load_reader(thinsys::io::file_descriptor& in);

template <pixel_fmt Fmt>
class image {
public:
  image() noexcept = default;
  image(std::unique_ptr<std::byte[]> data, ::size sz) noexcept : sz_{sz}, data_{std::move(data)} {}

  std::span<const std::byte> bytes() const noexcept { return {data_.get(), bytes_size(sz_, Fmt)}; }

  ::size size() const noexcept { return sz_; }

private:
  ::size sz_;
  std::unique_ptr<std::byte[]> data_;
};

template <pixel_fmt Fmt>
image<Fmt> load(thinsys::io::file_descriptor& in) {
  auto source = load_reader(in);
  if (source.format() != Fmt)
    throw std::runtime_error{"Unexpected image format"};

  std::unique_ptr<std::byte[]> res{new std::byte[source.pixels_size()]};
  source.read_pixels({res.get(), source.pixels_size()});
  return image<Fmt>{std::move(res), source.size()};
}

} // namespace img

namespace {
namespace png {

constexpr size_t signature_size = 8;

void warn_fn(png_struct*, const char* msg) { spdlog::warn("PNG: {}", msg); }

[[noreturn]] void err_fn(png_struct*, const char* msg) { throw std::runtime_error{msg}; }

void read_fn(png_struct* png_ptr, png_byte* data, size_t length) {
  auto& in = *static_cast<thinsys::io::file_descriptor*>(png_get_io_ptr(png_ptr));
  if (thinsys::io::read(in, std::as_writable_bytes(std::span{data, length})) != length)
    throw std::runtime_error{"premature png file end"};
}

struct read_info_struct_deleter {
  void operator()(png_structp ptr) noexcept { png_destroy_read_struct(&ptr, &info, nullptr); }

  png_info* info = nullptr;
};

using read_info_ptr = std::unique_ptr<png_struct, read_info_struct_deleter>;

} // namespace png
} // namespace

namespace img {

reader load_reader(thinsys::io::file_descriptor& in) {
  std::array<std::byte, png::signature_size> sig;
  const auto read = thinsys::io::read(in, sig);
  if (read != sig.size())
    throw std::runtime_error{"invalid png stream, premature end of file"};
  if (png_sig_cmp(reinterpret_cast<png_const_bytep>(sig.data()), 0, sig.size()) != 0)
    throw std::runtime_error{"invalid png stream, format signature verification failed"};

  png::read_info_ptr png_struct{
      png_create_read_struct(PNG_LIBPNG_VER_STRING, nullptr, &png::err_fn, &png::warn_fn)
  };
  png_struct.get_deleter().info = png_create_info_struct(png_struct.get());
  png_set_read_fn(png_struct.get(), &in, &png::read_fn);
  png_set_sig_bytes(png_struct.get(), png::signature_size);

  png_read_info(png_struct.get(), png_struct.get_deleter().info);

  const size img_size{
      static_cast<int>(png_get_image_width(png_struct.get(), png_struct.get_deleter().info)),
      static_cast<int>(png_get_image_height(png_struct.get(), png_struct.get_deleter().info))
  };

  const auto bits = png_get_bit_depth(png_struct.get(), png_struct.get_deleter().info);
  const auto color = png_get_color_type(png_struct.get(), png_struct.get_deleter().info);
  const auto interlace_type = png_get_interlace_type(png_struct.get(), png_struct.get_deleter().info);

  if (bits != 8 || interlace_type != PNG_INTERLACE_NONE)
    throw std::runtime_error{"Only non interlaced 8bit per channel RGB/RGBA PNG "
                             "images are supportted"};

  pixel_fmt fmt;
  switch (color) {
  case PNG_COLOR_TYPE_RGB:
    fmt = pixel_fmt::rgb;
    break;
  case PNG_COLOR_TYPE_RGBA:
    fmt = pixel_fmt::rgba;
    break;
  default:
    throw std::runtime_error{"Only non interlaced 8bit per channel RGB/RGBA PNG "
                             "images are supportted"};
  }

  return {
      img_size, fmt, [png_struct = std::move(png_struct)](std::span<std::byte> dest) {
        const size_t row_sz = png_get_rowbytes(png_struct.get(), png_struct.get_deleter().info);
        const uint32_t height = png_get_image_height(png_struct.get(), png_struct.get_deleter().info);
        if (dest.size() < row_sz * height)
          throw std::runtime_error{"Buffer too small"};

        for (uint32_t row = 0; row < height; ++row) {
          png_read_row(png_struct.get(), reinterpret_cast<png_bytep>(dest.data() + row * row_sz), nullptr);
        }
        return height * row_sz;
      }
  };
}

} // namespace img
