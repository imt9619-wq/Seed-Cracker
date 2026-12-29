//
// Created by imt96 on 14/12/2026.
//

#include "Host.h"
#include "kernel_path.h"
#include <iostream>
#include <CL/opencl.hpp>
#include <fstream>
#include <stdexcept>
#include <format>
#include <filesystem>

namespace {

std::string read_file(const std::filesystem::path& path) {
    std::ifstream f(path);
    if (!f) {
        throw std::runtime_error(std::format("Failed to open kernel source: {}", path.string()));
    }
    return std::string(
        std::istreambuf_iterator(f),
        std::istreambuf_iterator<char>()
    );
}

}  // namespace

Host::Host() {
    const std::filesystem::path mt_path(KERNEL_SOURCE_PATH);
    m_source = read_file(mt_path);
    m_context = cl::Context::getDefault();
    m_device = cl::Device::getDefault();
    m_program = cl::Program(m_context, m_source);

    if (m_program.build({m_device}) != CL_SUCCESS) {
        throw std::runtime_error(
            std::format(
                "Build Error: {}\n",
                m_program.getBuildInfo<CL_PROGRAM_BUILD_LOG>(m_device)
            )
        );
    }
    m_queue = cl::CommandQueue(m_context, m_device);
}

std::string Host::getHostName() const {
    return this->m_device.getInfo<CL_DEVICE_NAME>();
}
