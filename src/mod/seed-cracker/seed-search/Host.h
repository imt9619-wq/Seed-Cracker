//
// Created by imt96 on 14/12/2026.
//

#pragma once
#include <string>
#include <CL/opencl.hpp>

class Host {
    friend class Kernel;
    std::string m_source;
    cl::Context m_context;
    cl::Device m_device;
    cl::Program m_program;
    cl::CommandQueue m_queue;
public:
    std::string getHostName() const;
    Host();
};
