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

        std::string name = Clean(who, MAX_SENDER_LENGTH);
        if (gm && name.compare(0, 3, "GM ") == 0)
            name.erase(0, 3);

        std::string const body = Clean(text, MAX_TEXT_LENGTH);
        if (name.empty() || body.empty())
            return;

        // The client draws the channel and the name itself, so the source label opens the text.
        // The Keeper of Azeroth (src "keeper") is shown by name only, without a source label.
        std::string from = gm ? "GM " + name : name;
        std::string message = body;
        if (announcement)
            from = name + " (Лаунчер)";
        else if (src != "keeper")
            message = Acore::StringFormat("|cff{}[{}]|r {}", labelColor, label, body);

        // one manager for both factions with cross-faction channels, else one per faction
        ChannelMgr* done = nullptr;
        for (TeamId team : { TEAM_ALLIANCE, TEAM_HORDE })
        {
            ChannelMgr* mgr = ChannelMgr::forTeam(team);
            if (!mgr || mgr == done)
                continue;

            done = mgr;
            if (Channel* channel = mgr->GetJoinChannel(ChatBridge::WorldGeneralName(), ChatBridge::GENERAL_CHANNEL_ID))
                channel->SayAs(from, message);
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
