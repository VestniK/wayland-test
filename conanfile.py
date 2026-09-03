from conan import ConanFile


class Deps(ConanFile):
    settings = "os", "compiler", "build_type", "arch"
    generators = "CMakeDeps"

    def requirements(self):
        self.requires("asio/1.38.2")
        self.requires("glm/cci.20230113")
        self.requires("libpng/1.6.58")
        self.requires("mp-units/2.5.0", options={'std_format': True})
        self.requires("spdlog/1.17.0", options={'use_std_fmt': True})
        self.requires("tracy/cci.20220130")
        self.requires("vulkan-headers/1.4.350.0", override=True)
        self.requires("vulkan-memory-allocator/cci.20231120")
        self.requires("freetype/2.14.3")

    def build_requirements(self):
        self.test_requires("catch2/3.15.3")
