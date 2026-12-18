from conan import ConanFile
from conan.tools.cmake import cmake_layout

class SuikLoggerConan(ConanFile):
    settings = "os", "compiler", "build_type", "arch"
    generators = "CMakeDeps", "CMakeToolchain"
    default_options = {
        "boost/*:header_only": True,
    }

    def requirements(self):
        self.requires("boost/1.85.0")
        self.requires("gtest/1.14.0")

    def layout(self):
        cmake_layout(self)
