#include "Game.h"
#include "Pilot.h"
#include "Story.h"
#include "ConsoleUI.h"
#include "SaveFile.h"
#include <algorithm>
#include <filesystem>
#include <iostream>
#include <sstream>
#include <utility>

namespace {
// 별도 슬롯: 이전 버전의 저장본은 새 버전에서 저장하더라도 그대로 남는다.
constexpr char slot[] = "life_v4_save.txt";
constexpr char third[] = "life_v3_save.txt";
constexpr char prior[] = "life_v2_save.txt";
constexpr char legacy[] = "life_save.txt";

int readNumber(int maximum) {
    for (std::string line;;) {
        std::cout << "> ";
        if (!std::getline(std::cin, line)) return -1;
        std::istringstream input(line);
        int value;
        char extra;
        if ((input >> value) && !(input >> extra) && value >= 0 && value <= maximum) return value;
        std::cout << "0~" << maximum << " 중 숫자 하나를 입력하세요.\n";
    }
}
bool confirm(const char* text) {
    std::cout << text << "  1 예 / 0 아니오\n";
    return readNumber(1) == 1;
}
bool isImportant(const Event& e) {
    if (e.important || e.story != Story::Daily) return true;
    return std::any_of(e.choices.begin(), e.choices.end(), [](const Choice& c) {
        return c.guaranteed.money < 0 || c.other.change.money < 0 || c.favorable.change.money < 0;
    });
}
void showPrice(const Effect& e, const Player& p) {
    if (e.money < 0) std::cout << " [비용 " << -e.money << ' ' << p.country.currency << ']';
    if (e.health < 0) std::cout << " [건강 " << e.health << ']';
    if (e.happiness < 0) std::cout << " [행복 " << e.happiness << ']';
    if (e.skill < 0) std::cout << " [학업 준비 " << e.skill << ']';
}
std::string restriction(const Choice& c, const Player& p, int time) {
    if (!c.locked.empty()) return c.locked;
    if (c.time > time) return "남은 행동점 " + std::to_string(time) + "점 / 필요 " + std::to_string(c.time) + "점";
    if (!p.canApply(c.guaranteed)) return "재정 조건 미충족";
    return {};
}
int manualChoice(const Event& e, const Player& p, int time) {
    if (std::any_of(e.choices.begin(), e.choices.end(), [](const Choice& c) { return c.guaranteed.money < 0; })) {
        std::cout << "  내 지갑: " << p.balance << ' ' << p.country.currency << '\n';
    }
    for (std::size_t i = 0; i < e.choices.size(); ++i) {
        const auto& c = e.choices[i];
        std::cout << "  " << i + 1 << "  [" << c.tag << "] " << c.text;
        showPrice(c.guaranteed, p);
        if (c.time > 0) std::cout << " [행동점 " << c.time << ", 선택 후 " << std::max(0, time - c.time) << "]";
        const auto why = restriction(c, p, time);
        if (!why.empty()) std::cout << " [선택 불가: " << why << ']';
        std::cout << '\n';
    }
    std::cout << "  0  이번 분기 취소\n";
    while (true) {
        const int n = readNumber(static_cast<int>(e.choices.size()));
        if (n <= 0) return -1;
        const auto why = restriction(e.choices[n - 1], p, time);
        if (why.empty()) return n - 1;
        std::cout << why << " — 다른 선택을 골라 주세요.\n";
    }
}
int valueFor(const Effect& e, Pace pace) {
    if (pace == Pace::Rest) return 3 * e.health + e.happiness;
    return 2 * (e.social + e.family) + e.happiness;
}
int automaticChoice(const Event& e, const Player& p, Pace pace, std::mt19937& rng, int time) {
    std::vector<int> available;
    for (std::size_t i = 0; i < e.choices.size(); ++i) {
        if (restriction(e.choices[i], p, time).empty()) available.push_back(static_cast<int>(i));
    }
    if (available.empty()) return -1;
    if (pace == Pace::Demo) return available[std::uniform_int_distribution<std::size_t>(0, available.size()-1)(rng)];
    const auto score = [&](int i) {
        const Choice& c = e.choices[i];
        return 2 * valueFor(c.guaranteed, pace) + valueFor(c.favorable.change, pace) + valueFor(c.other.change, pace);
    };
    return *std::max_element(available.begin(), available.end(), [&](int a, int b) { return score(a) < score(b); });
}

// 이 함수는 임시 상태에만 쓴다. 호출자가 분기 성공 후 저장 대상에 반영한다.
bool advance(Player& p, Pace pace, std::mt19937& engine) {
    const auto& catalog = eventCatalog();
    const auto picked = selectEvents(catalog, p.ageYears(), engine);
    if (picked.empty() || p.isFinished()) return false;
    bool awarded = false;
    const bool pilot = Pilot::active(p);
    const auto pilotCount = pilot ? Pilot::count(p) : 0;
    Pilot::Quarter resources;
    auto special = pilot ? std::nullopt : StoryBook::scheduled(p, engine, awarded);
    if (pilot && pace != Pace::Demo) {
        std::cout << "\n[분기 계획] 행동점 4점";
        if (p.ageMonths == Pilot::cultureMonth) std::cout << " | 예고: 모의시험 준비, 행사 당일 역할";
        if (p.ageMonths == Pilot::aidMonth) std::cout << " | 예고: 모의시험 준비, 가족 일정";
        std::cout << '\n';
    }
    if (pace == Pace::Manual) {
        std::cout << "\n[" << p.name << " | " << p.country.name << " | " << ageText(p.ageMonths) << "] ";
        std::cout << "이번 분기: 사건 " << picked.size() << "개" << (p.ageYears() < 6 ? " | 보호자의 입장에서 선택" : "") << '\n';
    }
    int autoCount = 0;
    for (std::size_t i = 0; i < picked.size(); ++i) {
        const auto scene = i < pilotCount ? std::optional<Event>(Pilot::build(p, resources, i)) : std::nullopt;
        const Event& e = scene ? *scene : (i == 0 && special) ? *special : catalog[picked[i]];
        const bool ask = pace == Pace::Manual || (pace != Pace::Demo && isImportant(e));
        if (ask) {
            const bool follow = e.story == Story::AlbumReturn || e.story == Story::GrantReturn;
            std::cout << "\n--- " << ageText(p.ageMonths) << " | " << stageName(p.ageMonths) << " | "
                      << i+1 << '/' << picked.size() << ' ' << UI::meter(static_cast<int>(i+1), static_cast<int>(picked.size()))
                      << (follow ? " [지난 선택의 후속]" : isImportant(e) ? " [주요 결정]" : " [일상]") << " ---\n"
                      << e.title << '\n' << e.context << '\n';
        }
        const int index = ask ? manualChoice(e, p, resources.time) : automaticChoice(e, p, pace, engine, resources.time);
        if (index < 0) return false;
        const Choice& c = e.choices[index];
        const Player before = p;
        if (!p.apply(c.guaranteed)) return false;
        const auto& result = e.story == Story::Daily ? drawOutcome(e, c, p, engine) : c.favorable;
        if (!p.apply(result.change)) return false;
        StoryBook::afterChoice(p, e, index, awarded, result);
        if (scene) {
            resources.time -= c.time;
            if (c.record != Memory::Count) {
                p.remember(c.record);
                if (i == 0) resources.role = c.record;
            }
            if (c.application != Pending::None) {
                p.pending = c.application;
                p.dueMonth = p.ageMonths + Rules::monthsPerQuarter;
            }
            if (c.record == Memory::TokyoNotice || c.record == Memory::OttawaNotice) {
                p.pending = Pending::None;
                p.dueMonth = -1;
            }
            if (ask) std::cout << "남은 행동점: " << resources.time << "/4\n";
        }
        if (ask) {
            std::cout << "선택: " << c.text << "\n결과: " << result.text << "\n변화(진행 중): ";
            UI::difference(std::cout, before, p, false);
        } else ++autoCount;
    }
    if (pace != Pace::Demo && autoCount) std::cout << "  방침에 따라 처리한 일상: " << autoCount << "건\n";
    StoryBook::finishQuarter(p);
    return true;
}
}

Country Game::randomCountry(std::mt19937& engine) const {
    return countries[std::uniform_int_distribution<std::size_t>(0, countries.size()-1)(engine)];
}
bool Game::newGame() {
    if (player && !confirm("현재 인생을 교체할까요? 저장하지 않은 진행은 사라집니다.")) return false;
    Player next;
    for (;;) {
        std::cout << "이름 (빈 줄은 취소): ";
        if (!std::getline(std::cin, next.name) || next.name.empty()) return false;
        if (validName(next.name)) break;
        std::cout << "공백뿐인 이름이나 제어문자 없이 60바이트 이내로 입력하세요.\n";
    }
    next.country = randomCountry(rng);
    next.householdTier = std::uniform_int_distribution<int>(1, 8)(rng);
    next.remember(Memory::Birth);
    UI::birthCard(std::cout, next);
    player = next;
    std::cout << "\n출생 국가: " << next.country.name << " (무작위 배정)\n사건·금액은 가상 설정입니다.\n";
    return true;
}
bool Game::playQuarter(Pace pace) {
    Player next = *player;
    auto engine = rng;
    const std::size_t oldEntries = next.journal.size();
    if (!advance(next, pace, engine)) {
        std::cout << "이번 분기 전체 취소: 상태·인생 기록·추첨 상태는 바뀌지 않았습니다.\n";
        return false;
    }
    std::cout << "\n[분기 결산] " << ageText(player->ageMonths) << " -> " << ageText(next.ageMonths) << '\n';
    UI::difference(std::cout, *player, next, pace == Pace::Manual);
    if (stageIndex(player->ageMonths) != stageIndex(next.ageMonths)) {
        std::cout << "[성장] " << stageName(player->ageMonths) << " -> " << stageName(next.ageMonths) << '\n';
        next.displayStatus(std::cout);
    }
    for (std::size_t i = oldEntries; i < next.journal.size(); ++i) std::cout << "[기록] " << memoryText(next.journal[i].what) << '\n';
    player = std::move(next);
    rng = engine;
    if (player->isFinished()) UI::closing(std::cout, *player);
    return true;
}
void Game::fastForward() {
    std::cout << "[빠른 1년] 최대 4분기. 일상만 자동 처리하고 주요 결정·지출에는 멈춥니다.\n"
              << "1 휴식 우선   2 관계 우선   0 돌아가기\n";
    const int policy = readNumber(2);
    if (policy <= 0) return;
    for (int i = 0; i < 4 && !player->isFinished(); ++i) {
        if (!playQuarter(policy == 1 ? Pace::Rest : Pace::Social)) break;
    }
}
void Game::save() const {
    if (SaveFile::write(slot, *player, rng)) std::cout << "저장 완료: " << slot << '\n';
    else std::cout << "저장 실패. 폴더 권한을 확인하세요. 기존 슬롯은 유지합니다.\n";
}
bool Game::load() {
    Player saved;
    std::mt19937 engine;
    std::error_code ec;
    const bool hasNew = std::filesystem::exists(slot, ec);
    const char* path = slot;
    if (!hasNew && !ec) {
        const bool hasThird = std::filesystem::exists(third, ec);
        if (hasThird || ec) path = third;
        else {
            const bool hasPrior = std::filesystem::exists(prior, ec);
            path = (hasPrior || ec) ? prior : legacy;
        }
    }
    if (!SaveFile::read(path, countries, saved, engine)) {
        std::cout << "저장 파일이 없거나 손상되었습니다. 현재 인생은 유지합니다.\n";
        return false;
    }
    if (player && !confirm("현재 인생을 저장본으로 교체할까요?")) return false;
    player = saved; rng = engine;
    std::cout << "불러오기 완료: " << path << '\n';
    if (!hasNew) std::cout << "구버전에서 기록하지 않은 과거 사건은 복원하지 않습니다.\n";
    return true;
}
void Game::lifeMenu() {
    player->displayStatus(std::cout);
    while (true) {
        std::cout << "\n[내 인생] 1 다음 분기 | 2 빠른 1년 | 3 저장 | 4 카드 | 5 인생 기록 | 6 출신 배경 | 0 메인\n";
        switch (readNumber(6)) {
        case 1: if (player->isFinished()) UI::closing(std::cout, *player); else playQuarter(Pace::Manual); break;
        case 2: if (player->isFinished()) UI::closing(std::cout, *player); else fastForward(); break;
        case 3: save(); break;
        case 4: player->displayStatus(std::cout); break;
        case 5: UI::journal(std::cout, *player); break;
        case 6: UI::birthCard(std::cout, *player); break;
        default: return;
        }
    }
}
void Game::runDemo() const {
    auto engine = rng;
    Player demo;
    demo.name = "시연 캐릭터";
    demo.country = randomCountry(engine); demo.householdTier = std::uniform_int_distribution<int>(1, 8)(engine); demo.remember(Memory::Birth);
    std::cout << "\n[별도 자동 시연] 실제 인생과 저장 슬롯은 건드리지 않습니다.\n";
    demo.displayStatus(std::cout);
    while (!demo.isFinished()) {
        const int oldStage = stageIndex(demo.ageMonths);
        if (!advance(demo, Pace::Demo, engine)) { std::cout << "시연 중단: 사건 설정을 확인하세요.\n"; return; }
        if (stageIndex(demo.ageMonths) != oldStage) demo.displayStatus(std::cout);
    }
    UI::closing(std::cout, demo);
}
void Game::run() {
    while (true) {
        std::cout << "\n+------------ ONE LIFE ------------+\n"
                  << "1 새 인생   2 현재 인생   3 불러오기   4 자동 시연   5 비교 시연   0 종료\n";
        switch (readNumber(5)) {
        case 1: if (newGame()) lifeMenu(); break;
        case 2: if (player) lifeMenu(); else std::cout << "먼저 새 인생을 시작하세요.\n"; break;
        case 3: if (load()) lifeMenu(); break;
        case 4: runDemo(); break;
        case 5: comparePilot(); break;
        default: return;
        }
    }
}

void Game::comparePilot() const {
    std::cout << "[비교 전용] 실제 인생과 저장은 바뀌지 않습니다.\n"
                 "1 도쿄 문화제 | 2 오타와 행사 | 3 도쿄 가구 2 | 4 오타와 가구 2 | 5 도쿄 가구 7 | 6 오타와 가구 7 | 0 돌아가기\n";
    const int n = readNumber(6);
    if (n <= 0) return;
    Player comparison;
    comparison.name = "비교 인물";
    comparison.country = countries[(n + 1) % 2];
    comparison.householdTier = n >= 5 ? 7 : 2;
    comparison.ageMonths = n <= 2 ? Pilot::cultureMonth : Pilot::aidMonth;
    comparison.skill = 50;
    std::mt19937 engine(2026);
    UI::birthCard(std::cout, comparison);
    if (!advance(comparison, Pace::Manual, engine)) return;
    if (comparison.pending != Pending::None) advance(comparison, Pace::Manual, engine);
    UI::journal(std::cout, comparison);
}
