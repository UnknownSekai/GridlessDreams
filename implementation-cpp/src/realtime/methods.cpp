#include "methods.h"

#include <unordered_map>
#include <vector>

namespace realtime::methods {

int32_t fnv1a32(const std::string& name) {
    uint32_t h = 2166136261u;
    for (unsigned char c : name)
        h = (uint32_t)((uint32_t)(c ^ h) * 16777619u);
    return (int32_t)h;
}

namespace {

const std::vector<const char*> MULTI_LIVE = {
    "CreatePrivateHallAsync", "JoinPrivateHallFromInviteAsync", "JoinPrivateHallWithKeyCodeAsync",
    "JoinPublicHallAsync", "OpenPrivateRoomAsync", "NotifyCircleMemberAsync", "NotifyFriendsAsync",
    "ReadyForDecideMember", "DecideMemberAsync", "SelectMusicAsync", "SelectStampAsync",
    "SelectDifficultyAsync", "FetchUsersAsync", "ReadyGameAsync", "BeforeGameCalculateAsync",
    "StartGameAsync", "ExitGameAsync", "EntryFinalResultAsync", "ContinuePlayAsync",
    "SelectGoalDifficultyForTeamChallengeAsync",
    "SelectMusicDifficultyAndPartyForTeamChallengeAsync", "SyncInGameStatusAsync",
    "OnJoin", "OnLeaveAnyOne", "OnCountDownDecideMember", "OnReadyDecideMember", "OnReadyGroup",
    "OnSelectMusic", "OnSelectStamp", "OnSelectDifficulty", "OnLotMusic", "OnGoGame",
    "OnBeforeGameCalculate", "OnPlayGame", "OnExitGameAnyOne", "OnExitAllGames", "OnSyncGameResult",
    "OnDestroy", "OnJoinedRoom", "OnLotMusicFaultStatus", "OnForceDisconnected",
    "OnSelectDifficultyAndPartyForTeamChallenge", "OnStartSessionForTeamChallenge",
    "OnExitAllGamesForTeamChallenge", "OnSyncInGameStatus",
};
const std::vector<const char*> CIRCLE = {
    "JoinAsync", "TrySendChatAsync", "GetChatsAsync", "GetReadChatAsync", "SaveReadChatAsync",
    "DeleteChatAsync", "GetActivityLogsAsync",
    "OnJoin", "OnJoinStatus", "OnReceiveChat", "OnNotifyFriendRequest", "OnNotifyMultiLiveRequest",
    "OnDeleteChat", "OnReceiveReadChat", "OnReceiveActivityLog",
};
const std::vector<const char*> COMMON = {
    "JoinAsync", "GetMultiLiveInvitationsFromFriendAsync",
    "OnJoin", "OnNotifyInviteMultiLiveFromFriend",
};

struct Tables {
    std::unordered_map<std::string, std::unordered_map<int32_t, std::string>> id2name;
    std::unordered_map<std::string, std::unordered_map<std::string, int32_t>> name2id;

    void add(const char* hub, const std::vector<const char*>& names) {
        auto& i2n = id2name[hub];
        auto& n2i = name2id[hub];
        for (const char* n : names) {
            int32_t id = fnv1a32(n);
            i2n.emplace(id, n);
            n2i.emplace(n, id);
        }
    }
    Tables() {
        add("IMultiLiveHub", MULTI_LIVE);
        add("ICircleHub", CIRCLE);
        add("ICommonHub", COMMON);
    }
};

const Tables& tables() {
    static const Tables t;
    return t;
}

}

const char* hub_for_path(const std::string& path) {
    size_t start = 0;
    while (start < path.size() && path[start] == '/') start++;
    size_t end = path.find('/', start);
    std::string first = path.substr(start, end == std::string::npos ? std::string::npos : end - start);
    const auto& i2n = tables().id2name;
    auto it = i2n.find(first);
    return it == i2n.end() ? nullptr : it->first.c_str();
}

const char* method_name(int32_t id, const char* hub) {
    if (!hub) return nullptr;
    auto hit = tables().id2name.find(hub);
    if (hit == tables().id2name.end()) return nullptr;
    auto mit = hit->second.find(id);
    return mit == hit->second.end() ? nullptr : mit->second.c_str();
}

bool method_id(const std::string& name, const char* hub, int32_t& out) {
    if (!hub) return false;
    auto hit = tables().name2id.find(hub);
    if (hit == tables().name2id.end()) return false;
    auto mit = hit->second.find(name);
    if (mit == hit->second.end()) return false;
    out = mit->second;
    return true;
}

}
