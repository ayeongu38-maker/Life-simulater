#pragma once

#include <iosfwd>
#include <string>
#include <vector>

namespace Rules {
constexpr int monthsPerYear = 12;
constexpr int monthsPerQuarter = 3;
constexpr int endAgeMonths = 80 * monthsPerYear;
constexpr long long maxBalance = 1'000'000'000;  // LIFE1 저장 규칙과 동일
}

struct Country {
    std::string id;
    std::string name;
    std::string currency;
    std::string capital{};
};

struct Effect {  // 현재 값이 아니라 한 번에 적용할 변화량
    int health = 0;
    int happiness = 0;
    int social = 0;
    int family = 0;
    int skill = 0;
    long long money = 0;
};

enum class Memory { Birth, AlbumPlan, AlbumShare, AlbumKeep, ScholarshipApply, ScholarshipSkip,
                    ScholarshipWin, ScholarshipMiss, FirstPay, SchoolAge, Teen, Adult, Senior, FestivalBuild, FestivalShare, FestivalHost, FestivalSkip, Partner, Practice, Setup, EventSkip, JointGuide, TokyoAid, OttawaAid, TokyoNotice, OttawaNotice, Count };
struct Entry { int month; Memory what; };
enum class Pending { None, Album, Scholarship, TokyoEducation, OttawaTransit };
const char* memoryText(Memory what);
int stageIndex(int month);
const char* stageName(int month);
std::string ageText(int month);

class Player {
public:
    std::string name;
    Country country;
    int ageMonths = 0;
    int health = 80;
    int happiness = 60;
    int social = 50;
    int family = 50;
    int skill = 0;
    long long balance = 0;

    int householdTier = 0; // 0: 이전 저장본에 기록 없음, 1~8: 출생 당시 가구 경제 수준
    Pending pending = Pending::None;
    int dueMonth = -1;
    std::vector<Entry> journal;
    void remember(Memory what);
    bool hasMemory(Memory what) const;
    bool validStory() const;
    int ageYears() const;
    bool isFinished() const;
    bool isValid() const;
    bool canApply(const Effect& change) const;
    bool apply(const Effect& change);
    void displayStatus(std::ostream& out) const;
};

bool validName(const std::string& name);
