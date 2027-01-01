//
// Created by imt96 on 14/12/2026.
//

#include "Host.h"
#include "kernel_source.h"
#include <CL/opencl.hpp>
#include <stdexcept>
#include <format>

Host::Host() {
    m_source = KERNEL_SOURCE;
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
