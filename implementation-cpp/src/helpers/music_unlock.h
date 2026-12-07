#pragma once
#include <optional>
#include <set>
#include <utility>
#include <vector>

#include "wire.h"
#include "generated/enums_generated.h"

namespace music_unlock {

constexpr long long DEFAULT_EXTRA_GOOD_BUDGET = 10;

constexpr long long OLIVIER_STELLA_THRESHOLD = 20;

bool affects_unlocks(long long live_master_id);

std::optional<long long> extra_good_budget(long long music_master_id);

std::optional<long long> stella_unlocked_by(long long live_master_id, bool is_cleared,
                                            long long good_or_worse);

class MusicProgress {
public:
    std::optional<long long> stella_unlock;
    bool all_stella;
    long long max_cleared_olivier_level;
    std::set<long long> stella_s_ranked;

    MusicProgress(const std::vector<nlohmann::json>& lives,
                  const std::vector<nlohmann::json>& musics,
                  std::optional<long long> stella_unlock = std::nullopt);

    bool stella_released(long long music_master_id, bool is_possession, bool stored) const;
    long long olivier_status(long long music_master_id, long long stored,
                             bool stella_released) const;
};

MusicProgress load_progress(long long user_id,
                            std::optional<long long> stella_unlock = std::nullopt);

std::vector<nlohmann::json> apply_unlocks(
    long long user_id, std::optional<long long> stella_unlock = std::nullopt);

std::pair<bool, long long> granted_music_state(long long user_id, long long music_master_id);

constexpr long long DEFAULT_MUSIC_UNLOCK_TYPE = enums::MusicUnlockConditionTypes::Default;
constexpr long long DUMMY_MUSIC_ID = 9999;

const std::set<long long>& default_music_master_ids();

void ensure_default_music(std::optional<long long> user_id);

}
