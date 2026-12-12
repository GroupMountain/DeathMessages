#include "Entry.h"
#include "Global.h"

#include "ll/api/memory/Hook.h"
#include "ll/api/chrono/GameChrono.h"
#include "ll/api/thread/ThreadPoolExecutor.h"
#include "mc/world/level/ILevel.h"

#include "mc/world/actor/Mob.h"
#include "mc/world/actor/monster/EnderCrystal.h"
#include "mc/world/actor/ActorDamageSource.h"
#include "mc/world/actor/ActorDamageByActorSource.h"
#include "mc/world/actor/ActorDamageByBlockSource.h"
#include "mc/world/actor/ActorDamageByChildActorSource.h"
#include "mc/world/actor/ActorHurtResult.h"
#include "mc/world/actor/Actor.h"

#include <chrono>


using namespace ll::memory_literals;

LL_AUTO_TYPE_INSTANCE_HOOK(
    MobDieHook,
    HookPriority::Normal,
    Mob,
    &Mob::$die,
    void,
    ActorDamageSource const& ads
) {
    auto uid = getOrCreateUniqueID();

    if (ads.mCause == SharedTypes::Legacy::ActorDamageCause::Fall) {
        mFallHeightMap[uid.rawID] = getFallDistance();
    }
    if (hasCategory(ActorCategory::Player) || isTame()) {
        if (mLastHurtByMobTime != 0) {
            if (mLastHurtByMobId.get() != ActorUniqueID(-1)) {
                auto hm = static_cast<Mob*>(mLevel->fetchEntity(mLastHurtByMobId,true));
                if (hm != nullptr) {
                    mHurtByEntityMap[uid.rawID] = hm->getOrCreateUniqueID();}
            }
        }
    }
    origin(ads);

    auto& executor = ll::thread::ThreadPoolExecutor::getDefault();
    auto callback = executor.executeAfter(
        [] {
            mHurtByEntityMap.clear();
            mFallHeightMap.clear();
        },
        ll::chrono::game::ticks(1)
    );
}

LL_AUTO_TYPE_INSTANCE_HOOK(
    CryatslHurtHook,
    HookPriority::Normal,
    EnderCrystal,
    //&EnderCrystal::$_hurt,
    "41 57 41 56 56 57 55 53 48 83 EC 48 0F 29 74 24 "
    "30 0F 28 F3 4C 89 C3 48 89 D6 48 89 CF 4C 8B B1 "
    "00 02 00 00 49 8B 06 48 8B 80 B0 0A 00 00 4C 89 "
    "F1 FF 15 ?? ?? ?? ?? 49 89 C7 48 8B 8F 00 02 00 "
    "00 48 8B 01 48 8B 80 E8 09 00 00 FF 15 ?? ?? ?? "
    "?? 84 C0 74 ??"_sig,
    ::ActorHurtResult,
    ActorDamageSource const& a1,
    float              a2,
    ::HurtParameters const& hurtParameters
) {
    auto res  = origin(a1, a2, hurtParameters);
    isCrystal = true;
    auto& executor = ll::thread::ThreadPoolExecutor::getDefault();
    auto callback = executor.executeAfter(
        [] {
            isCrystal = false;
        },
        ll::chrono::game::ticks(1)
    );
    return res;
}
using DeathMessageResult = std::pair<std::string, std::vector<std::string>>;

LL_AUTO_TYPE_INSTANCE_HOOK(
    ActorDamageHook,
    HookPriority::Lowest,
    ActorDamageSource,
    &ActorDamageSource::getDeathMessage,
    DeathMessageResult,
    std::string const& a1,
    Actor*             a2
) {
    auto originl = origin(a1, a2);
    auto res     = translateDeathMessage(originl, a1, a2, this);
    return res;
}

/*NO NEED
 *They inherited from ActorDamageSource
 *
 *LL_AUTO_TYPE_INSTANCE_HOOK(
    ActorDamageByActorHook,
    HookPriority::Lowest,
    ActorDamageByActorSource,
    &ActorDamageByActorSource::$getDeathMessage,
    DeathMessageResult,
    std::string a1,
    Actor*      a2
) {
    auto originl = origin(a1, a2);
    auto res     = translateDeathMessage(originl, a1, a2, this);
    return res;
}

LL_AUTO_TYPE_INSTANCE_HOOK(
    ActorDamageByBlockHook,
    HookPriority::Lowest,
    ActorDamageByBlockSource,
    &ActorDamageByBlockSource::$getDeathMessage,
    DeathMessageResult,
    std::string a1,
    Actor*      a2
) {
    auto originl = origin(a1, a2);
    auto res     = translateDeathMessage(originl, a1, a2, this);
    return res;
}

LL_AUTO_TYPE_INSTANCE_HOOK(
    ActorDamageByChildHook,
    HookPriority::Lowest,
    ActorDamageByChildActorSource,
    &ActorDamageByChildActorSource::$getDeathMessage,
    DeathMessageResult,
    std::string a1,
    Actor*      a2
) {
    auto originl = origin(a1, a2);
    auto res     = translateDeathMessage(originl, a1, a2, this);
    return res;
}*/

void uninstallHooks() {
    MobDieHook::unhook();
    CryatslHurtHook::unhook();
    ActorDamageHook::unhook();
    /*ActorDamageByActorHook::unhook();
    ActorDamageByBlockHook::unhook();
    ActorDamageByChildHook::unhook();*/
}
