#include "Player.h"

#include <algorithm>
#include <ostream>
#include <array>

namespace {
bool validStat(int value) {
    return value >= 0 && value <= 100;
}

int changedStat(int value, int delta) {
    const long long sum = static_cast<long long>(value) + delta;
    return static_cast<int>(std::clamp(sum, 0LL, 100LL));
}
}

bool validName(const std::string& name) {
    if (name.size() > 60 || name.find_first_not_of(' ') == std::string::npos) {
        return false;
    }
    for (unsigned char byte : name) {
        if (byte < 32 || byte == 127) return false;
    }
    return true;
}

int Player::ageYears() const {
    return ageMonths / Rules::monthsPerYear;
}

bool Player::isFinished() const {
    return ageMonths >= Rules::endAgeMonths;
}

bool Player::isValid() const {
    return validName(name) && ageMonths >= 0 && ageMonths <= Rules::endAgeMonths
        && ageMonths % Rules::monthsPerQuarter == 0
        && validStat(health) && validStat(happiness) && validStat(social)
        && validStory() && validStat(family) && validStat(skill) && balance >= 0 && balance <= Rules::maxBalance;
}

bool Player::canApply(const Effect& change) const {
    if (balance < 0 || balance > Rules::maxBalance) return false;
    return change.money >= -balance && change.money <= Rules::maxBalance - balance;
}

bool Player::apply(const Effect& change) {
    if (!canApply(change)) return false;  // 지불할 수 없으면 능력치도 바꾸지 않는다.
    balance += change.money;
    health = changedStat(health, change.health);
    happiness = changedStat(happiness, change.happiness);
    social = changedStat(social, change.social);
    family = changedStat(family, change.family);
    skill = changedStat(skill, change.skill);
    return true;
}

