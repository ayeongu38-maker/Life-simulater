#pragma once
#include "Events.h"
#include <optional>

enum class Pace { Manual, Rest, Social, Demo };

class Game {
public:
    void run();
private:
    std::optional<Player> player;
    std::mt19937 rng{std::random_device{}()};
    const std::vector<Country> countries{{"JP", "일본", "JPY", "도쿄"}, {"CA", "캐나다", "CAD", "오타와"}};
    Country randomCountry(std::mt19937& engine) const;
    bool newGame();
    void lifeMenu();
    bool playQuarter(Pace pace);
    void fastForward();
    void save() const;
    bool load();
    void runDemo() const;
    void comparePilot() const;
};
