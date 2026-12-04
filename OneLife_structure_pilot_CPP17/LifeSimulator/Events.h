#pragma once

#include "Player.h"

#include <random>
#include <string>
#include <vector>

struct Outcome {
    std::string text;
    Effect change;
};

struct Choice {
    std::string text;
    Effect guaranteed;
    Outcome favorable;
    Outcome other;
    std::string tag = "";
    int time = 0;
    std::string locked{};
    Memory record = Memory::Count;
    Pending application = Pending::None;
};

enum class Influence { Family, Health, Social, Skill };

enum class Story { Daily, AlbumStart, AlbumReturn, GrantStart, GrantReturn, Pilot };

struct Event {
    std::string title;
    int minAge;
    int maxAge;
    int weight;
    std::vector<Choice> choices;
    std::string context = "";
    bool important = false;
    Story story = Story::Daily;
    bool firstIncome = false;
    Influence influence = Influence::Skill;
};

const std::vector<Event>& eventCatalog();
// 인덱스 목록만 추첨한다. 실제 사건과 선택지 문자열은 복사하지 않는다.
std::vector<std::size_t> selectEvents(const std::vector<Event>& events, int age, std::mt19937& rng);
const Outcome& drawOutcome(const Event& event, const Choice& choice, const Player& player, std::mt19937& rng);
