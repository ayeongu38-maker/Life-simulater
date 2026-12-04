#include "Events.h"

#include <algorithm>
#include <initializer_list>
#include <utility>

namespace {
// 이벤트 작성용 표기: {Family, 3}은 가족 관계 +3. 필드 순서를 외울 필요가 없다.
enum Attribute { Health, Happiness, Social, Family, Skill, Money };
using Delta = std::pair<Attribute, int>;

Effect changes(std::initializer_list<Delta> deltas) {
    Effect result;
    for (const auto& delta : deltas) {
        switch (delta.first) {
        case Health:    result.health = delta.second; break;
        case Happiness: result.happiness = delta.second; break;
        case Social:    result.social = delta.second; break;
        case Family:    result.family = delta.second; break;
        case Skill:     result.skill = delta.second; break;
        case Money:     result.money = delta.second; break;
        }
    }
    return result;
}
}

const std::vector<Event>& eventCatalog() {
    // 사건: 제목, 최소 나이, 최대 나이, 추첨 가중치, 선택지 목록
    // 선택지: 설명, 확정 변화, 유리한 결과, 그 밖의 결과
    static const std::vector<Event> catalog = {
        {"가족이 함께 보낼 시간이 생겼다", 0, 80, 5, {
            {"함께 시간을 보낸다", {},
             {"대화가 잘 풀렸다", changes({{Happiness, 2}, {Family, 3}})},
             {"기대만큼 이야기를 나누지 못했다", changes({{Family, 1}})}, "가족"},
            {"각자 쉴 시간을 갖는다", {},
             {"충분히 쉬었다", changes({{Health, 2}, {Happiness, 1}})},
             {"잠깐 휴식을 취했다", changes({{Health, 1}})}, "휴식"},
        }, "오늘 저녁은 가족 모두의 일정이 비었다.", false, Story::Daily, false, Influence::Family},
        {"생활 리듬이 흐트러졌다", 0, 80, 4, {
            {"일과를 조금씩 조정한다", {},
             {"규칙적인 생활에 적응했다", changes({{Health, 3}, {Happiness, 1}})},
             {"적응에 시간이 더 필요하다", changes({{Happiness, -1}})}, "조정"},
            {"당장은 기존 일과를 유지한다", {},
             {"익숙한 일과가 안정감을 줬다", changes({{Happiness, 1}})},
             {"피로가 조금 쌓였다", changes({{Health, -1}})}, "유지"},
        }, "최근 며칠 늦게 잠들어 아침이 분주해졌다.", false, Story::Daily, false, Influence::Health},
        {"가까운 사람들과 모임이 있다", 0, 80, 4, {
            {"잠깐 참여한다", {},
             {"가까워질 계기가 생겼다", changes({{Happiness, 1}, {Social, 3}})},
             {"낯을 가려 대화가 많지 않았다", changes({{Social, 1}})}, "교류"},
            {"이번에는 쉰다", {},
             {"휴식을 취했다", changes({{Health, 2}})},
             {"만남이 조금 아쉬웠다", changes({{Health, 1}, {Happiness, -1}})}, "휴식"},
        }, "가까운 이웃들이 주말에 안부를 나누자고 한다.", false, Story::Daily, false, Influence::Social},
        {"동네에서 무료 활동이 열린다", 0, 80, 3, {
            {"활동에 참여한다", {},
             {"새로운 경험을 했다", changes({{Happiness, 2}, {Social, 2}, {Skill, 1}})},
             {"활동이 잘 맞지 않았다", changes({{Happiness, -1}})}, "탐색"},
            {"집에서 익숙한 활동을 한다", {},
             {"마음이 편해졌다", changes({{Happiness, 2}})},
             {"평범하게 보냈다", {}}, "익숙함"},
        }, "동네 게시판에 처음 보는 활동의 안내문이 붙었다.", false, Story::Daily, false, Influence::Social},
        {"조용히 쉴 수 있는 여유가 생겼다", 0, 80, 2, {
            {"가벼운 야외 활동을 한다", {},
             {"기분이 한결 나아졌다", changes({{Health, 2}, {Happiness, 2}})},
             {"날씨 때문에 오래 머물지 못했다", changes({{Health, 1}})}, "활동"},
            {"집에서 쉰다", {},
             {"피로가 줄었다", changes({{Health, 2}})},
             {"변화가 크지 않았다", {}}, "휴식"},
        }, "오후 일정이 비었다. 밖으로 나갈까, 집에서 쉴까?", false, Story::Daily, false, Influence::Health},
        {"아기가 쉽게 잠들지 못한다", 0, 5, 8, {
            {"보호자가 잠자리 일과를 조정한다", {},
             {"수면이 안정됐다", changes({{Health, 3}, {Happiness, 2}})},
             {"당장은 큰 변화가 없었다", changes({{Happiness, -1}})}, "새 일과"},
            {"보호자가 익숙한 방식으로 달랜다", {},
             {"아기가 곧 진정됐다", changes({{Happiness, 2}, {Family, 1}})},
             {"진정되기까지 시간이 걸렸다", changes({{Health, -1}})}, "익숙함"},
        }, "밤이 깊었는데 잠자리가 낯선지 아이가 뒤척인다.", false, Story::Daily, false, Influence::Health},
        {"학교 과제와 친구 모임이 겹쳤다", 6, 17, 8, {
            {"과제를 먼저 준비한다", changes({{Happiness, -1}}),
             {"준비한 내용을 잘 정리했다", changes({{Skill, 4}})},
             {"어려운 부분이 남았다", changes({{Skill, 1}})}, "학업"},
            {"친구와 시간을 보내고 나중에 준비한다", changes({{Skill, -1}}),
             {"친구와 더 가까워졌다", changes({{Happiness, 2}, {Social, 3}})},
             {"과제 준비 시간이 부족했다", changes({{Happiness, -1}, {Social, 1}, {Skill, -1}})}, "관계"},
        }, "제출일은 내일이고 친구들과 만날 수 있는 시간도 오늘뿐이다.", true, Story::Daily, false, Influence::Skill},
        {"단기 일자리 제안이 들어왔다", 18, 64, 7, {
            {"지원한다", changes({{Health, -1}}),
             {"일을 맡아 수입과 경험을 얻었다", changes({{Happiness, 1}, {Skill, 2}, {Money, 20}})},
             {"근무 시간이 맞지 않아 성사되지 않았다", changes({{Happiness, -1}})}, "수입"},
            {"기존 일정에 집중한다", {},
             {"무리하지 않고 일정을 마쳤다", changes({{Health, 2}, {Happiness, 1}})},
             {"기회를 놓친 점이 아쉬웠다", changes({{Happiness, -1}})}, "시간"},
        }, "며칠만 일할 사람을 찾고 있다. 기존 일정과 조율이 필요하다.", true, Story::Daily, true, Influence::Skill},
        {"가족이 주말에 함께 보내자고 제안했다", 18, 64, 4, {
            {"무료 산책을 제안한다", {},
             {"가족과 대화를 나눴다", changes({{Health, 1}, {Happiness, 1}, {Family, 3}})},
             {"날씨 문제로 짧게 만났다", changes({{Family, 1}})}, "산책"},
            {"개인 돈으로 식사 자리를 마련한다", changes({{Money, -10}}),
             {"가족과 즐거운 시간을 보냈다", changes({{Happiness, 3}, {Family, 4}})},
             {"일부 가족이 참석하지 못했다", changes({{Happiness, 1}, {Family, 1}})}, "식사"},
        }, "가족과 함께할 시간이 생겼다. 지출 없이 만나는 방법도 있다.", true, Story::Daily, false, Influence::Family},
        {"비어 있는 오후를 어떻게 보낼까", 65, 80, 8, {
            {"동네 모임에 참여한다", {},
             {"나눌 이야기가 많은 사람을 만났다", changes({{Happiness, 2}, {Social, 4}})},
             {"낯설지만 인사를 나눴다", changes({{Social, 1}})}, "교류"},
            {"익숙한 취미에 시간을 쓴다", {},
             {"좋아하는 일에 집중했다", changes({{Health, 1}, {Happiness, 3}})},
             {"평소처럼 조용히 보냈다", changes({{Happiness, 1}})}, "취미"},
        }, "한동안 비어 있던 주간 일정에 무엇을 넣을까?", false, Story::Daily, false, Influence::Social},
    };
    return catalog;
}

std::vector<std::size_t> selectEvents(const std::vector<Event>& events, int age, std::mt19937& rng) {
    std::vector<std::size_t> candidates;
    candidates.reserve(events.size());
    for (std::size_t i = 0; i < events.size(); ++i) {
        const Event& event = events[i];
        if (age >= event.minAge && age <= event.maxAge && event.weight > 0
            && event.choices.size() >= 2 && event.choices.size() <= 4) {
            candidates.push_back(i);
        }
    }

    if (candidates.size() < 3) return {};  // 콘텐츠 부족: 분기를 소비하지 않는다.
    const int maximum = static_cast<int>(std::min<std::size_t>(5, candidates.size()));
    const int count = std::uniform_int_distribution<int>(3, maximum)(rng);
    std::vector<std::size_t> selected;
    selected.reserve(static_cast<std::size_t>(count));

    long long totalWeight = 0;
    for (auto index : candidates) totalWeight += events[index].weight;
    for (int n = 0; n < count; ++n) {
        long long ticket = std::uniform_int_distribution<long long>(1, totalWeight)(rng);
        for (auto& index : candidates) {
            const int weight = events[index].weight;
            ticket -= weight;
            if (ticket > 0) continue;
            selected.push_back(index);
            totalWeight -= weight;
            // 후보 순서는 중요하지 않다. 뒤 원소로 메우면 뒤의 모든 원소를 밀 필요가 없다.
            index = candidates.back();
            candidates.pop_back();
            break;
        }
    }
    return selected;
}

const Outcome& drawOutcome(const Event& event, const Choice& choice, const Player& player, std::mt19937& rng) {
    int readiness = player.skill;
    switch (event.influence) {
    case Influence::Family: readiness = player.family; break;
    case Influence::Health: readiness = player.health; break;
    case Influence::Social: readiness = player.social; break;
    case Influence::Skill: break;
    }
    // 사건에 관련된 상태만 확률을 완만하게 보정한다. 높은 값도 성공을 보장하지 않는다.
    const int chance = std::clamp(60 + (readiness - 50) / 4, 0, 100);
    const int roll = std::uniform_int_distribution<int>(1, 100)(rng);
    return roll <= chance ? choice.favorable : choice.other;
}
