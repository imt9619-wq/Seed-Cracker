//
// Created by imt96 on 14/12/2026.
//

#pragma once
#include <string>
#include <CL/opencl.hpp>

class Host {
public:
    struct AvailableDevice {
        int deviceID;
        std::string deviceName;
        std::string devicePlatform;
    };
    struct Config {
        int deviceToUse = -1;
    };
private:
    friend class Kernel;
    bool configSet = false;
    std::vector<cl::Device> devices_;
    std::vector<AvailableDevice> availableDevices_;
    std::string m_source;
    cl::Context m_context;
    cl::Device m_device;
    cl::Program m_program;
    cl::CommandQueue m_queue;
public:
    [[nodiscard]] std::vector<AvailableDevice> getAvailableDevices() const;
    [[nodiscard]] bool isConfSet() const { return configSet; }
    void setDevice(int device);
    Host();
};
