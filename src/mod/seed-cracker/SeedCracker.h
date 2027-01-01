//
// Created by imt96 on 28/12/2026.
//

#pragma once

#include "CrackerEventHandler.h"
#include "SeedSearch.h"
#include "UiEventHandler.h"
#include "finder/BiomeFinder.h"
#include "finder/ChunkLoadedEvent.h"
#include "finder/StructureFinder.h"
#include "ll/api/event/ListenerBase.h"
#include "ui/ModUI.h"

#include <format>
#include <utility>

class UiLogger {
    UiEventQueue* uiEvents_ = nullptr;

    template <typename... Args>
    void sendLines(const UiLogLevel lvl, std::format_string<Args...> fmt, Args&&... args) {
        if (uiEvents_ == nullptr) {
            return;
        }
        uiEvents_->enqueue(UiEventHandler::handleLogging(std::format(fmt, std::forward<Args>(args)...), lvl));
    }
public:
    UiLogger() = default;
    explicit UiLogger(UiEventQueue* events): uiEvents_(events){}

    template <typename... Args>
    void debug(std::format_string<Args...> fmt, Args&&... args) {
        sendLines(UiLogLevel::Debug, fmt, std::forward<Args>(args)...);
    }

    template <typename... Args>
    void info(std::format_string<Args...> fmt, Args&&... args) {
        sendLines(UiLogLevel::Info, fmt, std::forward<Args>(args)...);
    }

    template <typename... Args>
    void warn(std::format_string<Args...> fmt, Args&&... args) {
        sendLines(UiLogLevel::Warn, fmt, std::forward<Args>(args)...);
    }

    template <typename... Args>
    void error(std::format_string<Args...> fmt, Args&&... args) {
        sendLines(UiLogLevel::Error, fmt, std::forward<Args>(args)...);
    }
};

class SeedResultHandler {
    UiEventQueue* uiEvents_ = nullptr;
    CrackerEventQueue* crackerEvents_ = nullptr;
public:
    SeedResultHandler() = default;
    SeedResultHandler(UiEventQueue* uiEvents, CrackerEventQueue* crackerEvents)
        : uiEvents_(uiEvents), crackerEvents_(crackerEvents) {}

    void searchDone(bool foundSeed, uint64_t seed) {
        if (foundSeed && uiEvents_ != nullptr) {
            uiEvents_->enqueue(UiEventHandler::handleNewSuccessfulSeedResult(seed));
        }
        if (crackerEvents_ != nullptr) {
            crackerEvents_->enqueue(CrackerEventHandler::handleRestartFinders());
        }
    }
};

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
    std::atomic<int> searchedChunks{0};

    std::thread seedCrackerTransaction;
    std::atomic<bool> transactionStopped{true};

    UiLogger uiLogger{ &uiEvents_ };
    SeedResultHandler seedResultH{ &uiEvents_, &crackerEventQueue };
    SeedSearch searcher_;

    bool enabled_ = false;
    void shutdown();
    void startSeedCrackerTransactions();
    void seedCrackerTransactionsLoop();
    void stopSeedCrackerTransactions();
    void drainFindings();
    void handleStructureFound(StructureFound const& found);
    void handleBiomeFound(BiomeFound const& found);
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
