#include "Story.h"
#include <algorithm>
#include <array>

namespace {
constexpr int grantMonth = 17 * 12 + 9;
constexpr int three = Rules::monthsPerQuarter;
const std::array<const char*, static_cast<int>(Memory::Count)> memories{{
    "새로운 인생이 시작됐다.", "가족이 성장 앨범의 첫 장을 준비했다.",
    "완성한 앨범을 가까운 이들과 나눴다.", "첫 계절의 기록을 가족끼리 간직했다.",
    "지역 학습 장학금에 지원했다.", "이번에는 장학금 대신 다른 학습 계획을 택했다.",
    "장학금에 선정되어 학습 지원을 받았다.", "장학금에는 선정되지 않았지만 다음 계획을 세웠다.",
    "첫 단기 일자리에서 내 힘으로 수입을 얻었다.", "학령기에 접어들었다.",
    "청소년기에 접어들었다.", "성인기를 맞았다.", "노년기에 들어섰다.",
    "문화제에서 전시 제작을 맡았다.", "문화제 제작을 나누고 안내를 약속했다.", "제작 대신 문화제 당일 안내를 택했다.", "문화제 참여가 어렵다고 미리 알렸다.",
    "지역 행사에서 안내를 돕기로 동료와 약속했다.", "행사 안내 문구를 연습했다.", "지역 행사에서 설치를 맡았다.", "지역 행사 참여가 어렵다고 미리 알렸다.", "동료와 함께 방문객 안내를 도왔다.",
    "도쿄 고교 교육비 급부금을 신청했다.", "오타와 EquiPass를 신청했다.", "교육비 급부금 승인 통보를 받았다.", "EquiPass 승인 통보를 받았다."
}};

Choice fixed(const char* text, const char* tag, const char* detail, Effect effect = {}) {
    return {text, {}, {detail, effect}, {detail, effect}, tag};
}
Effect benefit(int happiness, int family, int skill) {
    Effect effect;
    effect.happiness = happiness;
    effect.family = family;
    effect.skill = skill;
    return effect;
}
}

const char* memoryText(Memory what) { return memories.at(static_cast<std::size_t>(what)); }
int stageIndex(int month) {
    if (month < 6 * 12) return 0;
    if (month < 13 * 12) return 1;
    if (month < 18 * 12) return 2;
    if (month < 65 * 12) return 3;
    return 4;
}
const char* stageName(int month) {
    static constexpr const char* stages[] = {"영유아기", "학령기", "청소년기", "성인기", "노년기"};
    return stages[stageIndex(month)];
}
std::string ageText(int month) {
    return std::to_string(month / 12) + "세 " + std::to_string(month % 12) + "개월";
}
bool Player::hasMemory(Memory what) const {
    return std::any_of(journal.begin(), journal.end(), [what](const Entry& e) { return e.what == what; });
}
void Player::remember(Memory what) {
    if (!hasMemory(what)) journal.push_back({ageMonths, what});
}
bool Player::validStory() const {
    std::array<bool, static_cast<int>(Memory::Count)> seen{};
    int last = -1;
    for (const auto& e : journal) {
        const int id = static_cast<int>(e.what);
        if (id < 0 || id >= static_cast<int>(seen.size()) || seen[id] || e.month < 0
            || e.month > ageMonths || e.month < last || e.month % three != 0) return false;
        seen[id] = true;
        last = e.month;
    }
    if (pending == Pending::None) return dueMonth == -1;
    if (dueMonth != ageMonths) return false; // 저장은 분기 사이에서만 가능
    if (pending == Pending::Album) return dueMonth == three && hasMemory(Memory::AlbumPlan);
    if (pending == Pending::TokyoEducation || pending == Pending::OttawaTransit)
        return dueMonth == grantMonth + three && ((pending == Pending::TokyoEducation && country.id == "JP" && hasMemory(Memory::TokyoAid) && !hasMemory(Memory::TokyoNotice)) || (pending == Pending::OttawaTransit && country.id == "CA" && hasMemory(Memory::OttawaAid) && !hasMemory(Memory::OttawaNotice)));
    return pending == Pending::Scholarship && dueMonth == grantMonth + three && hasMemory(Memory::ScholarshipApply);
}

std::optional<Event> StoryBook::scheduled(const Player& p, std::mt19937& engine, bool& awarded) {
    awarded = false;
    if (p.pending == Pending::Album && p.ageMonths == p.dueMonth) {
        return Event{"첫 계절의 사진이 모였다", 0, 0, 1, {
            fixed("가까운 이들에게 보여 준다", "교류", "안부 인사가 오가며 멀리 있던 가족도 첫 계절을 함께했다.", benefit(1, 2, 0)),
            fixed("가족끼리 짧은 글을 덧붙인다", "기록", "사진 옆에 그날의 이야기가 남았다.", benefit(2, 1, 0))},
            "지난 분기에 성장 앨범을 시작해서, 이제 첫 장을 완성할 수 있다.", true, Story::AlbumReturn};
    }
    if (p.pending == Pending::Scholarship && p.ageMonths == p.dueMonth) {
        // 개인 역량이 확률에 영향을 주지만 선정 여부를 확정하지는 않는다.
        awarded = std::uniform_int_distribution<int>(1, 100)(engine) <= 35 + p.skill / 3;
        if (awarded) return Event{"장학금 심사 결과: 선정", 18, 18, 1, {
            fixed("학습 자료 지원을 받는다", "학습", "필요했던 자료를 구해 다음 공부를 준비했다.", benefit(1, 0, 4)),
            fixed("멘토링 지원을 받는다", "진로", "멘토와 다음 학기의 계획을 함께 적었다.", benefit(2, 0, 2))},
            "지난 분기에 낸 신청서의 답장이 왔다. 지원은 현금이 아니라 학습 기회로 제공된다.", true, Story::GrantReturn};
        return Event{"장학금 심사 결과: 미선정", 18, 18, 1, {
            fixed("다른 무료 학습 기회를 찾는다", "대안", "무료 수업 목록에서 가능한 시간을 찾았다.", benefit(0, 0, 2)),
            fixed("잠시 쉬고 가족과 다음 계획을 의논한다", "회복", "결과를 혼자 감당하지 않고 나눴다.", benefit(1, 2, 0))},
            "지난 분기 신청에 답장이 왔다. 자리가 한정돼 모두가 지원받을 수는 없었다.", true, Story::GrantReturn};
    }
    if (p.ageMonths == 0) return Event{"첫 계절을 어떻게 남길까?", 0, 0, 1, {
        fixed("보호자가 성장 앨범을 시작한다", "기록", "첫 사진을 골랐다. 다음 분기에 앨범이 이어진다.", benefit(0, 1, 0)),
        fixed("형식에 얽매이지 않고 함께 쉰다", "휴식", "기록하는 대신 함께 쉬는 시간을 보냈다.", benefit(2, 0, 0))},
        "보호자가 아기와 보낸 첫날들을 돌아보고 있다.", true, Story::AlbumStart};
    if (p.ageMonths == grantMonth) return Event{"장학금 신청 마감이 다가온다", 17, 17, 1, {
        fixed("신청서를 준비해 제출한다", "지원", "신청서를 접수했다. 다음 분기에 결과가 온다.", benefit(-1, 0, 1)),
        fixed("기존 학습 계획에 집중한다", "집중", "이번에는 준비하던 공부를 이어 갔다.", benefit(1, 0, 1)),
        fixed("무료 학습 모임을 알아본다", "대안", "이웃과 함께 공부할 다른 길을 찾았다.", benefit(1, 0, 0))},
        "지원서를 쓰려면 이번 주의 여유를 내야 한다. 지원한다고 선정이 보장되지는 않는다.", true, Story::GrantStart};
    return std::nullopt;
}

void StoryBook::afterChoice(Player& p, const Event& e, int index, bool awarded, const Outcome& result) {
    switch (e.story) {
    case Story::AlbumStart:
        if (index == 0) { p.remember(Memory::AlbumPlan); p.pending = Pending::Album; p.dueMonth = p.ageMonths + three; }
        break;
    case Story::GrantStart:
        if (index == 0) { p.remember(Memory::ScholarshipApply); p.pending = Pending::Scholarship; p.dueMonth = p.ageMonths + three; }
        else p.remember(Memory::ScholarshipSkip);
        break;
    case Story::AlbumReturn:
        p.remember(index == 0 ? Memory::AlbumShare : Memory::AlbumKeep);
        p.pending = Pending::None; p.dueMonth = -1;
        break;
    case Story::GrantReturn:
        p.remember(awarded ? Memory::ScholarshipWin : Memory::ScholarshipMiss);
        p.pending = Pending::None; p.dueMonth = -1;
        break;
    case Story::Pilot: break;
    case Story::Daily:
        if (e.firstIncome && result.change.money > 0) p.remember(Memory::FirstPay);
        break;
    }
}
void StoryBook::finishQuarter(Player& p) {
    p.ageMonths += three;
    if (p.ageMonths == 6 * 12) p.remember(Memory::SchoolAge);
    if (p.ageMonths == 13 * 12) p.remember(Memory::Teen);
    if (p.ageMonths == 18 * 12) p.remember(Memory::Adult);
    if (p.ageMonths == 65 * 12) p.remember(Memory::Senior);
}
