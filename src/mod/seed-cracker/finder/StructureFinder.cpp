//
// Created by imt96 on 20/12/2026.
//

#include "StructureFinder.h"
#include "structure-finders/BuriedTreasure.h"
#include "structure-finders/DesertTemple.h"
#include "structure-finders/JungleTemple.h"
#include "structure-finders/Outpost.h"
#include "structure-finders/TrialChamber.h"
#include "structure-finders/Village.h"
#include "structure-finders/WitchHut.h"

namespace {
std::uint64_t chunkKey(ChunkPos const& pos, int dimension) {
    std::uint64_t const key = (static_cast<std::uint64_t>(static_cast<std::uint32_t>(pos.x)) << 32)
        | static_cast<std::uint32_t>(pos.z);
    return key ^ static_cast<std::uint64_t>(static_cast<std::uint32_t>(dimension) + 1u) * 0x9E3779B97F4A7C15ULL;
}
} // namespace

StructureFinder::~StructureFinder() {
    shutdown();
}

void StructureFinder::startUiHandler() {
    if (finderEventWorker.joinable()) {
        return;
    }
    finderEventWorker = std::thread([this] { uiHandlerLoop(); });
}

void StructureFinder::uiHandlerLoop() {
    while (true) {
        FinderEventHandler::Event ev;
        finderEventQueue_->wait_dequeue(ev);
        if (!ev) return;
        ev(*this);
    }
}

void StructureFinder::startWorkers() {
    if (!structureWorker.joinable()) {
        structureWorker = std::thread([this] { structureWorkerLoop(); });
    }
    if (!biomeWorker.joinable()) {
        biomeWorker = std::thread([this] { biomeWorkerLoop(); });
    }
}

void StructureFinder::structureWorkerLoop() {
    while (true) {
        std::optional<ChunkSnapshot> snapshot;
        structureQueue.wait_dequeue(snapshot);
        if (!snapshot.has_value()) {
            return;
        }
        scanSnapshot(*snapshot);
        chunksInQueue.fetch_sub(1, std::memory_order_relaxed);
    }
}

void StructureFinder::biomeWorkerLoop() {
    while (true) {
        std::optional<BiomeSnapshot> snapshot;
        biomeQueue.wait_dequeue(snapshot);
        if (!snapshot.has_value()) {
            return;
        }
        scanBiome(*snapshot);
        cachedBiomeChunks.store(static_cast<int>(cachedBiomes.size()));
    }
}

bool StructureFinder::trySampleChunkBiome(ChunkPos const& cpos, std::tuple<MC::BiomeType, int> const& btNy) {
    int const x = (cpos.x << 4) + 8;
    int const z = (cpos.z << 4) + 8;
    auto const [bt, biomeY] = btNy;

    for (int cx = -1; cx <= 1; ++cx) {
        for (int cz = -1; cz <= 1; ++cz) {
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

    for (auto const& [pos, biome] : foundBiomesSample) {
        if (biome == bt && std::abs(pos.x - x) < 512 && std::abs(pos.z - z) < 512) {
            return false;
        }
    }

    foundBiomesSample.emplace_back(MC::BlockPos{x, biomeY, z}, bt);
    uiEventQueue_->enqueue(UiEventHandler::handleNewFoundBiome(MC::BiomeTypeFromName.nameOf(bt).c_str(), x, biomeY, z));
    logger_->info(
                "Found Biome {} at {}, {}, {} (chunk {}, {})",
                MC::BiomeTypeFromName.nameOf(bt),
                x,
                biomeY,
                z,
                cpos.x,
                cpos.z
            );
    return true;
}

void StructureFinder::scanBiome(BiomeSnapshot const& snapshot) {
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

    for (int cx = -1; cx <= 1; ++cx) {
        for (int cz = -1; cz <= 1; ++cz) {
            auto const it = cachedBiomes.find(snapshot.pos().add({cx, cz}));
            if (it != cachedBiomes.end()) {
                trySampleChunkBiome(it->first, it->second);
            }
        }
    }

    for (auto const& [pos, sampleBiome] : foundBiomesSample) {
        std::erase_if(cachedBiomes, [sampleBiome, pos](auto const& entry) {
            auto const& [cp, btNy] = entry;
            int const cx = (cp.x << 4) + 8;
            int const cz = (cp.z << 4) + 8;
            return std::get<0>(btNy) == sampleBiome
                && std::abs(cx - pos.x) < 512
                && std::abs(cz - pos.z) < 512;
        });
    }
}

void StructureFinder::scanSnapshot(ChunkSnapshot const& snapshot) {
    for (const auto& finder : finders) {
        if (MC::BlockPos found{}; finder->findStructureInChunkWhenEnabled(snapshot, found)) {
            logger_->info(
                "Found Structure {} at {}, {}, {} (chunk {}, {})",
                finder->name(),
                found.x,
                found.y,
                found.z,
                snapshot.pos().x,
                snapshot.pos().z
            );
            uiEventQueue_->enqueue(UiEventHandler::handleNewFoundStructure(finder->name(), found.x, found.y, found.z));
            auto foundType = finder->seedSearchID();
            if (auto* l32 = std::get_if<MC::StructureType>(&foundType)) {
                foundL32Sample.emplace_back(*l32, found, finder->seedSearchChunkWithin());
            }else if (auto* jLcg = std::get_if<MC::JavaLCGType>(&foundType)) {
                foundJavaLCGSample.emplace_back(*jLcg, found, finder->seedSearchChunkWithin());
            }
        }
    }
}

void StructureFinder::inspectChunk(ChunkLoadedEvent& event) {
    ChunkPos const pos = event.pos();
    int const dimension = event.dimension().getDimensionId();
    if (dimension != 0) {
        return;
    }
    if (!searched.insert(chunkKey(pos, dimension)).second) {
        return;
    }
    searchedChunks.fetch_add(1, std::memory_order_relaxed);
    if (!MCStructure::heightRangeOk(event)) {
        logger_->warn(
            "skip chunk {}, {}: bad height range {}..{}",
            pos.x,
            pos.z,
            MCStructure::minY(event),
            MCStructure::maxY(event)
        );
        return;
    }

    structureQueue.enqueue(ChunkSnapshot::capture(event));
    biomeQueue.enqueue(BiomeSnapshot::capture(event));
    chunksInQueue.fetch_add(1, std::memory_order_relaxed);
    logger_->debug("enqueued chunk {}, {} (enqueued: {}; searched: {})", pos.x, pos.z, chunksInQueue.load(), searched.size());
}

void StructureFinder::shutdown() {
    if (structureWorker.joinable()) {
        structureQueue.enqueue(std::nullopt);
        structureWorker.join();
    }
    if (biomeWorker.joinable()) {
        biomeQueue.enqueue(std::nullopt);
        biomeWorker.join();
    }
    if (finderEventWorker.joinable()) {
        finderEventQueue_->enqueue(nullptr);
        finderEventWorker.join();
    }
}

void StructureFinder::start(ll::io::Logger* logger, FinderEventQueue* finderEventQueue, UiEventQueue* uiEventQueue) {
    if (started) {
        logger->error("Trying to start a started StructureFinder.");
    }
    finderEventQueue_ = finderEventQueue;
    logger_ = logger;
    uiEventQueue_ = uiEventQueue;
    uiEventQueue->enqueue(UiEventHandler::handleHookDebugInfo(&chunksInQueue, &searchedChunks, &cachedBiomeChunks));
    for (const auto& finder: finders) {
        uiEventQueue->enqueue(UiEventHandler::handleHookFinderDisabled(finder->name(), &finder->disabled));
    }
    startWorkers();
    startUiHandler();
    started = true;
}

StructureFinder::StructureFinder(): structureQueue(1023), biomeQueue(1023) {
    registerStructureFinder(std::make_unique<Outpost>());
    registerStructureFinder(std::make_unique<DesertTemple>());
    registerStructureFinder(std::make_unique<JungleTemple>());
    registerStructureFinder(std::make_unique<WitchHut>());
    registerStructureFinder(std::make_unique<BuriedTreasure>());
    registerStructureFinder(std::make_unique<TrialChamber>());
    registerStructureFinder(std::make_unique<Village>());
}

void StructureFinder::registerStructureFinder(std::unique_ptr<MCStructure> s) {
    if (started) {
        return;
    }
    finders.emplace_back(std::move(s));
}