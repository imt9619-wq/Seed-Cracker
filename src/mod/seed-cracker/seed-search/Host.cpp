//
// Created by imt96 on 14/12/2026.
//

#include "Host.h"
#include "kernel_path.h"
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
    std::vector<cl::Platform> platforms;
    cl::Platform::get(&platforms);

    for (const auto& platform : platforms) {
        std::vector<cl::Device> devices;
        platform.getDevices(CL_DEVICE_TYPE_ALL, &devices);
        auto deviceStartInd = static_cast<int>(devices_.size());
        devices_.insert(devices_.end(), devices.begin(), devices.end());
        for (const auto& device: devices) {
            AvailableDevice availableDevice{};
            availableDevice.deviceID = deviceStartInd;
            availableDevice.deviceName = device.getInfo<CL_DEVICE_NAME>();
            availableDevice.devicePlatform = platform.getInfo<CL_PLATFORM_NAME>();
            availableDevices_.push_back(std::move(availableDevice));
            deviceStartInd++;
        }
    }
}

void Host::setDevice(int deviceToUse) {
    if (deviceToUse >= 0 && deviceToUse < static_cast<int>(devices_.size())) {
        m_device = devices_[deviceToUse];
    }else{
        m_device = cl::Device::getDefault();
    }
    m_context = cl::Context(m_device);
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
    configSet = true;
}

std::vector<Host::AvailableDevice> Host::getAvailableDevices() const {
    return availableDevices_;
}
