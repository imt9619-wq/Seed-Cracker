#include "mod/LeviSeedCrackerMod.h"

#include "SeedCracker.h"
#include "ll/api/mod/RegisterHelper.h"


namespace {
SeedCracker* seedCracker;
}

namespace my_mod {

LeviSeedCrackerMod& LeviSeedCrackerMod::getInstance() {
    static LeviSeedCrackerMod instance;
    return instance;
}

bool LeviSeedCrackerMod::load() {
    getSelf().getLogger().debug("Loading...");
    // Code for loading the mod goes here.
    return true;
}

bool LeviSeedCrackerMod::enable() {
    auto& logger = getSelf().getLogger();
    logger.debug("Enabling...");
    static SeedCracker seed_cracker{logger};
    seedCracker = &seed_cracker;
    seedCracker->onEnable();
    return true;
}

bool LeviSeedCrackerMod::disable() {
    getSelf().getLogger().debug("Disabling...");
    if (seedCracker != nullptr) {
        seedCracker->onDisable();
    }
    return true;
}

} // namespace my_mod

LL_REGISTER_MOD(my_mod::LeviSeedCrackerMod, my_mod::LeviSeedCrackerMod::getInstance());
