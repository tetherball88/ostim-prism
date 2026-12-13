#pragma once

#include "PCH.h"
#include <atomic>
#include <cstdint>

class AddonCompat {
public:
    static AddonCompat* GetSingleton() {
        static AddonCompat singleton;
        return &singleton;
    }

    // Detects installed OStim add-ons (OStim, OEndurance, OCum) on kDataLoaded.
    void Initialize();

    // Disables OStim/OEndurance/OCum native HUD bars on game load/new game.
    void OnGameLoaded();

    // Clears pending delayed tasks on pre-load.
    void OnPreLoadGame();

    // Triggered when player thread (0) starts: hides OCum bar and queries OCum progress.
    void OnThreadStarted(uint32_t threadID);

    // Triggered periodically (every 5s) while player thread (0) is running.
    void UpdateOCumActors(uint32_t threadID);

    // Triggered when OCum fires "ocum_play_cum_shoot_effect".
    void OnOCumShootEffect(RE::Actor* orgasmer, float numArg);

    // Hides OCum's native SkyUI widget bar via Scaleform on the UI thread.
    // Returns true if the widget root was initialized and the hide task was queued.
    bool HideOCumBar();

    bool HasOCum() const { return hasOCum; }

private:
    bool hasOStim = false;
    bool hasOEndurance = false;
    bool hasOCum = false;
    std::atomic<uint64_t> loadGeneration{0};

    void DisableOStimBars();
    void DisableOEnduranceBars();
    void QueryOCumActor(RE::Actor* actor, RE::BSTSmartPointer<RE::BSScript::Object>& ocumObj);

    AddonCompat() = default;
    ~AddonCompat() = default;
    AddonCompat(const AddonCompat&) = delete;
    AddonCompat& operator=(const AddonCompat&) = delete;
};
