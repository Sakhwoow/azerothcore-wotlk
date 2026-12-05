/*
 * This file is part of the AzerothCore Project. See AUTHORS file for Copyright information
 *
 * This program is free software; you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the
 * Free Software Foundation; either version 2 of the License, or (at your
 * option) any later version.
 */

#ifndef _STACK_LIMIT_H
#define _STACK_LIMIT_H

#include "Define.h"
#include "ObjectGuid.h"

class Player;
class ItemTemplate;

namespace StackLimit
{
    // Load per-character stack limit tier from DB (default 20) and cache it.
    void Load(ObjectGuid::LowType guid);

    // Update cached tier (for GM/tests); DB is written by the shop, not by the core.
    void SetTier(ObjectGuid::LowType guid, uint32 tier);

    [[nodiscard]] uint32 GetTier(ObjectGuid::LowType guid);

    // Effective max stack size for the character: max(item_template.Stackable, tier).
    [[nodiscard]] uint32 GetMaxStackFor(Player const* player, ItemTemplate const* proto);
    [[nodiscard]] uint32 GetMaxStackFor(ObjectGuid::LowType guid, ItemTemplate const* proto);
}

#endif
