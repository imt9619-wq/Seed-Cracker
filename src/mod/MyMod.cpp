#include "mod/MyMod.h"
#include "seed-cracker/onEnable.h"
#include "ll/api/mod/RegisterHelper.h"

namespace my_mod {

MyMod& MyMod::getInstance() {
    static MyMod instance;
    return instance;
}

bool MyMod::load() {
    getSelf().getLogger().debug("Loading...");
    // Code for loading the mod goes here.
    return true;
}

bool MyMod::enable() {
    onEnable(getSelf());
    return true;
}

bool MyMod::disable() {
    getSelf().getLogger().debug("Disabling...");
    onDisable();
    return true;
}

} // namespace my_mod

LL_REGISTER_MOD(my_mod::MyMod, my_mod::MyMod::getInstance());
