#include "CrackerEventHandler.h"

#include "SeedCracker.h"

CrackerEventHandler::Event CrackerEventHandler::handleStartSeedSearch(SearchOpts opts) {
    return [opts](SeedCracker& cracker) {
        if (cracker.searcher_.isSearching()) {
            cracker.uiLogger.warn("Seed search is already running.");
            return;
        }
        cracker.sFinder.stopWorker();
        cracker.bFinder.stopWorker();
        cracker.searcher_.startSearch(opts, cracker.uiLogger, cracker.seedResultH);
    };
}

CrackerEventHandler::Event CrackerEventHandler::handleRestartFinders() {
    return [](SeedCracker& cracker) {
        if (!cracker.enabled_) {
            return;
        }
        cracker.sFinder.startWorker(cracker.sFindings_);
        cracker.bFinder.startWorker(cracker.bFindings_);
    };
}
