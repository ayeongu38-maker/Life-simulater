#pragma once
#include "Player.h"
#include <ostream>

namespace UI {
void birthCard(std::ostream& out, const Player& p);
std::string meter(int filled, int width);
void journal(std::ostream& out, const Player& p);
void difference(std::ostream& out, const Player& before, const Player& after, bool expanded);
void closing(std::ostream& out, const Player& p);
}
