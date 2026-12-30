//
// Created by imt96 on 14/12/2026.
//

#pragma once
#include "Host.h"
#include <CL/opencl.hpp>

class Kernel {
protected:
    Host& m_host;
    cl::Kernel m_kernel;
    Kernel(Host& host, const std::string& kernelName);
    void enqueueKernelDo(
        const cl::Buffer& result,
        size_t read_size,
        void* cpy_to,
        size_t work_size=1u<<26,
        size_t offset=0
    ) const;
    cl::Buffer newBuf(size_t size, void* data, cl_mem_flags flags = CL_MEM_READ_ONLY) const;
    void writeBuf(const cl::Buffer& buffer, size_t size, const void* data) const;
    void readBuf(const cl::Buffer& buffer, size_t size, void* data) const;
    [[nodiscard]] cl::Kernel makeKernel(const std::string& kernelName) const;
    void enqueueKernel(const cl::Kernel& kernel, size_t work_size) const;
public:
    virtual ~Kernel() = default;
};


