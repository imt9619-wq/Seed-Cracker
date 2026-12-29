//
// Created by imt96 on 14/12/2026.
//

#include "Kernel.h"
#include <CL/opencl.hpp>
#include <stdexcept>

Kernel::Kernel(Host &host, const std::string& kernelName) : m_host(host){
    m_kernel = cl::Kernel(this->m_host.m_program, kernelName);
}

void Kernel::enqueueKernelDo(
    const cl::Buffer& result,
    const size_t read_size,
    void* cpy_to,
    const size_t work_size,
    const size_t offset
    ) const {
    const auto queue = this->m_host.m_queue;
    queue.enqueueNDRangeKernel(
        this->m_kernel,
        cl::NDRange(offset),
        cl::NDRange(work_size),
        cl::NullRange
    );
    queue.enqueueReadBuffer(result, CL_TRUE, 0, read_size, cpy_to);
}

cl::Buffer Kernel::newBuf(size_t size, void* data, cl_mem_flags flags) const {
    if (data) flags |= CL_MEM_COPY_HOST_PTR;
    return {m_host.m_context, flags, size, data};
}

void Kernel::writeBuf(const cl::Buffer& buffer, const size_t size, const void* data) const {
    m_host.m_queue.enqueueWriteBuffer(buffer, CL_TRUE, 0, size, data);
}

void Kernel::readBuf(const cl::Buffer& buffer, const size_t size, void* data) const {
    m_host.m_queue.enqueueReadBuffer(buffer, CL_TRUE, 0, size, data);
}

cl::Kernel Kernel::makeKernel(const std::string& kernelName) const {
    return cl::Kernel(m_host.m_program, kernelName);
}

void Kernel::enqueueKernel(const cl::Kernel& kernel, const size_t work_size) const {
    m_host.m_queue.enqueueNDRangeKernel(kernel, cl::NullRange, cl::NDRange(work_size), cl::NullRange);
}
