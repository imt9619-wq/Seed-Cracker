//
// Created by imt96 on 30/12/2026.
//

#include "BiomeFinder.h"

#include "MCStructure.h"

#include <mc/world/level/dimension/Dimension.h>

namespace {
bool isExcludedBiomeSample(MC::BiomeType biome) {
    switch (biome) {
    case MC::BiomeType::river:
    case MC::BiomeType::frozen_river:
    case MC::BiomeType::beach:
    case MC::BiomeType::snowy_beach:
    case MC::BiomeType::stone_shore:
    case MC::BiomeType::mushroom_field_shore:
    case MC::BiomeType::ocean:
    case MC::BiomeType::deep_ocean:
    case MC::BiomeType::frozen_ocean:
    case MC::BiomeType::warm_ocean:
    case MC::BiomeType::lukewarm_ocean:
    case MC::BiomeType::cold_ocean:
    case MC::BiomeType::deep_warm_ocean:
    case MC::BiomeType::deep_lukewarm_ocean:
    case MC::BiomeType::deep_cold_ocean:
    case MC::BiomeType::deep_frozen_ocean:
    case MC::BiomeType::jungle_edge:
    case MC::BiomeType::modified_jungle_edge:
    case MC::BiomeType::mountain_edge:
        return true;
    default:
        return false;
    }
}
}

void BiomeFinder::startWorker(BiomeFindings& sendFindings) {
    if (!biomeWorker.joinable()) {
        searched.clear();
        sendFindings_ = &sendFindings;
        working.store(true);
        biomeWorker = std::thread([this] { workerLoop(); });
    }
}

void BiomeFinder::workerLoop() {
    while (true) {
        std::optional<BiomeSnapshot> snapshot;
        biomeFindQueue.wait_dequeue(snapshot);
        if (!snapshot.has_value()) {
            return;
        }
        chunksInBiomeQueue.fetch_sub(1, std::memory_order_acq_rel);
        scanBiome(*snapshot);
        cachedBiomeChunks.store(static_cast<int>(cachedBiomes.size()));
    }
}

bool BiomeFinder::trySampleChunkBiome(ChunkPos const& cpos, std::tuple<MC::BiomeType, int> const& btNy, BiomeFound& found) {
    int const x = (cpos.x << 4) + 8;
    int const z = (cpos.z << 4) + 8;
    auto const [bt, biomeY] = btNy;
    if (isExcludedBiomeSample(bt)) {
        return false;
    }

    for (int cx = -2; cx <= 2; ++cx) {
        for (int cz = -2; cz <= 2; ++cz) {
            if (cx == 0 && cz == 0) {
                continue;
            }
            auto const it = cachedBiomes.find(cpos.add({cx, cz}));
            if (it == cachedBiomes.end()) {
                return false;
            }
            if (std::get<0>(it->second) != bt) {
                return false;
            }
        }
    }
    for (auto const& sample : foundBiomesSample) {
        if (sample.biome == bt && std::abs(sample.pos.x - x) < 512 && std::abs(sample.pos.z - z) < 512) {
            return false;
        }
    }
    found = {.pos = MC::BlockPos{x, biomeY, z}, .biome = bt};

    return true;
}

void BiomeFinder::scanBiome(BiomeSnapshot const& snapshot) {
    std::optional<MC::BiomeType> biomeOfChunk;
    int biomeY = 0;

    for (int localX = 0; localX < 16; ++localX) {
        for (int localZ = 0; localZ < 16; ++localZ) {
            auto const found = MC::BiomeTypeFromName.find(snapshot.surfaceBiome(localX, localZ));
            if (found == MC::BiomeTypeFromName.end()) {
                return;
            }
            if (biomeOfChunk && *biomeOfChunk != found->second) {
                return;
            }
            biomeOfChunk = found->second;
            biomeY = snapshot.surfaceY(localX, localZ);
        }
    }

    if (!biomeOfChunk) {
        return;
    }

    cachedBiomes.insert_or_assign(snapshot.pos(), std::tuple{*biomeOfChunk, biomeY});

    bool haveFoundBiome = false;
    for (int cx = -2; cx <= 2; ++cx) {
        for (int cz = -2; cz <= 2; ++cz) {
            auto const it = cachedBiomes.find(snapshot.pos().add({cx, cz}));
            if (it == cachedBiomes.end()) {
                continue;
            }
            if (BiomeFound finding{}; trySampleChunkBiome(it->first, it->second, finding)) {
                {
                    std::unique_lock lock(biomeSampleRMu);
                    foundBiomesSample.emplace_back(finding);
                    haveFoundBiome = true;
                }
                sendFindings_->enqueue(finding);
                break;
            }
        }
        if (haveFoundBiome) {
            break;
        }
    }
    for (auto const& sample : foundBiomesSample) {
        std::erase_if(cachedBiomes, [&sample](auto const& entry) {
            auto const& [cp, btNy] = entry;
            int const cx = (cp.x << 4) + 8;
            int const cz = (cp.z << 4) + 8;
            return std::get<0>(btNy) == sample.biome
                && std::abs(cx - sample.pos.x) < 512
                && std::abs(cz - sample.pos.z) < 512;
        });
    }
}

void BiomeFinder::handleEvent(ChunkLoadedEvent ev) {
    if (!biomeWorker.joinable()){
        return;
    }
    ChunkPos const pos = ev.pos();
    int const dimension = ev.dimension().getDimensionId();
    if (!searched.insert(chunkKey(pos, dimension)).second) {
        return;
    }
    biomeFindQueue.enqueue(BiomeSnapshot::capture(ev));
    chunksInBiomeQueue.fetch_add(1, std::memory_order_relaxed);
}

void BiomeFinder::stopWorker() {
    if (biomeWorker.joinable()) {
        working.store(false);
        biomeFindQueue.enqueue(std::nullopt);
        biomeWorker.join();
    }
}