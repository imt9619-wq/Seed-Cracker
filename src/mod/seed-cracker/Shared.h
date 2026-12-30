//
// Created by imt96 on 30/12/2026.
//

#pragma once
#include "MC.h"
#include "MergedQueue.h"

#include <blockingconcurrentqueue.h>
#include <string>
#include <type_traits>
#include <variant>

template<typename T>
using BQueue = moodycamel::BlockingConcurrentQueue<T>;

using StructureFound = std::variant<MC::Lower32BitSample, MC::JavaLCGSample>;
using BiomeFound = MC::Upper32BitSample;

using StructureFindings = MergedBlockingConcurrentQueue<StructureFound>;
using BiomeFindings = MergedBlockingConcurrentQueue<BiomeFound>;

inline std::string const& structureFoundName(StructureFound const& found) {
    return std::visit([]<typename U>(U const& sample) -> std::string const& {
        using Sample = std::decay_t<U>;
        if constexpr (std::is_same_v<Sample, MC::Lower32BitSample>) {
            return MC::StructureTypeFromName.nameOf(std::get<0>(sample));
        } else {
            return MC::JavaLCGTypeFromName.nameOf(std::get<0>(sample));
        }
    }, found);
}

inline MC::BlockPos const& structureFoundPos(StructureFound const& found) {
    return std::visit([](auto const& sample) -> MC::BlockPos const& {
        return std::get<1>(sample);
    }, found);
}
