/*
 * This file is part of the TrinityCore Project. See AUTHORS file for Copyright information
 *
 * This program is free software; you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the
 * Free Software Foundation; either version 2 of the License, or (at your
 * option) any later version.
 *
 * This program is distributed in the hope that it will be useful, but WITHOUT
 * ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or
 * FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public License for
 * more details.
 *
 * You should have received a copy of the GNU General Public License along
 * with this program. If not, see <http://www.gnu.org/licenses/>.
 */

#include "AdminQuests.h"
#include "ObjectAccessor.h"
#include "ObjectMgr.h"
#include "Player.h"
#include "WorldSession.h"
#include <algorithm>

namespace Trinity::Admin
{
Optional<QuestHolderStatus> QuestHolderStatusOf(QuestStatus status)
{
    switch (status)
    {
        case QUEST_STATUS_INCOMPLETE:
            return QuestHolderStatus::Incomplete;
        case QUEST_STATUS_COMPLETE:
            return QuestHolderStatus::Complete;
        case QUEST_STATUS_FAILED:
            return QuestHolderStatus::Failed;
        default:
            return {};
    }
}

QuestLogProgress DescribeQuestProgress(Player const& player, Quest const& quest)
{
    QuestLogProgress progress;
    uint16 slot = player.FindQuestSlot(quest.GetQuestId());
    bool inLog = slot < MAX_QUEST_LOG_SIZE;
    if (inLog)
        progress.TimerEndsAtUnix = player.GetQuestSlotEndTime(slot);

    for (QuestObjective const& objective : quest.GetObjectives())
    {
        bool stored = objective.StorageIndex >= 0 && objective.StorageIndex < MAX_QUEST_COUNTS;
        progress.Objectives.push_back({ .ObjectiveId = objective.ID, .StorageIndex = objective.StorageIndex, .Type = objective.Type,
            .ObjectId = objective.ObjectID, .Amount = objective.Amount, .Count = inLog && stored ? player.GetQuestSlotObjectiveData(slot, objective) : 0,
            .Complete = inLog && player.IsQuestObjectiveComplete(slot, &quest, objective), .Description = objective.Description });
    }

    return progress;
}

namespace
{
QuestHolder DescribeHolder(Player const& player, Quest const& quest, QuestHolderStatus status)
{
    QuestLogProgress progress = DescribeQuestProgress(player, quest);
    return QuestHolder{ .Guid = player.GetGUID().GetCounter(), .Name = player.GetName(), .AccountId = player.GetSession()->GetAccountId(),
        .Level = player.GetLevel(), .Race = player.GetRace(), .ClassId = player.GetClass(), .MapId = player.GetMapId(), .ZoneId = player.GetZoneId(),
        .Status = status, .TimerEndsAtUnix = progress.TimerEndsAtUnix, .Objectives = std::move(progress.Objectives) };
}
}

AdminResponse HandleGetQuestHolders(AdminRequest const& request)
{
    uint32 questId = request.GetQuestHolders.QuestId;
    GetQuestHoldersResponse response{ .QuestId = questId };

    Quest const* quest = sObjectMgr->GetQuestTemplate(questId);
    if (!quest)
        return { .RequestId = request.Context.RequestId, .Result = std::move(response) };

    response.Found = true;
    response.Title = quest->GetLogTitle();
    for (auto const& [guid, player] : ObjectAccessor::GetPlayers())
    {
        if (!player->IsInWorld() || !player->GetSession())
            continue;

        if (Optional<QuestHolderStatus> status = QuestHolderStatusOf(player->GetQuestStatus(questId)))
            response.Holders.push_back(DescribeHolder(*player, *quest, *status));
    }

    std::ranges::sort(response.Holders, {}, &QuestHolder::Name);
    return { .RequestId = request.Context.RequestId, .Result = std::move(response) };
}
}
