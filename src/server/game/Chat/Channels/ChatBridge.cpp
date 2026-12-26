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

#include "ChatBridge.h"
#include "AsyncCallbackProcessor.h"
#include "Channel.h"
#include "ChannelMgr.h"
#include "DatabaseEnv.h"
#include "Player.h"
#include "QueryCallback.h"
#include "StringFormat.h"
#include "Util.h"
#include "World.h"
#include "WorldSession.h"
#include <cstdlib>
#include <sstream>

namespace
{
    constexpr uint32 POLL_INTERVAL_MS = 1000;
    constexpr auto LOGIN_JOIN_DELAY = std::chrono::seconds(5);
    constexpr std::size_t MAX_SENDER_LENGTH = 20;
    constexpr std::size_t MAX_TEXT_LENGTH = 255;

    QueryCallbackProcessor _queries;
    uint32 _pollTimeLeft = 0;
    bool _polling = false;

    bool IsBridgeEnabled()
    {
        return ChatBridge::IsWorldGeneralEnabled() && sWorld->getBoolConfig(CONFIG_CHAT_BRIDGE);
    }

    // WoW chat escapes (|c colours, |H links, |T textures) would let outside users fake item links: no '|' at all
    std::string Clean(std::string const& text, std::size_t maxLength)
    {
        std::string out;
        for (char c : text)
        {
            if (c == '|')
                c = '/';
            else if (c == '\r' || c == '\n' || c == '\t')
                c = ' ';
            out += c;
        }
        if (utf8length(out) > maxLength)
            utf8truncate(out, maxLength);

        return out;
    }

    // «Общий» can sit in a chat window of its own that shows no system messages (the player's saved chat settings). A system
    // line would land in another window for such a player, so they get a channel message instead (owner, 26.12.2026).
    bool KeepsGeneralApart(Player const* player)
    {
        std::istringstream settings(player->GetSession()->GetAccountData(PER_CHARACTER_CHAT_CACHE)->Data);
        std::string const general = ChatBridge::WorldGeneralName();
        bool inWindow = false, inMessages = false, inChannels = false;
        bool visible = false, hasGeneral = false, hasSystem = false;
        bool apart = false, together = false;

        for (std::string line; std::getline(settings, line); )
        {
            while (!line.empty() && (line.back() == '\r' || line.back() == ' '))
                line.pop_back();

            if (line.rfind("WINDOW ", 0) == 0)
            {
                inWindow = true;
                inMessages = inChannels = visible = hasGeneral = hasSystem = false;
            }
            else if (!inWindow)
                continue;
            else if (line == "SHOWN 1" || (line.rfind("DOCKED ", 0) == 0 && line != "DOCKED 0"))
                visible = true;
            else if (line == "MESSAGES")
                inMessages = true;
            else if (line == "CHANNELS")
                inChannels = true;
            else if (line == "END")
            {
                if (inMessages || inChannels)
                    inMessages = inChannels = false;
                else
                {
                    inWindow = false;
                    if (visible && hasGeneral)
                        (hasSystem ? together : apart) = true;
                }
            }
            else if (inMessages && line == "SYSTEM")
                hasSystem = true;
            else if (inChannels && (line == general || line == "General"))
                hasGeneral = true;
            else if (line.rfind("ZONECHANNELS ", 0) == 0 && (std::strtoull(line.c_str() + 13, nullptr, 10) & 1))
                hasGeneral = true;
        }

        return apart && !together;
    }

    // The line of a message that did not come from the game: "[1. Общий][ВКонтакте] GM Name: text", as on Forever. A channel
    // message cannot carry a label before the name (the client draws the name itself, in brackets), so the line is built here.
    std::string Line(char const* label, char const* labelColor, std::string const& name, bool gm, std::string const& body)
    {
        std::string line = Acore::StringFormat("|cffffc0c0[1. {}]|r|cff{}[{}]|r ", ChatBridge::WorldGeneralName(), labelColor, label);
        if (gm)
            line += "|cff5ec8ffGM " + name + ":|r |cffffc0c0" + body + "|r";
        else
            line += "|cffffc0c0" + name + ": " + body + "|r";

        return line;
    }

    void Post(std::string const& sender, std::string const& text, std::string const& src, bool gm)
    {
        // "vk:Name" and "tg:Name" come from the VKontakte and Telegram chats; src names the other sources
        std::string who = sender;
        char const* label = "Лаунчер";
        char const* labelColor = "ffd100";
        bool const announcement = who == "СЕРВЕР";
        if (who.compare(0, 3, "vk:") == 0)
        {
            who.erase(0, 3);
            label = "ВКонтакте";
            labelColor = "7ba3d6";
        }
        else if (who.compare(0, 3, "tg:") == 0)
        {
            who.erase(0, 3);
            label = "Telegram";
            labelColor = "2aabee";
        }
        else if (src == "forum")
        {
            label = "Форум";
            labelColor = "ff9f40";
        }
        else if (src == "pve")
        {
            label = "Forever PvE";
            labelColor = "8fd460";
        }
        else if (src == "hc")
        {
            label = "Forever HC";
            labelColor = "ff6b5b";
        }
        else if (src == "x1")
        {
            label = "WotLK Classic x1";
            labelColor = "ffffff";
        }
        else if (src == "x3")
        {
            label = "WotLK TBC x3";
            labelColor = "ff8fcb";
        }
        else if (src == "x5")
        {
            label = "WotLK x5";
            labelColor = "4fe3a5";
        }
        else if (src == "tst")
        {
            label = "WotLK Test";
            labelColor = "ff4040";
        }
        else if (src == "cls")
        {
            label = "Classic 1.12";
            labelColor = "8c96ff";
        }
        else if (src == "leg")
        {
            label = "Legion";
            labelColor = "ffe14d";
        }

        std::string name = Clean(who, MAX_SENDER_LENGTH);
        if (gm && name.compare(0, 3, "GM ") == 0)
            name.erase(0, 3);

        std::string const body = Clean(text, MAX_TEXT_LENGTH);
        if (name.empty() || body.empty())
            return;

        // The Keeper of Azeroth (src "keeper") is shown by name only, without a source label.
        // from and message are the channel variant of the same line, for those who keep General in a window of its own.
        // The client draws the sender itself, in brackets, so the source takes the sender's place and the nick opens the
        // text: "[1. Общий] [ВКонтакте]: GM Name: text" (owner, 26.12.2026: the source first, then the nick).
        // The source keeps its colour here too (owner, 26.12.2026): the client prints the sender name as it comes.
        std::string from = gm ? "GM " + name : name;
        std::string message = body;
        std::string line;
        if (announcement)
            from = name + " (Лаунчер)";
        else if (src == "keeper")
        {
            line = Acore::StringFormat("|cffffc0c0[1. {}]|r|cff5ec8ff[{}]|r|cffffc0c0: {}|r", ChatBridge::WorldGeneralName(), name, body);
            from = Acore::StringFormat("|cff5ec8ff{}|r", from);
        }
        else
        {
            line = Line(label, labelColor, name, gm, body);
            from = Acore::StringFormat("|cff{}{}|r", labelColor, label);
            message = gm ? Acore::StringFormat("|cff5ec8ffGM {}:|r {}", name, body)
                         : Acore::StringFormat("{}: {}", name, body);
        }

        // one manager for both factions with cross-faction channels, else one per faction
        ChannelMgr* done = nullptr;
        for (TeamId team : { TEAM_ALLIANCE, TEAM_HORDE })
        {
            ChannelMgr* mgr = ChannelMgr::forTeam(team);
            if (!mgr || mgr == done)
                continue;

            done = mgr;
            if (Channel* channel = mgr->GetJoinChannel(ChatBridge::WorldGeneralName(), ChatBridge::GENERAL_CHANNEL_ID))
            {
                if (line.empty())
                    channel->SayAs(from, message);
                else
                {
                    channel->SystemLine(line, [](Player const* listener) { return KeepsGeneralApart(listener); });
                    channel->SayAs(from, message, [](Player const* listener) { return !KeepsGeneralApart(listener); });
                }
            }
        }
    }
}

bool ChatBridge::IsWorldGeneralEnabled()
{
    return sWorld->getBoolConfig(CONFIG_CHAT_WORLD_GENERAL);
}

std::string ChatBridge::WorldGeneralName()
{
    return std::string(sWorld->getStringConfig(CONFIG_CHAT_WORLD_GENERAL_NAME));
}

bool ChatBridge::IsWorldGeneralName(std::string const& name)
{
    std::wstring left;
    std::wstring right;
    if (!Utf8toWStr(name, left) || !Utf8toWStr(WorldGeneralName(), right))
        return false;

    wstrToLower(left);
    wstrToLower(right);
    return left == right;
}

void ChatBridge::JoinWorldGeneralOnLogin(Player* player)
{
    if (!IsWorldGeneralEnabled() || player->GetSession()->IsSocketClosed())
        return;

    // The client asks for General by itself while it loads, unless it left the channel once. The delay lets it go first.
    // The event belongs to the player and dies with it.
    player->m_Events.AddEventAtOffset([player]()
    {
        if (ChannelMgr* mgr = ChannelMgr::forTeam(player->GetTeamId()))
            if (Channel* channel = mgr->GetJoinChannel(WorldGeneralName(), GENERAL_CHANNEL_ID))
                channel->JoinChannel(player, "");
    }, LOGIN_JOIN_DELAY);
}

void ChatBridge::QueueGameMessage(Player const* player, std::string const& text)
{
    if (!IsBridgeEnabled())
        return;

    CharacterDatabasePreparedStatement* stmt = CharacterDatabase.GetPreparedStatement(CHAR_INS_CHAT_BRIDGE_OUT);
    stmt->SetData(0, player->GetGUID().GetCounter());
    stmt->SetData(1, player->GetSession()->GetAccountId());
    stmt->SetData(2, player->GetName());
    stmt->SetData(3, player->getRace(true));
    stmt->SetData(4, player->getClass());
    stmt->SetData(5, uint8(player->GetTeamId(true)));
    stmt->SetData(6, uint8(player->GetLevel()));
    stmt->SetData(7, text);
    CharacterDatabase.Execute(stmt);
}

void ChatBridge::Update(uint32 diff)
{
    if (!IsBridgeEnabled())
        return;

    _queries.ProcessReadyCallbacks();

    if (_pollTimeLeft > diff)
    {
        _pollTimeLeft -= diff;
        return;
    }

    _pollTimeLeft = POLL_INTERVAL_MS;

    if (_polling)
        return;

    _polling = true;

    _queries.AddCallback(CharacterDatabase.AsyncQuery(CharacterDatabase.GetPreparedStatement(CHAR_SEL_CHAT_BRIDGE_IN))
        .WithPreparedCallback([](PreparedQueryResult result)
    {
        _polling = false;
        if (!result)
            return;

        uint64 lastId = 0;
        do
        {
            Field* fields = result->Fetch();
            lastId = fields[0].Get<uint64>();
            Post(fields[1].Get<std::string>(), fields[2].Get<std::string>(), fields[3].Get<std::string>(),
                fields[4].Get<uint8>() != 0);
        } while (result->NextRow());

        // the rows are gone as soon as they are posted
        CharacterDatabasePreparedStatement* stmt = CharacterDatabase.GetPreparedStatement(CHAR_DEL_CHAT_BRIDGE_IN);
        stmt->SetData(0, lastId);
        CharacterDatabase.Execute(stmt);
    }));
}
