from conans import ConanFile, CMake
import tarfile
import os
import shutil
from conan import ConanFile
from conan.tools.env import VirtualRunEnv, VirtualBuildEnv
from conan.tools.cmake import CMake, CMakeDeps, CMakeToolchain, cmake_layout
from conan.tools.files import mkdir, copy, collect_libs

required_conan_version = ">=1.53.0"


class MachRasConan(ConanFile):
    name = "mach_ras"
    version = "dev"
    settings = "os", "compiler", "build_type", "arch"
    options = {
        "with_test": [True, False],
        "shared": [True, False],
        "fPIC": [True, False],
        }

    default_options = {
        "with_test": False,
        "shared": True,
        "fPIC": True,
    }

    def build_requirements(self):
        self.build_requires("protobuf/3.21.12")

    def requirements(self):
        self.requires("yaml-cpp/0.8.0")
        self.requires("paho-mqtt-c/1.3.13")
        self.requires("protobuf/3.21.12")
        self.requires("nlohmann_json/3.11.2")
        self.requires("libcurl/7.83.1")
        self.requires("openssl/1.1.1q")
        self.requires("readerwriterqueue/1.0.6")
        self.requires("ffmpeg/cuda")
        self.requires("spdlog/1.9.2")
        self.requires("jsoncpp/1.9.5")


    def imports(self):
        dst_path = os.path.join(self.build_path, "./libs")
        self.copy(
            "*.so*",
            src="@libdirs",
            dst=dst_path,
            keep_path=True,
        )



    def generate(self):
        tc = CMakeToolchain(self)
        tc.cache_variables["CMAKE_POLICY_DEFAULT_CMP0077"] = "NEW"
        tc.cache_variables["CMAKE_EXPORT_COMPILE_COMMANDS"] = "ON"

        if self.options.with_test:
            tc.variables["BUILD_TESTING"] = True
        else:
            tc.variables["BUILD_TESTING"] = False
        tc.generate()
        tc = CMakeDeps(self)
        tc.generate()
        tc = VirtualRunEnv(self)
        tc.generate()
        tc = VirtualBuildEnv(self)
        
        tc.generate()

    def build(self):
        cmake = CMake(self)
        configure_args = {

        }

        cmake.configure(variables=configure_args)

        cmake.build()
    def layout(self):
        cmake_layout(self)

    def configure(self):
        self.options["libcurl"].with_ssl = "openssl"
        self.options["libcurl"].shared = True
        self.options["libcurl"].with_nghttp2 = False
        self.options["openssl"].shared = True
        if self.options.with_test:
            self.requires("gtest/1.11.0")



    def package(self):
        cmake = CMake(self)
        cmake.install()
        self.output.info("Step 1: install")

        self.copy("*", src=f"{self.source_path}/include", dst="include")
        self.copy("*.so",src=self.build_folder ,  dst="lib" ,keep_path=False )
    
    def package_info(self):
        # 设置库文件目录
        self.cpp_info.libdirs = ["lib"]
        self.cpp_info.libs = collect_libs(self)
