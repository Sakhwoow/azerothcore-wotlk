/*
 * This file is part of the AzerothCore Project. See AUTHORS file for Copyright information
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful, but WITHOUT
 * ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or
 * FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public License for
 * more details.
 *
 * You should have received a copy of the GNU General Public License along
 * with this program. If not, see <http://www.gnu.org/licenses/>.
 */

#ifndef AZEROTH_CHAT_BRIDGE_H
#define AZEROTH_CHAT_BRIDGE_H

#include "Define.h"
#include <string>

class Player;

/*
 * One General channel for the whole world and its bridge to the outside chats.
 *
 * Chat.WorldGeneral.Enable: General (ChatChannels id 1) is a single channel for all zones, without headless sessions.
 * Chat.Bridge.Enable: what real players say there is written to characters.chat_bridge_out, and the rows the chat
 * service puts into characters.chat_bridge_in are posted to it.
 */
namespace ChatBridge
{
    constexpr uint32 GENERAL_CHANNEL_ID = 1;

    AC_GAME_API bool IsWorldGeneralEnabled();
    AC_GAME_API std::string WorldGeneralName();
    AC_GAME_API bool IsWorldGeneralName(std::string const& name);

    // puts a player who has just logged in into the world-wide General, whatever the client asks for itself
    AC_GAME_API void JoinWorldGeneralOnLogin(Player* player);

    // a line a real player said in the world-wide General
    AC_GAME_API void QueueGameMessage(Player const* player, std::string const& text);

    AC_GAME_API void Update(uint32 diff);
}

#endif
