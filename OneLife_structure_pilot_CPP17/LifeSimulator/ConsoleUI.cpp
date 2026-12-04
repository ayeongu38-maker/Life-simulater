#include "ConsoleUI.h"
#include <algorithm>
#include <array>

namespace {
using Portrait = std::array<const char*, 4>;
// 고정 폭 ASCII만 사용하므로 색상이나 콘솔 제어 코드가 필요 없다.
constexpr Portrait portraits[] = {
    {"           ", "   (o.o)   ", "  /____/   ", "  `----'   "},
    {"    _      ", "   (o)     ", "   /|]     ", "   / \\     "},
    {"   /^^\\    ", "   (o)     ", "  /| |]    ", "   / \\     "},
    {"   ___     ", "   (o)     ", "   /|\\ []  ", "   / \\     "},
    {"   ___     ", "   (o-o)   ", "   /|\\_T   ", "   / \\ |   "}
};
const char* skillLabel(const Player& p) {
    return p.ageYears() < 6 ? "학습 기초" : p.ageYears() < 18 ? "학업 역량" : "생활 역량";
}
}
std::string UI::meter(int filled, int width) {
    filled = std::clamp(filled, 0, width);
    return "[" + std::string(filled, '#') + std::string(width - filled, '-') + "]";
}
void UI::birthCard(std::ostream& out, const Player& p) {
    constexpr const char* labels[]{"기록 없음", "생계 매우 빠듯", "생계 빠듯", "필수 지출 위주", "기본 생활 유지", "소폭 여유", "저축 여유", "높은 재정 여력", "매우 높은 재정 여력"};
    const int tier = p.householdTier;
    out << "\n+----------- 출신 배경 -----------+\n"
        << "  출생 국가: " << p.country.name << " (무작위 배정)\n"
        << "  출생 도시: " << p.country.capital << " (수도 고정)\n"
        << "  부모 가구 경제 수준: " << labels[(tier >= 0 && tier <= 8) ? tier : 0];
    if (tier != 0) out << " (" << tier << "/8단계)";
    out << "\n  개인 보유금과 별개인 가상 출생 설정입니다.\n"
        << "+----------------------------------+\n";
}
void Player::displayStatus(std::ostream& out) const {
    out << "\n+-------------- LIFE CARD --------------+\n"
        << "  " << name << " | " << country.name << " | " << ageText(ageMonths) << " | " << stageName(ageMonths) << '\n';
    const auto& face = portraits[stageIndex(ageMonths)];
    const std::array<const char*, 5> labels{"건강     ", "행복     ", "대인관계 ", "가족관계 ", skillLabel(*this)};
    const std::array<int, 5> values{health, happiness, social, family, skill};
    for (std::size_t i = 0; i < values.size(); ++i) {
        out << (i < face.size() ? face[i] : "           ") << "   " << labels[i] << ' '
            << UI::meter(values[i] / 10, 10) << ' ' << values[i] << '\n';
    }
    out << "  지갑: " << balance << ' ' << country.currency << "\n  생애: "
        << UI::meter(ageMonths * 20 / Rules::endAgeMonths, 20) << " " << ageYears() << "/80세\n";
    if (pending != Pending::None) out << "  도착 예정: " << (pending == Pending::Album ? "성장 앨범" : "장학금 심사 결과")
                                     << " | " << ageText(dueMonth) << '\n';
    out << "+---------------------------------------+\n";
}
void UI::difference(std::ostream& out, const Player& a, const Player& b, bool expanded) {
    bool first = true;
    auto line = [&](const char* name, long long old, long long now, const std::string& unit = "") {
        if (old == now) return;
        if (!first) out << (expanded ? "\n" : " | ");
        first = false;
        out << (expanded ? "  " : "") << name << ' ' << old << " -> " << now << " (" << (now > old ? "+" : "") << now-old << unit << ')';
    };
    line("건강", a.health, b.health); line("행복", a.happiness, b.happiness);
    line("대인관계", a.social, b.social); line("가족관계", a.family, b.family);
    line("역량", a.skill, b.skill); line("보유금", a.balance, b.balance, " " + b.country.currency);
    if (first) out << "수치 변화 없음";
    out << '\n';
}
void UI::journal(std::ostream& out, const Player& p) {
    out << "\n--- " << p.name << "의 인생 기록 ---\n";
    if (p.journal.empty()) out << "기록된 전환점이 아직 없습니다.\n";
    for (const auto& e : p.journal) out << "  " << ageText(e.month) << " | " << memoryText(e.what) << '\n';
}
void UI::closing(std::ostream& out, const Player& p) {
    out << "\n=== 인생 요약 | " << p.ageMonths / Rules::monthsPerQuarter << "분기 ===\n";
    p.displayStatus(out);
    journal(out, p);
}
