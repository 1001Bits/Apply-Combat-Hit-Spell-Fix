// Perk Apply Spells Fix for Fallout 4.
//
// Port of the "Perk Entry Points: Apply Spells" patch from Scrambled Bugs (Skyrim). This is an
// independent implementation for Fallout 4's code.
//
// Perk entry points of the "select spell" type (Apply Combat Hit Spell, Apply Bashing Spell,
// Apply Reanimate Spell, Apply Weapon Swing Spell, Apply Sneaking Spell, Apply Bloody Mess Spell)
// return one spell through a single result slot. BGSEntryPointFunction::SelectSpellFunction writes
// that slot for every matching perk entry, so each match overwrites the previous one and only the
// last spell is applied. Two perks (or two mods) using the same entry point cannot both work.
//
// The fix records every spell SelectSpellFunction writes during one entry point evaluation (per
// thread), and replaces the single apply call that follows each evaluation with a wrapper that
// applies every recorded spell with the same caster, target and source the game uses, then the
// game's own spell. Duplicates are applied once. VATS Apply Paralyzing Palm Spell is left as is: the
// game stores its one result in the VATS command and applies it later.

#include "SpellRecorder.h"
#include "Targets.g.h"

#include "f4fix/Ini.h"
#include "f4fix/Log.h"
#include "f4fix/Patch.h"
#include "f4fix/Plugin.h"
#include "f4fix/Verify.h"

#include <windows.h>

#include <cstddef>
#include <cstdint>

namespace perkfix
{
    namespace
    {
        constexpr std::uint32_t kSelectSpellFunctionType = 4;

        using SelectSpellFunction = void (*)(void*, std::uint32_t, std::uint8_t, void**, void*);
        // Actor::ApplySpell(target, spell, caster, source) and
        // TESObjectREFR::QuickRelease(caster, spell, target, source) share this shape.
        using ApplyFunction = void (*)(void*, void*, void*, void*);

        SelectSpellFunction g_originalSelectSpell = nullptr;
        ApplyFunction g_applySpell = nullptr;
        ApplyFunction g_quickRelease = nullptr;
        bool g_verbose = false;
        volatile LONG g_overflowReported = 0;

        thread_local Recorder t_recorder;

        void SelectSpell(void* a_perkOwner, std::uint32_t a_functionType, std::uint8_t a_argumentCount,
                         void** a_arguments, void* a_functionData) noexcept
        {
            void** slot = nullptr;
            if (a_functionType == kSelectSpellFunctionType && a_argumentCount >= 1 && a_arguments && a_arguments[0])
            {
                slot = static_cast<void**>(a_arguments[0]);
            }
            void* const before = slot ? *slot : nullptr;

            g_originalSelectSpell(a_perkOwner, a_functionType, a_argumentCount, a_arguments, a_functionData);

            if (!slot)
            {
                return;
            }
            if (OnSpellSelected(t_recorder, slot, before, *slot) && InterlockedExchange(&g_overflowReported, 1) == 0)
            {
                f4fix::Log("More than %u spells matched one entry point; extra matches were dropped.", kMaxRecorded);
            }
        }

        // Applies the recorded spells (minus duplicates and the game's own) before the game's spell.
        template <ApplyFunction* Original>
        void ApplyAll(void* a_first, void* a_spell, void* a_third, void* a_source) noexcept
        {
            void* extra[kMaxRecorded];
            const std::uint32_t extraCount = TakeExtraSpells(t_recorder, a_spell, extra);

            if (g_verbose && extraCount > 0)
            {
                f4fix::Log("Applying %u additional perk spell(s) together with %p.", extraCount, a_spell);
            }
            for (std::uint32_t i = 0; i < extraCount; ++i)
            {
                (*Original)(a_first, extra[i], a_third, a_source);
            }
            (*Original)(a_first, a_spell, a_third, a_source);
        }

        bool Install(const f4fix::Context& a_context) noexcept
        {
            const f4fix::Settings settings;
            g_verbose = settings.GetBool(L"General", L"bVerboseLogging", false);

            const gen::Profile* profile = f4fix::FindProfile(gen::kProfiles, a_context.runtime);
            if (!profile)
            {
                f4fix::Log("No address profile for this runtime.");
                return false;
            }
            f4fix::Log("Verifying %zu code windows...", profile->checkCount);
            if (!f4fix::VerifyChecks(profile->checks, profile->checkCount))
            {
                f4fix::Log("Executable bytes differ from the expected build, or another plugin already patched them.");
                return false;
            }

            const gen::Addresses& a = profile->addresses;
            g_applySpell = f4fix::FromRva<ApplyFunction>(a.applySpell);
            g_quickRelease = f4fix::FromRva<ApplyFunction>(a.quickRelease);

            if (!f4fix::InstallDetour(f4fix::FromRva(a.selectSpellFunction), reinterpret_cast<void*>(&SelectSpell),
                                      reinterpret_cast<void**>(&g_originalSelectSpell)))
            {
                return false;
            }
            f4fix::Log("BGSEntryPointFunction::SelectSpellFunction (+0x%X) detoured.", a.selectSpellFunction);

            std::size_t redirected = 0;
            for (std::size_t i = 0; i < profile->siteCount; ++i)
            {
                const gen::Site& site = profile->sites[i];
                const bool quick = site.kind == gen::ApplyKind::kQuickRelease;
                const void* wrapper = quick ? reinterpret_cast<const void*>(&ApplyAll<&g_quickRelease>)
                                            : reinterpret_cast<const void*>(&ApplyAll<&g_applySpell>);
                std::uintptr_t previous = 0;
                if (!f4fix::RedirectCall(f4fix::FromRva(site.callRva), wrapper, &previous))
                {
                    f4fix::Log("  site %s (+0x%X): redirect failed", site.name, site.callRva);
                    continue;
                }
                const std::uintptr_t expected = quick ? reinterpret_cast<std::uintptr_t>(g_quickRelease)
                                                      : reinterpret_cast<std::uintptr_t>(g_applySpell);
                f4fix::Log("  site %s (+0x%X): entry point 0x%02X%s", site.name, site.callRva, site.entryPoint,
                           previous == expected ? "" : " (unexpected previous target)");
                ++redirected;
            }
            f4fix::Log("%zu of %zu apply sites redirected.", redirected, profile->siteCount);
            return redirected > 0;
        }
    } // namespace
} // namespace perkfix

F4FIX_DEFINE_PLUGIN("PerkApplySpellsFix", 1, 0, 1, &perkfix::Install)
