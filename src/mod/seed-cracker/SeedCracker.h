//
// Created by imt96 on 28/12/2026.
//

#pragma once

#include "CrackerEventHandler.h"
#include "UiEventHandler.h"
#include "finder/BiomeFinder.h"
#include "finder/ChunkLoadedEvent.h"
#include "finder/StructureFinder.h"
#include "ll/api/event/ListenerBase.h"
#include "ui/ModUI.h"

class SeedCracker {
    friend CrackerEventHandler;
    ll::io::Logger&  logger_;
    StructureFindings sFindings_;
    BiomeFindings bFindings_;
    CrackerEventQueue crackerEventQueue;
    UiEventQueue uiEvents_;
    moodycamel::LightweightSemaphore wake_;

    ModUI            ui;

    ll::event::ListenerPtr chunkListener;
    StructureFinder  sFinder;
    BiomeFinder      bFinder;
    phmap::flat_hash_set<std::uint64_t> searched{4095};
    std::atomic<int> searchedChunks{0};

    std::thread seedCrackerTransaction;
    std::atomic<bool> transactionStopped{true};

    bool enabled_ = false;
    void shutdown();
    void startSeedCrackerTransactions();
    void seedCrackerTransactionsLoop();
    void stopSeedCrackerTransactions();
    void drainFindings();
    void handleStructureFound(StructureFound const& found) const;
    void handleBiomeFound(BiomeFound const& found) const;
    void sendLine(UiLogLevel lvl, char const* fmt, ...);
public:
    explicit SeedCracker(ll::io::Logger& logger)
    : logger_(logger),
      sFindings_(&wake_, 127),
      bFindings_(&wake_, 127),
      crackerEventQueue(&wake_, 127){}
    ~SeedCracker();
    void inspectChunk(ChunkLoadedEvent& event);

    SeedCracker(SeedCracker const&)            = delete;
    SeedCracker& operator=(SeedCracker const&) = delete;

    void onEnable();
    void onDisable();
};
