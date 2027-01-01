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

#include <mc/world/level/dimension/Dimension.h>


StructureFinder::StructureFinder(){
    registerStructureFinder(std::make_unique<Outpost>());
    registerStructureFinder(std::make_unique<DesertTemple>());
    registerStructureFinder(std::make_unique<JungleTemple>());
    registerStructureFinder(std::make_unique<WitchHut>());
    registerStructureFinder(std::make_unique<BuriedTreasure>());
    registerStructureFinder(std::make_unique<TrialChamber>());
    registerStructureFinder(std::make_unique<Village>());
}

void StructureFinder::registerStructureFinder(std::unique_ptr<MCStructure> s) {
    if (working) {
        return;
    }
    finders.emplace_back(std::move(s));
}

void StructureFinder::startWorker(StructureFindings& sendFindings) {
    if (!structureWorker.joinable()) {
        searched.clear();
        sendFindings_ = &sendFindings;
        working.store(true);
        structureWorker = std::thread([this] { workerLoop(); });
    }
}

void StructureFinder::workerLoop() {
    while (true) {
        std::optional<ChunkSnapshot> snapshot;
        structureFindQueue.wait_dequeue(snapshot);
        if (!snapshot.has_value()) {
            return;
        }
        chunksInStructureQueue.fetch_sub(1, std::memory_order_acq_rel);
        scanStructure(*snapshot);
    }
}

void StructureFinder::scanStructure(ChunkSnapshot const& snapshot) {
    for (const auto& finder : finders) {
        if (MC::BlockPos foundPos{}; finder->findStructureInChunkWhenEnabled(snapshot, foundPos)) {
            auto foundType = finder->seedSearchID();
            std::optional<StructureFound> finding;
            if (auto* l32 = std::get_if<MC::StructureType>(&foundType)) {
                finding = MC::Lower32BitSample{
                    .type = *l32,
                    .pos = foundPos,
                    .chunkWithin = finder->seedSearchChunkWithin()
                };
            } else if (auto* jLcg = std::get_if<MC::JavaLCGType>(&foundType)) {
                finding = MC::JavaLCGSample{
                    .type = *jLcg,
                    .pos = foundPos,
                    .chunkWithin = finder->seedSearchChunkWithin()
                };
            }
            if (!finding) {
                continue;
            }
            {
                std::unique_lock lock(chunkSampleRMu);
                foundStructuresSample.emplace_back(*finding);
            }
            sendFindings_->enqueue(*finding);
        }
    }
}

std::vector<std::pair<char const*, std::atomic<bool>*>> StructureFinder::finderControls() {
    std::vector<std::pair<char const*, std::atomic<bool>*>> controls;
    controls.reserve(finders.size());
    for (auto& finder : finders) {
        controls.emplace_back(finder->name(), &finder->disabled);
    }
    return controls;
}

void StructureFinder::handleEvent(ChunkLoadedEvent ev) {
    if (!structureWorker.joinable()) {
        return;
    }
    ChunkPos const pos = ev.pos();
    int const dimension = ev.dimension().getDimensionId();
    if (!searched.insert(chunkKey(pos, dimension)).second) {
        return;
    }
    structureFindQueue.enqueue(ChunkSnapshot::capture(ev));
    chunksInStructureQueue.fetch_add(1, std::memory_order_relaxed);
}

void StructureFinder::stopWorker() {
    if (structureWorker.joinable()) {
        structureFindQueue.enqueue(std::nullopt);
        structureWorker.join();
        working.store(false);
    }
}