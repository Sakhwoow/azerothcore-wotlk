/*
 * This file is part of the AzerothCore Project. See AUTHORS file for Copyright information
 *
 * This program is free software; you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the
 * Free Software Foundation; either version 2 of the License, or (at your
 * option) any later version.
 */

#ifndef _ITEM_QUERY_RESPONSE_H
#define _ITEM_QUERY_RESPONSE_H

class Player;
class ItemTemplate;

namespace ItemQueryResponse
{
    // Build and send SMSG_ITEM_QUERY_SINGLE_RESPONSE for one item, using the player's personal stack limit.
    void Send(Player* player, ItemTemplate const* proto);

    // Re-send item info for all items the player owns (inventory, equipped, bank) so the client
    // refreshes its cached Stackable value after a per-character limit change (e.g. shop purchase).
    void SendForInventory(Player* player);
}

#endif
