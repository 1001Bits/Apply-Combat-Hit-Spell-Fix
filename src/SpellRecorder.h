// Perk Apply Spells Fix: per-thread record of the spells one entry point evaluation selected.
// Separated from the hooks so it can be unit-tested.
#pragma once

#include <cstdint>

namespace perkfix
{
    inline constexpr std::uint32_t kMaxRecorded = 32;

    // Plain data, so a thread_local instance needs no constructor.
    struct Recorder
    {
        void** slot;
        std::uint32_t count;
        void* spells[kMaxRecorded];
    };

    // Appends a spell. When full, the newest spell replaces the last entry so the list still ends
    // with the spell the game applies. Returns true when an entry had to be dropped.
    inline bool Record(Recorder& a_recorder, void* a_spell) noexcept
    {
        if (a_recorder.count < kMaxRecorded)
        {
            a_recorder.spells[a_recorder.count++] = a_spell;
            return false;
        }
        a_recorder.spells[kMaxRecorded - 1] = a_spell;
        return true;
    }

    // Called after SelectSpellFunction ran for one matching perk entry. `before`/`after` are the
    // result slot's value around that call. Callers clear the slot before each evaluation, so an
    // empty slot starts a new record. Returns true when an entry had to be dropped.
    inline bool OnSpellSelected(Recorder& a_recorder, void** a_slot, void* a_before, void* a_after) noexcept
    {
        bool dropped = false;
        if (!a_before || a_recorder.slot != a_slot)
        {
            a_recorder.slot = a_slot;
            a_recorder.count = 0;
            if (a_before)
            {
                dropped |= Record(a_recorder, a_before);
            }
        }
        if (a_after && a_after != a_before)
        {
            dropped |= Record(a_recorder, a_after);
        }
        return dropped;
    }

    // Called at the apply site with the spell the game is about to apply. When the record ends with
    // that spell, copies every other recorded spell (in order, without duplicates) to a_out.
    // The record is cleared in every case. Returns the number of spells written to a_out.
    inline std::uint32_t TakeExtraSpells(Recorder& a_recorder, void* a_applied, void* (&a_out)[kMaxRecorded]) noexcept
    {
        std::uint32_t count = 0;
        if (a_applied && a_recorder.count > 1 && a_recorder.spells[a_recorder.count - 1] == a_applied)
        {
            for (std::uint32_t i = 0; i + 1 < a_recorder.count; ++i)
            {
                void* spell = a_recorder.spells[i];
                bool duplicate = spell == nullptr || spell == a_applied;
                for (std::uint32_t j = 0; j < count && !duplicate; ++j)
                {
                    duplicate = a_out[j] == spell;
                }
                if (!duplicate)
                {
                    a_out[count++] = spell;
                }
            }
        }
        a_recorder.slot = nullptr;
        a_recorder.count = 0;
        return count;
    }
} // namespace perkfix
