#pragma once
#include "FormLoader.h"

// Credit note: po3 for Offensive spell AI in po3 tweaks.
// Code isnt the same, but this hooks the same vtable function, and I used it as a reference to do so.
namespace Hooks
{
    template <class T>
    class CheckShouldEquip
    {
    public:
        static void Install(REL::VariantID a_vtable_id)
        {
            logger::info("Installing Check Equip: {} hook", typeid(T).name());

            REL::Relocation<std::uintptr_t> vtbl{ a_vtable_id };
            func = vtbl.write_vfunc(0xF, thunk);

            logger::info("Installed Check Equip: {} hook", typeid(T).name());
        }

    private:
        static bool thunk(RE::CombatInventoryItemMagicT<RE::CombatInventoryItemShout, T>* a_this, RE::CombatController* a_controller)
        {
            auto result = func(a_this, a_controller);


            if (result && a_this->IsValid()) {
                const auto& runtimeData = a_controller->GetRuntimeData();
                const auto attacker = runtimeData.handleCount ? runtimeData.cachedAttacker : a_controller->attackerHandle.get();
                if (attacker && !attacker->IsPlayer() && attacker->HasKeywordByEditorID("ActorTypeDragon"sv)) {
                    logger::debug("-----------------------");
                    logger::debug("Check equip {}", attacker->GetName());
                    auto shout = a_this->item->As<RE::TESShout>();

                    auto variationSpell01 = shout ? shout->variations[0].spell : nullptr;

                    if (variationSpell01 && variationSpell01->HasKeyword(FormLoader::GetSingleton()->noShoutKeyword)) {
                        return false;
                    }

                }
            }

            return result;
        }

        inline static REL::Relocation<decltype(thunk)> func;
    };

    class OnActorUpdate
    {

            //REL::Relocation<std::uintptr_t> EvaluateProcessHook{ REL::RelocationID(36407, 37401), REL::Relocate(0x44, 0x44) };

    public:
        static void Install()
        {
            logger::info("Installing Actor update");
            const auto site = FindUpdateCallSite();
            if (!site) {
                logger::error("Actor update call not found on this game version; combat target tracking is disabled");
                return;
            }

            auto& trampoline = SKSE::GetTrampoline();
            _Update          = trampoline.write_call<5>(site, Update);
            logger::info("Hook installed");
        }

    private:
        // The call moved within Actor::Update on 1.7, and a target outside the game image means
        // another plugin hooked it first; anything else is left unpatched.
        static std::uintptr_t FindUpdateCallSite()
        {
            const auto actorUpdate = REL::RelocationID(36357, 37348).address();
            const auto callee = REL::RelocationID(36452, 37448).address();
            const auto text = REL::Module::get().segment(REL::Segment::textx);
            const bool is17 = REL::Module::get().version() >= SKSE::RUNTIME_SSE_1_7_99;
            const auto site = actorUpdate + (is17 ? REL::Relocate(0x6D3, 0x683) : REL::Relocate(0x6D3, 0x674));

            if (*reinterpret_cast<const std::uint8_t*>(site) != 0xE8) {
                return 0;
            }
            const auto target = site + 5 + *reinterpret_cast<const std::int32_t*>(site + 1);
            const bool hookedElsewhere = target < text.address() || target >= text.address() + text.size();
            return target == callee || hookedElsewhere ? site : 0;
        }

    public:
        static std::string intToHexString(int value)
        {
            std::stringstream stream;
            stream << std::hex << value; // Convert integer to hexadecimal string
            return stream.str();         // Return the string representation
        }

    private:
        static float Update(RE::Actor* a_actor, float a_zPos, RE::TESObjectCELL* a_cell)
        {
            if (a_actor && !a_actor->IsPlayer() && a_actor->HasKeywordByEditorID("ActorTypeDragon"sv)) {
                logger::debug("-----------------------");
                logger::debug("Actor update {}", a_actor->GetName());

                auto* formLoader = FormLoader::GetSingleton();

                bool expected = false;
                if (formLoader->isRunning.compare_exchange_strong(expected, true)) {
                    auto combatTarget = a_actor->GetActorRuntimeData().currentCombatTarget;

                    if (combatTarget) {
                        logger::debug("Combat target: {}", combatTarget.get()->GetName());

                        if (const auto process = a_actor->GetActorRuntimeData().currentProcess) {
                            auto currentPackage = process->currentPackage.data;

                            auto package = process->currentPackage.package;
                            if (package) {
                                logger::debug("Current package {}", intToHexString(package->GetFormID()));
                            }

                            if (process->currentPackage.target && process->currentPackage.target.get()->GetFormID() == a_actor->GetFormID()) {
                                logger::debug("Package target was self, not swapping");
                            }
                            else {
                                if (process->currentPackage.target) {
                                    logger::debug("Package target was {}", process->currentPackage.target.get()->GetName());
                                }

                                auto xMarker = formLoader->xMarker;

                                if (xMarker) {
                                    auto targetActorPtr = combatTarget.get();
                                    if (targetActorPtr != nullptr) {
                                        auto targetActor = targetActorPtr.get();
                                        if (targetActor) {
                                            xMarker->MoveTo(targetActor);
                                        }
                                    }
                                }
                            }
                        }
                    }
                    else {
                        logger::debug("No Combat target");
                    }
                    formLoader->isRunning = false;
                }
                else {
                    logger::debug("Xmarker movement already in progress. Skipping");
                }
            }

            return _Update(a_actor, a_zPos, a_cell);
        }

        inline static REL::Relocation<decltype(Update)> _Update;
    };

    void Install()
    {
        CheckShouldEquip<RE::CombatMagicCasterTargetEffect>::Install(RE::VTABLE_CombatInventoryItemMagicT_CombatInventoryItemShout_CombatMagicCasterTargetEffect_[0]);
        CheckShouldEquip<RE::CombatInventoryItemShout>::Install(RE::VTABLE_CombatInventoryItemMagicT_CombatInventoryItemShout_CombatMagicCasterOffensive_[0]);
        CheckShouldEquip<RE::CombatMagicCasterSummon>::Install(RE::VTABLE_CombatInventoryItemMagicT_CombatInventoryItemShout_CombatMagicCasterSummon_[0]);
        CheckShouldEquip<RE::CombatMagicCasterReanimate>::Install(RE::VTABLE_CombatInventoryItemMagicT_CombatInventoryItemShout_CombatMagicCasterReanimate_[0]);
        CheckShouldEquip<RE::CombatMagicCasterRestore>::Install(RE::VTABLE_CombatInventoryItemMagicT_CombatInventoryItemShout_CombatMagicCasterRestore_[0]);
        CheckShouldEquip<RE::CombatMagicCasterScript>::Install(RE::VTABLE_CombatInventoryItemMagicT_CombatInventoryItemShout_CombatMagicCasterScript_[0]);
        CheckShouldEquip<RE::CombatMagicCasterStagger>::Install(RE::VTABLE_CombatInventoryItemMagicT_CombatInventoryItemShout_CombatMagicCasterStagger_[0]);
        CheckShouldEquip<RE::CombatMagicCasterWard>::Install(RE::VTABLE_CombatInventoryItemMagicT_CombatInventoryItemShout_CombatMagicCasterWard_[0]);
        CheckShouldEquip<RE::CombatMagicCasterBoundItem>::Install(RE::VTABLE_CombatInventoryItemMagicT_CombatInventoryItemShout_CombatMagicCasterBoundItem_[0]);
        CheckShouldEquip<RE::CombatMagicCasterCloak>::Install(RE::VTABLE_CombatInventoryItemMagicT_CombatInventoryItemShout_CombatMagicCasterCloak_[0]);
        CheckShouldEquip<RE::CombatMagicCasterDisarm>::Install(RE::VTABLE_CombatInventoryItemMagicT_CombatInventoryItemShout_CombatMagicCasterDisarm_[0]);
        CheckShouldEquip<RE::CombatMagicCasterInvisibility>::Install(RE::VTABLE_CombatInventoryItemMagicT_CombatInventoryItemShout_CombatMagicCasterInvisibility_[0]);
        CheckShouldEquip<RE::CombatMagicCasterLight>::Install(RE::VTABLE_CombatInventoryItemMagicT_CombatInventoryItemShout_CombatMagicCasterLight_[0]);
        CheckShouldEquip<RE::CombatMagicCasterParalyze>::Install(RE::VTABLE_CombatInventoryItemMagicT_CombatInventoryItemShout_CombatMagicCasterParalyze_[0]);
        CheckShouldEquip<RE::CombatMagicCasterWard>::Install(RE::VTABLE_CombatInventoryItemMagicT_CombatInventoryItemShout_CombatMagicCasterWard_[0]);

        logger::info("\t\tInstalled magic caster vtable hooks"sv);

        OnActorUpdate::Install();
        logger::info("Installed Actor Update hook");
    }
}
