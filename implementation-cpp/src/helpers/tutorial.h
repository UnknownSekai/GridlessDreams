#pragma once
#include <array>

#include "generated/enums_generated.h"

namespace tutorial {

constexpr std::array<long long, 8> TUTORIAL_ORDER = {
    enums::TutorialStatus::Start,
    enums::TutorialStatus::TutorialDownLoad,
    enums::TutorialStatus::MainScenario,
    enums::TutorialStatus::TheaterMovie,
    enums::TutorialStatus::Home,
    enums::TutorialStatus::InGame,
    enums::TutorialStatus::MiniTalk,
    enums::TutorialStatus::Finish,
};

bool can_advance(long long current, long long target);

}
