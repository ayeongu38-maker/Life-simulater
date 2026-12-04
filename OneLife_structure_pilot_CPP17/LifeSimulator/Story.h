#pragma once
#include "Events.h"
#include <optional>

namespace StoryBook {
// 해당 분기에 예정된 사건이 있으면, 일반 사건 하나를 대신한다.
std::optional<Event> scheduled(const Player& p, std::mt19937& engine, bool& awarded);
void afterChoice(Player& p, const Event& event, int index, bool awarded, const Outcome& result);
void finishQuarter(Player& p);
}
