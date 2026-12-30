// Addresses and expected code bytes for each supported runtime.
#pragma once

#include "f4fix/Verify.h"

#include <cstddef>
#include <cstdint>
#include <iterator>

namespace perkfix::gen
{
    enum class ApplyKind : std::uint8_t
    {
        kApplySpell,
        kQuickRelease
    };

    struct Site
    {
        std::uint32_t callRva;
        ApplyKind kind;
        std::uint8_t entryPoint;
        std::uint8_t entryPointAlt;
        const char* name;
    };

    struct Addresses
    {
        std::uint32_t selectSpellFunction;
        std::uint32_t applySpell;
        std::uint32_t quickRelease;
    };

    inline constexpr f4fix::ByteCheck kChecks_og[] = {
        // BGSEntryPointFunction::SelectSpellFunction (detoured), whole function
        {0x0561EB0, 0x66, "83 FA 04 75 5F 57 48 83 EC 20 41 0F B6 D0 49 8B F9 39 15 E9 16 1B 03 75 46 33 C9 45 84 C0 74 13 49 8B C1 48 83 38 00 74 36 FF C1 48 83 C0 08 3B CA 72 F0 48 89 5C 24 30 48 8B 5C 24 50 48 85 DB 74 0E 48 8B 03 48 8B CB FF 50 08 83 F8 05 75 0A 48 8B 0F 48 8B 43 18 48 89 01 48 8B 5C 24 30 48 83 C4 20 5F F3 C3"},
        // Actor::ApplySpell (called for extra spells); the first bytes may hold another plugin's entry hook
        {0x0E13BA0, 0x30, "?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? 57 48 83 EC 40 48 8B 02 48 8B F9 48 8B CA 48 8B DA FF 90 38 03 00 00 83 F8 0A 77 1F B9 12 04 00 00 0F"},
        // TESObjectREFR::QuickRelease(MagicItem*, TESObjectREFR*, TESBoundObject*) (called for extra spells); its entry and inner call may be hooked by other plugins
        {0x0402290, 0x3B, "?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? 48 8B 0D 4B 42 6C 05 4C 89 44 24 28 4C 8D 44 24 20 48 89 44 24 38 89 44 24 40 88 44 24 44 4C 89 4C 24 30 E8 ?? ?? ?? ?? 48 83 C4 58 C3"},
        // BGSEntryPoint::HandleEntryPoint (call target checked at every site); the first bytes may hold another plugin's entry hook
        {0x0560D00, 0x20, "?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? 20 53 48 81 EC 30 01 00 00 4C 8B C2 48 63 D9 48 85 D2"},
        // site Combat Hit / Bashing (Actor::CombatHit): HandleEntryPoint(0x33) then the apply call at 0xE05EA6
        {0x0E05E50, 0x5B, "8B D6 3D 00 00 00 0C 75 16 4C 8D 4C 24 58 4C 8D 44 24 78 B9 34 00 00 00 E8 93 AE 75 FF EB 1E 48 8D 44 24 58 4C 8D 4C 24 78 4C 8D 44 24 30 B9 33 00 00 00 48 89 44 24 20 E8 73 AE 75 FF 48 8B 54 24 58 48 85 D2 74 14 4C 8B 4C 24 30 4C 8B 85 08 01 00 00 48 8B CE E8 E5 C3 5F FF"},
        // site Reanimate (Actor::PostReanimate): HandleEntryPoint(0x35) then the apply call at 0xE15718
        {0x0E156E5, 0x38, "00 4C 8D 4C 24 30 4C 8D 44 24 40 48 8B D5 B9 35 00 00 00 48 89 44 24 20 E8 FE B5 74 FF 48 8B 94 24 80 00 00 00 48 85 D2 74 0E 45 33 C9 4C 8B C5 48 8B CF E8 83 E4 FF FF"},
        // site Weapon Swing (Actor::WeaponSwingCallBack): HandleEntryPoint(0x43) then the apply call at 0xE0045A
        {0x0E00425, 0x3A, "00 4C 8D 4C 24 30 4C 8D 44 24 40 48 8B D3 B9 43 00 00 00 48 89 44 24 20 E8 BE 08 76 FF 48 8B 94 24 88 00 00 00 48 85 D2 74 10 4C 8B 4C 24 30 4C 8B C7 48 8B CB E8 41 37 01 00"},
        // site Sneaking (Actor::SetSneaking): HandleEntryPoint(0x45) then the apply call at 0xDB8623
        {0x0DB85F3, 0x35, "FF 33 FF 40 84 F6 74 65 4C 8D 44 24 30 8D 4F 45 48 8B D3 48 89 7C 24 30 E8 F0 86 7A FF 48 8B 54 24 30 48 85 D2 74 0E 45 33 C9 4C 8B C3 48 8B CB E8 78 B5 05 00"},
        // site Bloody Mess (Actor::DismemberLimbs): HandleEntryPoint(0x88) then the apply call at 0xD9DF74
        {0x0D9DF43, 0x36, "44 24 48 4C 8D 4D 58 4C 8D 45 C0 48 8B D7 B9 88 00 00 00 48 89 44 24 20 E8 A0 2D 7C FF 48 8B 54 24 48 48 85 D2 74 0F 4C 8B 4D C0 4C 8B C7 49 8B CC E8 27 5C 07 00"},
    };
    inline constexpr Site kSites_og[] = {
        {0xE05EA6, ApplyKind::kQuickRelease, 0x33, 0x34, "Combat Hit / Bashing (Actor::CombatHit)"},
        {0xE15718, ApplyKind::kApplySpell, 0x35, 0x35, "Reanimate (Actor::PostReanimate)"},
        {0xE0045A, ApplyKind::kApplySpell, 0x43, 0x43, "Weapon Swing (Actor::WeaponSwingCallBack)"},
        {0xDB8623, ApplyKind::kApplySpell, 0x45, 0x45, "Sneaking (Actor::SetSneaking)"},
        {0xD9DF74, ApplyKind::kApplySpell, 0x88, 0x88, "Bloody Mess (Actor::DismemberLimbs)"},
    };

    inline constexpr f4fix::ByteCheck kChecks_ng[] = {
        // BGSEntryPointFunction::SelectSpellFunction (detoured), whole function
        {0x05C59B0, 0x65, "83 FA 04 75 5F 57 48 83 EC 20 41 0F B6 D0 49 8B F9 39 15 29 1B 6D 02 75 46 33 C9 45 84 C0 74 13 49 8B C1 48 83 38 00 74 36 FF C1 48 83 C0 08 3B CA 72 F0 48 89 5C 24 30 48 8B 5C 24 50 48 85 DB 74 0E 48 8B 03 48 8B CB FF 50 08 83 F8 05 75 0A 48 8B 0F 48 8B 43 18 48 89 01 48 8B 5C 24 30 48 83 C4 20 5F C3"},
        // Actor::ApplySpell (called for extra spells); the first bytes may hold another plugin's entry hook
        {0x0C5AF00, 0x30, "?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? 57 48 83 EC 40 48 8B 02 48 8B F9 48 8B CA 48 8B DA FF 90 38 03 00 00 83 F8 0A 77 1F B9 12 04 00 00 0F"},
        // TESObjectREFR::QuickRelease(MagicItem*, TESObjectREFR*, TESBoundObject*) (called for extra spells); its entry and inner call may be hooked by other plugins
        {0x04B5AF0, 0x3B, "?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? 4C 89 44 24 28 48 8B 0D 8E 73 BA 02 4C 8D 44 24 20 48 89 44 24 38 89 44 24 40 88 44 24 44 4C 89 4C 24 30 E8 ?? ?? ?? ?? 48 83 C4 58 C3"},
        // BGSEntryPoint::HandleEntryPoint (call target checked at every site); the first bytes may hold another plugin's entry hook
        {0x05C4B70, 0x20, "?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? 20 53 48 81 EC 30 01 00 00 48 63 D9 4C 8B C2 48 85 D2"},
        // site Combat Hit / Bashing (Actor::CombatHit): HandleEntryPoint(0x33) then the apply call at 0xC51B51
        {0x0C51AFC, 0x5A, "00 00 0E 3D 00 00 00 0C 75 15 4C 8D 4C 24 58 B9 34 00 00 00 4C 8D 45 88 E8 57 30 97 FF EB 1D 48 8D 44 24 58 B9 33 00 00 00 4C 8D 4D 88 48 89 44 24 20 4C 8D 44 24 30 E8 38 30 97 FF 48 8B 54 24 58 48 85 D2 74 14 4C 8B 4C 24 30 48 8B CE 4C 8B 85 08 01 00 00 E8 9A 3F 86 FF"},
        // site Weapon Swing (Actor::WeaponSwingCallBack): HandleEntryPoint(0x43) then the apply call at 0xC4B955
        {0x0C4B923, 0x37, "60 48 8B D7 4C 8D 4C 24 30 48 89 44 24 20 4C 8D 44 24 40 B9 43 00 00 00 E8 30 92 97 FF 48 8B 54 24 60 48 85 D2 74 10 4C 8B 4C 24 30 4C 8B C3 48 8B CF E8 A6 F5 00 00"},
        // site Sneaking (Actor::SetSneaking): HandleEntryPoint(0x45) then the apply call at 0xC207E2
        {0x0C207B2, 0x35, "74 6D 4C 8D 44 24 30 48 C7 44 24 30 00 00 00 00 48 8B D3 B9 45 00 00 00 E8 A1 43 9A FF 48 8B 54 24 30 48 85 D2 74 0E 45 33 C9 4C 8B C3 48 8B CB E8 19 A7 03 00"},
        // site Bloody Mess (Actor::DismemberLimbs): HandleEntryPoint(0x88) then the apply call at 0xC033AA
        {0x0C03379, 0x36, "44 24 60 48 8B D7 4C 8D 4D 00 48 89 44 24 20 4C 8D 45 C0 B9 88 00 00 00 E8 DA 17 9C FF 48 8B 54 24 60 48 85 D2 74 0F 4C 8B 4D C0 4C 8B C7 48 8B CB E8 51 7B 05 00"},
    };
    inline constexpr Site kSites_ng[] = {
        {0xC51B51, ApplyKind::kQuickRelease, 0x33, 0x34, "Combat Hit / Bashing (Actor::CombatHit)"},
        {0xC4B955, ApplyKind::kApplySpell, 0x43, 0x43, "Weapon Swing (Actor::WeaponSwingCallBack)"},
        {0xC207E2, ApplyKind::kApplySpell, 0x45, 0x45, "Sneaking (Actor::SetSneaking)"},
        {0xC033AA, ApplyKind::kApplySpell, 0x88, 0x88, "Bloody Mess (Actor::DismemberLimbs)"},
    };

    inline constexpr f4fix::ByteCheck kChecks_ae191[] = {
        // BGSEntryPointFunction::SelectSpellFunction (detoured), whole function
        {0x0619360, 0x65, "83 FA 04 75 5F 57 48 83 EC 20 41 0F B6 D0 49 8B F9 39 15 B9 43 8E 02 75 46 33 C9 45 84 C0 74 13 49 8B C1 48 83 38 00 74 36 FF C1 48 83 C0 08 3B CA 72 F0 48 89 5C 24 30 48 8B 5C 24 50 48 85 DB 74 0E 48 8B 03 48 8B CB FF 50 08 83 F8 05 75 0A 48 8B 0F 48 8B 43 18 48 89 01 48 8B 5C 24 30 48 83 C4 20 5F C3"},
        // Actor::ApplySpell (called for extra spells); the first bytes may hold another plugin's entry hook
        {0x0CE09B0, 0x30, "?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? 57 48 83 EC 40 48 8B 02 48 8B F9 48 8B CA 48 8B DA FF 90 38 03 00 00 83 F8 0A 77 1F B9 12 04 00 00 0F"},
        // TESObjectREFR::QuickRelease(MagicItem*, TESObjectREFR*, TESBoundObject*) (called for extra spells); its entry and inner call may be hooked by other plugins
        {0x0509A10, 0x3B, "?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? 4C 89 44 24 28 48 8B 0D CE AC DE 02 4C 8D 44 24 20 48 89 44 24 38 89 44 24 40 88 44 24 44 4C 89 4C 24 30 E8 ?? ?? ?? ?? 48 83 C4 58 C3"},
        // BGSEntryPoint::HandleEntryPoint (call target checked at every site); the first bytes may hold another plugin's entry hook
        {0x0618520, 0x20, "?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? 20 53 48 81 EC 30 01 00 00 48 63 D9 4C 8B C2 48 85 D2"},
        // site Combat Hit / Bashing (Actor::CombatHit): HandleEntryPoint(0x33) then the apply call at 0xCD7601
        {0x0CD75AC, 0x5A, "00 00 0E 3D 00 00 00 0C 75 15 4C 8D 4C 24 58 B9 34 00 00 00 4C 8D 45 88 E8 57 0F 94 FF EB 1D 48 8D 44 24 58 B9 33 00 00 00 4C 8D 4D 88 48 89 44 24 20 4C 8D 44 24 30 E8 38 0F 94 FF 48 8B 54 24 58 48 85 D2 74 14 4C 8B 4C 24 30 48 8B CE 4C 8B 85 08 01 00 00 E8 0A 24 83 FF"},
        // site Weapon Swing (Actor::WeaponSwingCallBack): HandleEntryPoint(0x43) then the apply call at 0xCD1405
        {0x0CD13D3, 0x37, "60 48 8B D7 4C 8D 4C 24 30 48 89 44 24 20 4C 8D 44 24 40 B9 43 00 00 00 E8 30 71 94 FF 48 8B 54 24 60 48 85 D2 74 10 4C 8B 4C 24 30 4C 8B C3 48 8B CF E8 A6 F5 00 00"},
        // site Sneaking (Actor::SetSneaking): HandleEntryPoint(0x45) then the apply call at 0xCA6292
        {0x0CA6262, 0x35, "74 6D 4C 8D 44 24 30 48 C7 44 24 30 00 00 00 00 48 8B D3 B9 45 00 00 00 E8 A1 22 97 FF 48 8B 54 24 30 48 85 D2 74 0E 45 33 C9 4C 8B C3 48 8B CB E8 19 A7 03 00"},
        // site Bloody Mess (Actor::DismemberLimbs): HandleEntryPoint(0x88) then the apply call at 0xC88E5A
        {0x0C88E29, 0x36, "44 24 60 48 8B D7 4C 8D 4D 00 48 89 44 24 20 4C 8D 45 C0 B9 88 00 00 00 E8 DA F6 98 FF 48 8B 54 24 60 48 85 D2 74 0F 4C 8B 4D C0 4C 8B C7 48 8B CB E8 51 7B 05 00"},
    };
    inline constexpr Site kSites_ae191[] = {
        {0xCD7601, ApplyKind::kQuickRelease, 0x33, 0x34, "Combat Hit / Bashing (Actor::CombatHit)"},
        {0xCD1405, ApplyKind::kApplySpell, 0x43, 0x43, "Weapon Swing (Actor::WeaponSwingCallBack)"},
        {0xCA6292, ApplyKind::kApplySpell, 0x45, 0x45, "Sneaking (Actor::SetSneaking)"},
        {0xC88E5A, ApplyKind::kApplySpell, 0x88, 0x88, "Bloody Mess (Actor::DismemberLimbs)"},
    };

    inline constexpr f4fix::ByteCheck kChecks_ae221[] = {
        // BGSEntryPointFunction::SelectSpellFunction (detoured), whole function
        {0x0619380, 0x65, "83 FA 04 75 5F 57 48 83 EC 20 41 0F B6 D0 49 8B F9 39 15 E9 43 8E 02 75 46 33 C9 45 84 C0 74 13 49 8B C1 48 83 38 00 74 36 FF C1 48 83 C0 08 3B CA 72 F0 48 89 5C 24 30 48 8B 5C 24 50 48 85 DB 74 0E 48 8B 03 48 8B CB FF 50 08 83 F8 05 75 0A 48 8B 0F 48 8B 43 18 48 89 01 48 8B 5C 24 30 48 83 C4 20 5F C3"},
        // Actor::ApplySpell (called for extra spells); the first bytes may hold another plugin's entry hook
        {0x0CE0B40, 0x30, "?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? 57 48 83 EC 40 48 8B 02 48 8B F9 48 8B CA 48 8B DA FF 90 38 03 00 00 83 F8 0A 77 1F B9 12 04 00 00 0F"},
        // TESObjectREFR::QuickRelease(MagicItem*, TESObjectREFR*, TESBoundObject*) (called for extra spells); its entry and inner call may be hooked by other plugins
        {0x0509A20, 0x3B, "?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? 4C 89 44 24 28 48 8B 0D 3E AD DE 02 4C 8D 44 24 20 48 89 44 24 38 89 44 24 40 88 44 24 44 4C 89 4C 24 30 E8 ?? ?? ?? ?? 48 83 C4 58 C3"},
        // BGSEntryPoint::HandleEntryPoint (call target checked at every site); the first bytes may hold another plugin's entry hook
        {0x0618540, 0x20, "?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? 20 53 48 81 EC 30 01 00 00 48 63 D9 4C 8B C2 48 85 D2"},
        // site Combat Hit / Bashing (Actor::CombatHit): HandleEntryPoint(0x33) then the apply call at 0xCD7791
        {0x0CD773C, 0x5A, "00 00 0E 3D 00 00 00 0C 75 15 4C 8D 4C 24 58 B9 34 00 00 00 4C 8D 45 88 E8 E7 0D 94 FF EB 1D 48 8D 44 24 58 B9 33 00 00 00 4C 8D 4D 88 48 89 44 24 20 4C 8D 44 24 30 E8 C8 0D 94 FF 48 8B 54 24 58 48 85 D2 74 14 4C 8B 4C 24 30 48 8B CE 4C 8B 85 08 01 00 00 E8 8A 22 83 FF"},
        // site Weapon Swing (Actor::WeaponSwingCallBack): HandleEntryPoint(0x43) then the apply call at 0xCD1595
        {0x0CD1563, 0x37, "60 48 8B D7 4C 8D 4C 24 30 48 89 44 24 20 4C 8D 44 24 40 B9 43 00 00 00 E8 C0 6F 94 FF 48 8B 54 24 60 48 85 D2 74 10 4C 8B 4C 24 30 4C 8B C3 48 8B CF E8 A6 F5 00 00"},
        // site Sneaking (Actor::SetSneaking): HandleEntryPoint(0x45) then the apply call at 0xCA6422
        {0x0CA63F2, 0x35, "74 6D 4C 8D 44 24 30 48 C7 44 24 30 00 00 00 00 48 8B D3 B9 45 00 00 00 E8 31 21 97 FF 48 8B 54 24 30 48 85 D2 74 0E 45 33 C9 4C 8B C3 48 8B CB E8 19 A7 03 00"},
        // site Bloody Mess (Actor::DismemberLimbs): HandleEntryPoint(0x88) then the apply call at 0xC88FEA
        {0x0C88FB9, 0x36, "44 24 60 48 8B D7 4C 8D 4D 00 48 89 44 24 20 4C 8D 45 C0 B9 88 00 00 00 E8 6A F5 98 FF 48 8B 54 24 60 48 85 D2 74 0F 4C 8B 4D C0 4C 8B C7 48 8B CB E8 51 7B 05 00"},
    };
    inline constexpr Site kSites_ae221[] = {
        {0xCD7791, ApplyKind::kQuickRelease, 0x33, 0x34, "Combat Hit / Bashing (Actor::CombatHit)"},
        {0xCD1595, ApplyKind::kApplySpell, 0x43, 0x43, "Weapon Swing (Actor::WeaponSwingCallBack)"},
        {0xCA6422, ApplyKind::kApplySpell, 0x45, 0x45, "Sneaking (Actor::SetSneaking)"},
        {0xC88FEA, ApplyKind::kApplySpell, 0x88, 0x88, "Bloody Mess (Actor::DismemberLimbs)"},
    };

    inline constexpr f4fix::ByteCheck kChecks_ae240[] = {
        // BGSEntryPointFunction::SelectSpellFunction (detoured), whole function
        {0x06196A0, 0x65, "83 FA 04 75 5F 57 48 83 EC 20 41 0F B6 D0 49 8B F9 39 15 C9 F0 8E 02 75 46 33 C9 45 84 C0 74 13 49 8B C1 48 83 38 00 74 36 FF C1 48 83 C0 08 3B CA 72 F0 48 89 5C 24 30 48 8B 5C 24 50 48 85 DB 74 0E 48 8B 03 48 8B CB FF 50 08 83 F8 05 75 0A 48 8B 0F 48 8B 43 18 48 89 01 48 8B 5C 24 30 48 83 C4 20 5F C3"},
        // Actor::ApplySpell (called for extra spells); the first bytes may hold another plugin's entry hook
        {0x0CE0ED0, 0x30, "?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? 57 48 83 EC 40 48 8B 02 48 8B F9 48 8B CA 48 8B DA FF 90 38 03 00 00 83 F8 0A 77 1F B9 12 04 00 00 0F"},
        // TESObjectREFR::QuickRelease(MagicItem*, TESObjectREFR*, TESBoundObject*) (called for extra spells); its entry and inner call may be hooked by other plugins
        {0x0509D40, 0x3B, "?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? 4C 89 44 24 28 48 8B 0D AE 5A DF 02 4C 8D 44 24 20 48 89 44 24 38 89 44 24 40 88 44 24 44 4C 89 4C 24 30 E8 ?? ?? ?? ?? 48 83 C4 58 C3"},
        // BGSEntryPoint::HandleEntryPoint (call target checked at every site); the first bytes may hold another plugin's entry hook
        {0x0618860, 0x20, "?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? 20 53 48 81 EC 30 01 00 00 48 63 D9 4C 8B C2 48 85 D2"},
        // site Combat Hit / Bashing (Actor::CombatHit): HandleEntryPoint(0x33) then the apply call at 0xCD7B21
        {0x0CD7ACC, 0x5A, "00 00 0E 3D 00 00 00 0C 75 15 4C 8D 4C 24 58 B9 34 00 00 00 4C 8D 45 88 E8 77 0D 94 FF EB 1D 48 8D 44 24 58 B9 33 00 00 00 4C 8D 4D 88 48 89 44 24 20 4C 8D 44 24 30 E8 58 0D 94 FF 48 8B 54 24 58 48 85 D2 74 14 4C 8B 4C 24 30 48 8B CE 4C 8B 85 08 01 00 00 E8 1A 22 83 FF"},
        // site Weapon Swing (Actor::WeaponSwingCallBack): HandleEntryPoint(0x43) then the apply call at 0xCD1925
        {0x0CD18F3, 0x37, "60 48 8B D7 4C 8D 4C 24 30 48 89 44 24 20 4C 8D 44 24 40 B9 43 00 00 00 E8 50 6F 94 FF 48 8B 54 24 60 48 85 D2 74 10 4C 8B 4C 24 30 4C 8B C3 48 8B CF E8 A6 F5 00 00"},
        // site Sneaking (Actor::SetSneaking): HandleEntryPoint(0x45) then the apply call at 0xCA67B2
        {0x0CA6782, 0x35, "74 6D 4C 8D 44 24 30 48 C7 44 24 30 00 00 00 00 48 8B D3 B9 45 00 00 00 E8 C1 20 97 FF 48 8B 54 24 30 48 85 D2 74 0E 45 33 C9 4C 8B C3 48 8B CB E8 19 A7 03 00"},
        // site Bloody Mess (Actor::DismemberLimbs): HandleEntryPoint(0x88) then the apply call at 0xC8937A
        {0x0C89349, 0x36, "44 24 60 48 8B D7 4C 8D 4D 00 48 89 44 24 20 4C 8D 45 C0 B9 88 00 00 00 E8 FA F4 98 FF 48 8B 54 24 60 48 85 D2 74 0F 4C 8B 4D C0 4C 8B C7 48 8B CB E8 51 7B 05 00"},
    };
    inline constexpr Site kSites_ae240[] = {
        {0xCD7B21, ApplyKind::kQuickRelease, 0x33, 0x34, "Combat Hit / Bashing (Actor::CombatHit)"},
        {0xCD1925, ApplyKind::kApplySpell, 0x43, 0x43, "Weapon Swing (Actor::WeaponSwingCallBack)"},
        {0xCA67B2, ApplyKind::kApplySpell, 0x45, 0x45, "Sneaking (Actor::SetSneaking)"},
        {0xC8937A, ApplyKind::kApplySpell, 0x88, 0x88, "Bloody Mess (Actor::DismemberLimbs)"},
    };

    inline constexpr f4fix::ByteCheck kChecks_vr[] = {
        // BGSEntryPointFunction::SelectSpellFunction (detoured), whole function
        {0x054C9D0, 0x66, "83 FA 04 75 5F 57 48 83 EC 20 41 0F B6 D0 49 8B F9 39 15 89 E4 1E 03 75 46 33 C9 45 84 C0 74 13 49 8B C1 48 83 38 00 74 36 FF C1 48 83 C0 08 3B CA 72 F0 48 89 5C 24 30 48 8B 5C 24 50 48 85 DB 74 0E 48 8B 03 48 8B CB FF 50 08 83 F8 05 75 0A 48 8B 0F 48 8B 43 18 48 89 01 48 8B 5C 24 30 48 83 C4 20 5F F3 C3"},
        // Actor::ApplySpell (called for extra spells); the first bytes may hold another plugin's entry hook
        {0x0E67D70, 0x30, "?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? 57 48 83 EC 40 48 8B 02 48 8B F9 48 8B CA 48 8B DA FF 90 38 03 00 00 83 F8 0A 77 1F B9 12 04 00 00 0F"},
        // TESObjectREFR::QuickRelease(MagicItem*, TESObjectREFR*, TESBoundObject*) (called for extra spells); its entry and inner call may be hooked by other plugins
        {0x03EA590, 0x3B, "?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? 48 8B 0D 3B D4 73 05 4C 89 44 24 28 4C 8D 44 24 20 48 89 44 24 38 89 44 24 40 88 44 24 44 4C 89 4C 24 30 E8 ?? ?? ?? ?? 48 83 C4 58 C3"},
        // BGSEntryPoint::HandleEntryPoint (call target checked at every site); the first bytes may hold another plugin's entry hook
        {0x054B7E0, 0x20, "?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? 20 53 48 81 EC 30 01 00 00 4C 8B C2 48 63 D9 48 85 D2"},
        // site Combat Hit / Bashing (Actor::CombatHit): HandleEntryPoint(0x33) then the apply call at 0xE5855D
        {0x0E58508, 0x5A, "48 8B D6 3D 00 00 00 18 75 15 4C 8D 4C 24 68 4C 8D 45 98 B9 34 00 00 00 E8 BB 32 6F FF EB 1D 48 8D 44 24 68 4C 8D 4D 98 4C 8D 44 24 40 B9 33 00 00 00 48 89 44 24 20 E8 9C 32 6F FF 48 8B 54 24 68 48 85 D2 74 14 4C 8B 4C 24 40 4C 8B 85 38 01 00 00 48 8B CE E8 2E 20 59 FF"},
        // site Reanimate (Actor::PostReanimate): HandleEntryPoint(0x35) then the apply call at 0xE698E8
        {0x0E698B5, 0x38, "00 4C 8D 4C 24 30 4C 8D 44 24 40 48 8B D5 B9 35 00 00 00 48 89 44 24 20 E8 0E 1F 6E FF 48 8B 94 24 80 00 00 00 48 85 D2 74 0E 45 33 C9 4C 8B C5 48 8B CF E8 83 E4 FF FF"},
        // site Weapon Swing (Actor::WeaponSwingCallBack): HandleEntryPoint(0x43) then the apply call at 0xE514FA
        {0x0E514C5, 0x3A, "00 4C 8D 4C 24 30 4C 8D 44 24 40 48 8B D3 B9 43 00 00 00 48 89 44 24 20 E8 FE A2 6F FF 48 8B 94 24 88 00 00 00 48 85 D2 74 10 4C 8B 4C 24 30 4C 8B C7 48 8B CB E8 71 68 01 00"},
        // site Sneaking (Actor::SetSneaking): HandleEntryPoint(0x45) then the apply call at 0xE09383
        {0x0E09353, 0x35, "FF 33 FF 40 84 F6 74 65 4C 8D 44 24 30 8D 4F 45 48 8B D3 48 89 7C 24 30 E8 70 24 74 FF 48 8B 54 24 30 48 85 D2 74 0E 45 33 C9 4C 8B C3 48 8B CB E8 E8 E9 05 00"},
        // site Bloody Mess (Actor::DismemberLimbs): HandleEntryPoint(0x88) then the apply call at 0xDEEBE4
        {0x0DEEBB3, 0x36, "44 24 48 4C 8D 4D 58 4C 8D 45 C0 48 8B D7 B9 88 00 00 00 48 89 44 24 20 E8 10 CC 75 FF 48 8B 54 24 48 48 85 D2 74 0F 4C 8B 4D C0 4C 8B C7 49 8B CC E8 87 91 07 00"},
    };
    inline constexpr Site kSites_vr[] = {
        {0xE5855D, ApplyKind::kQuickRelease, 0x33, 0x34, "Combat Hit / Bashing (Actor::CombatHit)"},
        {0xE698E8, ApplyKind::kApplySpell, 0x35, 0x35, "Reanimate (Actor::PostReanimate)"},
        {0xE514FA, ApplyKind::kApplySpell, 0x43, 0x43, "Weapon Swing (Actor::WeaponSwingCallBack)"},
        {0xE09383, ApplyKind::kApplySpell, 0x45, 0x45, "Sneaking (Actor::SetSneaking)"},
        {0xDEEBE4, ApplyKind::kApplySpell, 0x88, 0x88, "Bloody Mess (Actor::DismemberLimbs)"},
    };

    struct Profile
    {
        f4fix::Runtime runtime;
        Addresses addresses;
        const f4fix::ByteCheck* checks;
        std::size_t checkCount;
        const Site* sites;
        std::size_t siteCount;
    };

    inline constexpr Profile kProfiles[] = {
        {f4fix::Runtime::kOG_1_10_163, {0x561EB0, 0xE13BA0, 0x402290}, kChecks_og, std::size(kChecks_og), kSites_og, std::size(kSites_og)},
        {f4fix::Runtime::kNG_1_10_984, {0x5C59B0, 0xC5AF00, 0x4B5AF0}, kChecks_ng, std::size(kChecks_ng), kSites_ng, std::size(kSites_ng)},
        {f4fix::Runtime::kAE_1_11_191, {0x619360, 0xCE09B0, 0x509A10}, kChecks_ae191, std::size(kChecks_ae191), kSites_ae191, std::size(kSites_ae191)},
        {f4fix::Runtime::kAE_1_11_221, {0x619380, 0xCE0B40, 0x509A20}, kChecks_ae221, std::size(kChecks_ae221), kSites_ae221, std::size(kSites_ae221)},
        {f4fix::Runtime::kAE_1_11_240, {0x6196A0, 0xCE0ED0, 0x509D40}, kChecks_ae240, std::size(kChecks_ae240), kSites_ae240, std::size(kSites_ae240)},
        {f4fix::Runtime::kVR_1_2_72, {0x54C9D0, 0xE67D70, 0x3EA590}, kChecks_vr, std::size(kChecks_vr), kSites_vr, std::size(kSites_vr)},
    };
}
