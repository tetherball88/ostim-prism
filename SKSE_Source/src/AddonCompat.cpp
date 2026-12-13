#include "AddonCompat.h"
#include "OStimDataProvider.h"
#include "PrismaUIManager.h"

#include <algorithm>
#include <chrono>
#include <cstring>
#include <memory>
#include <mutex>
#include <optional>
#include <string>
#include <string_view>
#include <thread>

#ifdef GetObject
#undef GetObject
#endif

namespace {
    RE::TESGlobal* FindGlobal(
        RE::TESDataHandler* dh,
        RE::FormID localID,
        std::string_view pluginName,
        std::string_view editorID)
    {
        if (!dh) return nullptr;

        if (auto* g = dh->LookupForm<RE::TESGlobal>(localID, pluginName)) {
            const char* edid = g->GetFormEditorID();
            if (!edid || !edid[0] || _stricmp(edid, editorID.data()) == 0) {
                return g;
            }
        }

        for (auto* g : dh->GetFormArray<RE::TESGlobal>()) {
            if (!g) continue;
            const char* edid = g->GetFormEditorID();
            if (edid && _stricmp(edid, editorID.data()) == 0) {
                return g;
            }
        }
        return nullptr;
    }

    RE::BSTSmartPointer<RE::BSScript::Object> GetOCumScriptObject() {
        auto* dh = RE::TESDataHandler::GetSingleton();
        if (!dh) return nullptr;

        auto* ocumQuest = dh->LookupForm<RE::TESQuest>(0x800, "OCum.esp");
        if (!ocumQuest) return nullptr;

        const auto* skyrimVM = RE::SkyrimVM::GetSingleton();
        auto vm = skyrimVM ? skyrimVM->GetImpl() : nullptr;
        if (!vm) return nullptr;

        auto* policy = vm->GetObjectHandlePolicy();
        if (!policy) return nullptr;

        const RE::VMHandle handle = policy->GetHandleForObject(RE::TESQuest::FORMTYPE, ocumQuest);
        if (handle == policy->EmptyHandle()) return nullptr;

        RE::BSTSmartPointer<RE::BSScript::Object> obj;
        if (vm->FindBoundObject(handle, "OCumScript", obj) && obj) {
            return obj;
        }
        return nullptr;
    }

    struct CumQueryState {
        RE::FormID actorFormID = 0;
        std::mutex mtx;
        std::optional<float> current;
        std::optional<float> max;

        void TryPublishLocked() {
            if (!current.has_value() || !max.has_value()) return;
            if (*max <= 0.0f) return;
            const float progress = std::clamp((*current / *max) * 100.0f, 0.0f, 100.0f);
            OStimDataProvider::GetSingleton()->SetActorAdditionalProgress(actorFormID, progress);
        }
    };

    struct CumAmountCallback final : RE::BSScript::IStackCallbackFunctor {
        std::shared_ptr<CumQueryState> state;
        bool isMax = false;

        CumAmountCallback(std::shared_ptr<CumQueryState> s, bool maxFlag)
            : state(std::move(s)), isMax(maxFlag) {}

        void operator()(RE::BSScript::Variable a_result) override {
            if (!state) return;
            float val = 0.0f;
            if (a_result.IsFloat()) {
                val = a_result.GetFloat();
            } else if (a_result.IsInt()) {
                val = static_cast<float>(a_result.GetSInt());
            } else {
                return;
            }

            std::lock_guard<std::mutex> lock(state->mtx);
            if (isMax) {
                state->max = val;
            } else {
                state->current = val;
            }
            state->TryPublishLocked();
        }

        void SetObject(const RE::BSTSmartPointer<RE::BSScript::Object>&) override {}
    };
}

void AddonCompat::Initialize() {
    auto* dh = RE::TESDataHandler::GetSingleton();
    if (!dh) return;

    hasOStim = dh->LookupModByName("OStim.esp") != nullptr;
    hasOEndurance = dh->LookupModByName("OEndurance.esp") != nullptr;
    hasOCum = dh->LookupModByName("OCum.esp") != nullptr;

    SKSE::log::info("AddonCompat initialized: OStim={}, OEndurance={}, OCum={}",
        hasOStim, hasOEndurance, hasOCum);
}

void AddonCompat::OnPreLoadGame() {
    ++loadGeneration;
}

void AddonCompat::OnGameLoaded() {
    const uint64_t gen = ++loadGeneration;

    // Only suppress native HUD bars when Magelight UI is actually available
    if (!PrismaUIManager::GetSingleton()->IsAvailable()) {
        return;
    }

    SKSE::GetTaskInterface()->AddTask([this, gen]() {
        if (loadGeneration.load() != gen) return;

        DisableOStimBars();
        DisableOEnduranceBars();
        HideOCumBar();
    });

    // OCumScript::OnLoad() waits 1s before calling InitBar(), and SkyUI widgets initialize asynchronously.
    // Re-apply HideOCumBar() after a short delay so the native OCum bar stays hidden.
    if (hasOCum) {
        std::thread([this, gen]() {
            std::this_thread::sleep_for(std::chrono::milliseconds(2500));
            if (loadGeneration.load() != gen) return;
            SKSE::GetTaskInterface()->AddTask([this, gen]() {
                if (loadGeneration.load() != gen) return;
                HideOCumBar();
            });
        }).detach();
    }
}

void AddonCompat::DisableOStimBars() {
    if (!hasOStim) return;
    auto* dh = RE::TESDataHandler::GetSingleton();
    if (!dh) return;

    if (auto* playerBar = FindGlobal(dh, 0xE00, "OStim.esp", "OStimEnablePlayerBar")) {
        playerBar->value = 0.0f;
    }
    if (auto* npcBar = FindGlobal(dh, 0xE01, "OStim.esp", "OStimEnableNpcBar")) {
        npcBar->value = 0.0f;
    }
    SKSE::log::info("AddonCompat: disabled OStim built-in excitement bars");
}

void AddonCompat::DisableOEnduranceBars() {
    if (!hasOEndurance) return;
    auto* dh = RE::TESDataHandler::GetSingleton();
    if (!dh) return;

    bool changed = false;
    if (auto* playerBar = FindGlobal(dh, 0x806, "OEndurance.esp", "OEnduranceShowStaminaBarPlayer")) {
        playerBar->value = 0.0f;
        changed = true;
    }
    if (auto* npcBar = FindGlobal(dh, 0x807, "OEndurance.esp", "OEnduranceShowStaminaBarNpc")) {
        npcBar->value = 0.0f;
        changed = true;
    }
    if (changed) {
        SKSE::log::info("AddonCompat: disabled OEndurance built-in stamina bars");
    }
}

void AddonCompat::HideOCumBar() {
    if (!hasOCum) return;

    RE::BSTSmartPointer<RE::BSScript::Object> cumBarObj;
    if (auto ocumObj = GetOCumScriptObject()) {
        if (const auto* barVar = ocumObj->GetProperty("CumBar"); barVar && barVar->IsObject()) {
            cumBarObj = barVar->GetObject();
        }
    }

    if (!cumBarObj) {
        auto* dh = RE::TESDataHandler::GetSingleton();
        auto* barQuest = dh ? dh->LookupForm<RE::TESQuest>(0xF45, "OCum.esp") : nullptr;
        const auto* skyrimVM = RE::SkyrimVM::GetSingleton();
        auto vm = skyrimVM ? skyrimVM->GetImpl() : nullptr;
        auto* policy = vm ? vm->GetObjectHandlePolicy() : nullptr;
        if (barQuest && vm && policy) {
            const RE::VMHandle handle = policy->GetHandleForObject(RE::TESQuest::FORMTYPE, barQuest);
            if (handle != policy->EmptyHandle()) {
                vm->FindBoundObject(handle, "OSexBar", cumBarObj);
            }
        }
    }

    if (!cumBarObj) return;

    std::string widgetRoot;
    if (const auto* rootVar = cumBarObj->GetVariable("_widgetRoot"); rootVar && rootVar->IsString()) {
        widgetRoot = std::string(rootVar->GetString());
    }
    if (widgetRoot.empty()) return;

    std::string menuName = "HUD Menu";
    if (const auto* menuVar = cumBarObj->GetProperty("HUD_MENU"); menuVar && menuVar->IsString()) {
        auto sv = menuVar->GetString();
        if (!sv.empty()) {
            menuName = std::string(sv);
        }
    }

    std::string path = widgetRoot + "._visible";
    SKSE::GetTaskInterface()->AddUITask([menuName = std::move(menuName), path = std::move(path)]() {
        auto* ui = RE::UI::GetSingleton();
        if (!ui) return;
        auto menu = ui->GetMenu(menuName);
        if (menu && menu->uiMovie) {
            RE::GFxValue visible(false);
            menu->uiMovie->SetVariable(path.c_str(), visible);
        }
    });
}

void AddonCompat::OnThreadStarted(uint32_t threadID) {
    if (threadID != 0 || !hasOCum) return;
    if (!PrismaUIManager::GetSingleton()->IsAvailable()) return;

    HideOCumBar();
}

void AddonCompat::UpdateOCumActors(uint32_t threadID) {
    if (threadID != 0 || !hasOCum) return;

    auto ocumObj = GetOCumScriptObject();
    if (!ocumObj) return;

    const auto* skyrimVM = RE::SkyrimVM::GetSingleton();
    auto vm = skyrimVM ? skyrimVM->GetImpl() : nullptr;
    if (!vm) return;

    const auto maleActors = OStimDataProvider::GetSingleton()->GetNonFemaleActorFormIDs(threadID);
    for (RE::FormID formID : maleActors) {
        auto* actor = RE::TESForm::LookupByID<RE::Actor>(formID);
        if (!actor) continue;

        auto state = std::make_shared<CumQueryState>();
        state->actorFormID = formID;

        {
            std::unique_ptr<RE::BSScript::IFunctionArguments> args(RE::MakeFunctionArguments(static_cast<RE::Actor*>(actor)));
            RE::BSTSmartPointer<RE::BSScript::IStackCallbackFunctor> cb = RE::make_smart<CumAmountCallback>(state, false);
            vm->DispatchMethodCall(ocumObj, "GetCumStoredAmount", args.get(), cb);
        }
        {
            std::unique_ptr<RE::BSScript::IFunctionArguments> args(RE::MakeFunctionArguments(static_cast<RE::Actor*>(actor)));
            RE::BSTSmartPointer<RE::BSScript::IStackCallbackFunctor> cb = RE::make_smart<CumAmountCallback>(state, true);
            vm->DispatchMethodCall(ocumObj, "GetMaxCumStoragePossible", args.get(), cb);
        }
    }
}

void AddonCompat::OnOCumShootEffect(RE::Actor* orgasmer, float numArg) {
    if (!orgasmer) return;
    HideOCumBar();
    const float progress = std::clamp(numArg * 100.0f, 0.0f, 100.0f);
    SKSE::log::info("AddonCompat: ocum_play_cum_shoot_effect for {} ({:08X}) = {:.1f}%",
        orgasmer->GetName(), orgasmer->GetFormID(), progress);
    OStimDataProvider::GetSingleton()->SetActorAdditionalProgress(orgasmer->GetFormID(), progress);
}
