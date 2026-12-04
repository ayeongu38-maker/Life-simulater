// 선택 사항: 게임과 별개로 빌드하는 테스트 실행 파일. README의 명령 참고.
#include "../Events.h"
#include "../SaveFile.h"
#include "../Story.h"
#include "../ConsoleUI.h"
#include <sstream>

#include <climits>
#include <fstream>
#include <iostream>
#include <set>
#include <stdexcept>

namespace fs = std::filesystem;
void check(bool ok, const char* label) {
    if (!ok) throw std::runtime_error(label);
}

void testEffects() {
    Player p;
    Effect pay;
    pay.money = -1;
    pay.happiness = 10;
    check(!p.apply(pay) && p.balance == 0 && p.happiness == 60, "insufficient balance");
    Effect extremes;
    extremes.health = INT_MIN;
    extremes.happiness = INT_MAX;
    check(p.apply(extremes) && p.health == 0 && p.happiness == 100, "clamp");
    p.balance = Rules::maxBalance;
    pay.money = LLONG_MAX;
    check(!p.apply(pay) && p.balance == Rules::maxBalance, "balance overflow");
    check(!validName("\t") && !validName("  ") && !validName("a\nb") && validName("테스트"), "name");
}

void testDraws() {
    const auto& events = eventCatalog();
    check(events.size() == 10, "original event count");
    std::mt19937 engine(12345);
    std::set<std::size_t> counts;
    for (int quarter = 0; quarter < 320; ++quarter) {
        const int age = quarter / 4;
        for (int repeat = 0; repeat < 100; ++repeat) {
            auto selected = selectEvents(events, age, engine);
            counts.insert(selected.size());
            check(selected.size() >= 3 && selected.size() <= 5, "quarter size");
            std::set<std::size_t> unique(selected.begin(), selected.end());
            check(unique.size() == selected.size(), "duplicate");
            for (auto id : selected) {
                const auto& e = events.at(id);
                check(age >= e.minAge && age <= e.maxAge, "age filter");
                check(e.choices.size() >= 2 && e.choices.size() <= 4, "choice count");
            }
        }
    }
    check(counts.size() == 3, "draw diversity");
    std::vector<Event> limited(2, events.front());
    check(selectEvents(limited, 0, engine).empty(), "fewer than 3 candidates");
    limited.push_back(events.front());
    check(selectEvents(limited, 0, engine).size() == 3, "exactly 3 candidates");
    limited[2].choices.clear();
    check(selectEvents(limited, 0, engine).empty(), "no valid choices");
}

void testSave(const fs::path& dir) {
    const auto path = dir / "sample.save";
    const std::vector<Country> countries{{"CA", "캐나다", "CAD"}};
    Player p;
    p.name = "테스트 \"A\"";
    p.country = countries.front();
    p.ageMonths = 3;
    std::mt19937 engine(42);
    check(SaveFile::write(path, p, engine), "first write");
    p.ageMonths = 6;
    engine();
    check(SaveFile::write(path, p, engine), "replace existing slot");
    Player loaded;
    std::mt19937 restored;
    check(SaveFile::read(path, countries, loaded, restored), "load");
    check(loaded.name == p.name && loaded.ageMonths == 6 && loaded.country.id == "CA" && restored == engine, "round trip");

    // 임시 파일과 같은 이름의 디렉터리를 만들어 쓰기 실패를 재현한다.
    fs::create_directory(path.string() + ".tmp");
    p.ageMonths = 9;
    check(!SaveFile::write(path, p, engine), "forced write failure");
    check(SaveFile::read(path, countries, loaded, restored) && loaded.ageMonths == 6, "old save survives");
    std::ofstream(path, std::ios::app) << "bad-tail";
    check(!SaveFile::read(path, countries, loaded, restored), "reject trailing junk");
    check(loaded.ageMonths == 6 && restored == engine, "load failure preserves data");
}

void testStories(const fs::path& dir) {
    const std::vector<Country> countries{{"JP", "일본", "JPY"}};
    std::mt19937 engine(5489);
    bool awarded = true;
    Player p;
    p.name = "주인공";
    p.country = countries.front();
    p.remember(Memory::Birth);
    auto e = StoryBook::scheduled(p, engine, awarded);
    check(e && e->story == Story::AlbumStart, "birth opportunity");
    StoryBook::afterChoice(p, *e, 0, false, e->choices[0].favorable);
    StoryBook::finishQuarter(p);
    check(p.pending == Pending::Album && p.dueMonth == 3, "album scheduled");
    const auto path = dir / "pending.save";
    check(SaveFile::write(path, p, engine), "write active chain");
    Player back;
    std::mt19937 fresh;
    check(SaveFile::read(path, countries, back, fresh), "read active chain");
    check(back.dueMonth == 3 && back.journal.size() == 2 && fresh == engine, "retain journal and RNG");
    e = StoryBook::scheduled(back, fresh, awarded);
    check(e && e->story == Story::AlbumReturn, "album followup after load");
    StoryBook::afterChoice(back, *e, 1, false, e->choices[1].favorable);
    StoryBook::finishQuarter(back);
    check(!StoryBook::scheduled(back, fresh, awarded) && back.hasMemory(Memory::AlbumKeep), "album only once");

    Player teen = back; teen.ageMonths = 213;
    e = StoryBook::scheduled(teen, engine, awarded);
    check(e && e->choices.size() == 3, "scholarship options");
    Player skip = teen;
    StoryBook::afterChoice(skip, *e, 2, false, e->choices[2].favorable);
    StoryBook::finishQuarter(skip);
    check(!StoryBook::scheduled(skip, engine, awarded) && skip.hasMemory(Memory::ScholarshipSkip), "no reply if no application");
    StoryBook::afterChoice(teen, *e, 0, false, e->choices.front().favorable);
    StoryBook::finishQuarter(teen);
    check(teen.isValid() && teen.hasMemory(Memory::Adult), "age transition and upcoming scholarship");
    bool sawYes = false, sawNo = false;
    for (unsigned seed = 0; seed < 40; ++seed) {
        std::mt19937 trial(seed);
        auto waiting = teen;
        auto reply = StoryBook::scheduled(waiting, trial, awarded);
        check(reply && reply->story == Story::GrantReturn, "reply");
        StoryBook::afterChoice(waiting, *reply, 0, awarded, reply->choices.front().favorable);
        check(waiting.hasMemory(awarded ? Memory::ScholarshipWin : Memory::ScholarshipMiss), "result logged");
        if (awarded) sawYes = true; else sawNo = true;
    }
    check(sawYes && sawNo, "both application results");
    check(stageIndex(0)==0 && stageIndex(72)==1 && stageIndex(156)==2 && stageIndex(216)==3 && stageIndex(780)==4, "portrait thresholds");
    Player a; a.health=99; Player b=a; Effect benefit; benefit.health=3; b.apply(benefit);
    std::ostringstream printed; UI::difference(printed, a, b, false);
    check(printed.str().find("99 -> 100 (+1)") != std::string::npos && printed.str().find("행복")==std::string::npos, "visible actual change only");
}

int main() {
    // 이 테스트가 직접 만든 폴더만 지운다. 이미 존재하면 중단한다.
    const fs::path dir = "life_checks_scratch";
    if (!fs::create_directory(dir)) {
        std::cerr << "life_checks_scratch already exists. Run from another directory.\n";
        return 1;
    }
    try {
        testEffects();
        testDraws();
        testSave(dir);
        testStories(dir);
        fs::remove_all(dir);
        std::cout << "PASS: effects, 32000 draws, file round trip, rollback, stories and UI\n";
        return 0;
    } catch (const std::exception& e) {
        std::cerr << "FAIL: " << e.what() << '\n';
        fs::remove_all(dir);
        return 1;
    }
}
