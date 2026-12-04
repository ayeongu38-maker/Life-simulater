#pragma once
#include "Events.h"

// 도시별 사건과 공통 분기 진행을 분리한다.
namespace Pilot {
constexpr int cultureMonth = 17 * 12 + 6;
constexpr int aidMonth = cultureMonth + 3;
struct Quarter {
    int time = 4;
    Memory role = Memory::Count;
};
inline Choice choice(const char* text, int time, const char* result, Memory record = Memory::Count,
                     std::string locked = {}, Pending application = Pending::None, Effect effect = {}) {
    return {text, {}, {result, effect}, {result, effect}, "계획", time, locked, record, application};
}
inline Event event(const char* title, const char* context, std::vector<Choice> choices) {
    return {title, 17, 18, 1, choices, context, true, Story::Pilot};
}
inline bool supported(const Player& p) { return p.country.id == "JP" || p.country.id == "CA"; }
inline bool active(const Player& p) {
    return supported(p) && (p.ageMonths == cultureMonth || p.ageMonths == aidMonth ||
        p.pending == Pending::TokyoEducation || p.pending == Pending::OttawaTransit);
}
inline std::string requiresRole(const Quarter& q, Memory a, Memory b = Memory::Count) {
    return q.role == a || (b != Memory::Count && q.role == b) ? "" : "앞선 사건에서 해당 역할을 준비하거나 약속해야 합니다.";
}
inline Event build(const Player& p, const Quarter& q, std::size_t i) {
    const bool tokyo = p.country.id == "JP";
    Effect study; study.skill = 4;
    Effect social; social.social = 3;
    Effect family; family.family = 2;
    if (p.ageMonths == cultureMonth && i == 0) {
        if (tokyo) return event("학교 문화제: 전시 역할을 정한다", "공개 전시가 모의시험 준비와 같은 분기에 있다. 도쿄 학교 사례를 참고한 가상 장면.", {
            choice("전시 제작을 맡는다", 2, "제작에 시간을 썼다.", Memory::FestivalBuild),
            choice("친구와 제작을 나누고 당일 안내를 약속한다", 1, "제작 부담을 나누고 안내를 맡기로 했다.", Memory::FestivalShare),
            choice("제작 대신 당일 안내를 맡는다", 0, "당일까지 시간을 아끼는 대신 안내 약속이 생겼다.", Memory::FestivalHost),
            choice("참여가 어렵다고 미리 알린다", 0, "다른 사람이 맡을 수 있게 미리 알렸다.", Memory::FestivalSkip)});
        return event("지역 행사: 방문객 안내를 준비한다", "영어·프랑스어 안내가 있는 행사 사례를 참고한 가상 장면. 공식 안내 담당의 실제 자격과 별개다.", {
            choice("동료와 함께 보조 안내를 준비한다", 1, "서로 맡을 언어와 질문 전달 방법을 정했다.", Memory::Partner),
            choice("기본 안내 문구를 연습한다", 2, "정해진 문구를 연습했다. 공식 통역 자격이 생기지는 않는다.", Memory::Practice),
            choice("현장 설치를 돕기로 한다", 0, "설치 역할을 약속했다.", Memory::Setup),
            choice("참여가 어렵다고 미리 알린다", 0, "주최 측이 인원을 조정할 시간을 확보했다.", Memory::EventSkip)});
    }
    if (p.ageMonths == cultureMonth && i == 2) {
        if (tokyo) return event("문화제 당일: 역할을 마무리한다", "앞서 맡은 역할에 따라 할 수 있는 일이 다르다.", {
            choice("친구와 약속한 전시 안내를 한다", 1, "관람객에게 준비한 전시를 설명했다.", Memory::Count, requiresRole(q, Memory::FestivalShare, Memory::FestivalHost), Pending::None, social),
            choice("직접 만든 전시의 마무리를 돕는다", 1, "전시 제작을 마무리했다.", Memory::Count, requiresRole(q, Memory::FestivalBuild), Pending::None, social),
            choice("현장에 못 간다고 알리고 가능한 인계를 한다", 0, "남은 일을 전달하거나 기존 불참 계획을 유지했다.")});
        return event("행사 당일: 방문객이 길을 묻는다", "준비한 역할을 수행하거나, 어려우면 담당자에게 연결한다.", {
            choice("동료와 같이 보조 안내한다", 1, "동료와 협력해 담당 부스로 안내했다.", Memory::JointGuide, requiresRole(q, Memory::Partner), Pending::None, social),
            choice("연습한 문구로 안내 부스 위치를 알려준다", 1, "복잡한 질문은 정식 담당자에게 연결했다.", Memory::Count, requiresRole(q, Memory::Practice), Pending::None, social),
            choice("약속한 현장 설치를 돕는다", 1, "현장 공간을 정리했다.", Memory::Count, requiresRole(q, Memory::Setup), Pending::None, social),
            choice("담당자에게 넘기고 자신의 참여 범위를 알린다", 0, "정식 안내 담당자가 질문을 이어 받았다.")});
    }
    if (p.ageMonths == aidMonth && i == 0) {
        // 비교용 가구 프로필: 경제 단계 전체를 공식 자격으로 해석하지 않는다.
        const bool verified = p.householdTier == 2;
        const std::string reason = verified ? "" : p.householdTier == 7 ?
            (tokyo ? "7단계 비교 가구의 세액·기타 자격이 기준에 해당하지 않습니다." : "4인 가구 시범 순소득 CAD 80,000은 기준 CAD 48,986 미만을 충족하지 않습니다.") :
            "이 배경에는 공식 자격을 판정할 가구 정보가 설정되지 않았습니다.";
        const std::string guardian = p.householdTier >= 6 ? "" : "이번 분기의 보호자 교육비 직접 부담 여력이 확인되지 않았습니다.";
        return event("학업을 이어갈 비용을 마련한다", tokyo ?
            "2026년 사례: 국공립 전일제·주민세 소득할 비과세 시범 가구의 수업료 외 교육비 급부는 연 JPY 143700." :
            "2026년 사례: 오타와 거주 4인 시범 가구(2단계 순소득 CAD 40000). EquiPass 월 CAD 58.25 / 1회 CAD 1.75.", {
            choice(tokyo ? "교육비 급부금 서류를 확인해 제출한다" : "EquiPass 소득 증빙을 준비해 제출한다", 2,
                "접수했다. 다음 분기에 자격 확인 결과가 온다.", tokyo ? Memory::TokyoAid : Memory::OttawaAid, reason,
                tokyo ? Pending::TokyoEducation : Pending::OttawaTransit),
            choice("보호자에게 직접 비용 부담을 요청한다", 0, "보호자가 비용을 직접 맡는다. 개인 지갑은 바뀌지 않는다.", Memory::Count, guardian),
            choice("이번에는 비용 신청을 보류한다", 0, "남은 시간으로 무료 학습 경로를 고를 수 있다.")});
    }
    if (i == 0) {
        return event("신청 결과 통보: 자격 확인 완료", tokyo ?
            "가구 교육비에 연 JPY 143700 지원 확정. 개인 용돈이 아니다. 다음 분기 통보는 게임 일정이다." :
            "EquiPass 이용 자격 확인. 유료 이동 시 월 CAD 58.25 또는 1회 CAD 1.75. 현금 지급은 없다.", {
                choice("결과를 확인하고 지원 경로를 기록한다", 0, "같은 신청에는 한 번만 승인 기록이 남는다.", tokyo ? Memory::TokyoNotice : Memory::OttawaNotice),
                choice("결과를 확인하고 무료 학습 계획을 유지한다", 0, "승인 기록은 남되 당장 비용을 쓰지 않는다.", tokyo ? Memory::TokyoNotice : Memory::OttawaNotice)});
    }
    if (p.ageMonths > aidMonth && i == 1) {
        // 요금은 센트 기준으로 계산한다. 아직 지갑 구매를 구현하지 않는다.
        constexpr int regularCents = 410, reducedCents = 175;
        Effect learning; learning.skill = 3;
        if (tokyo) return event("승인된 교육비 지원으로 공부 계획을 세운다", "지원금은 지정 교육비에만 쓸 수 있다. 개인 보유금으로 전환하지 않는다.", {
            choice("지원 범위 안의 교재를 활용해 공부한다", 1, "지원받은 교재를 활용해 공부했다.", Memory::Count, {}, Pending::None, learning),
            choice("기존 자료를 먼저 쓰고 교재 마련을 미룬다", 0, "아직 새 교재를 쓰지 않았다.")});
        static_assert(regularCents - reducedCents == 235);
        return event("할인으로 유료 학습 이동을 계획한다", "무료 시간대가 아닌 평일 유료 이동 1회: 일반 Presto CAD 4.10 → EquiPass CAD 1.75. 편도 CAD 2.35 차이.", {
            choice("할인 경로로 대면 학습을 계획한다", 1, "할인이 적용되는 이동편으로 계획을 세웠다. 이번에는 표를 구매하지 않았다.", Memory::Count, {}, Pending::None, learning),
            choice("이동하지 않고 기존 학습 계획을 유지한다", 0, "교통비 지출 없이 학습 계획을 유지했다.")});
    }
    if (p.ageMonths == aidMonth && i == 2) return event("예고된 가족 일정", "이번 분기에 쓸 수 있는 남은 시간을 확인한다.", {
        choice("가족과 외출한다", 1, "함께 시간을 보냈다.", Memory::Count, {}, Pending::None, family),
        choice("이번에는 함께하기 어렵다고 미리 알린다", 0, "무리해서 약속하지 않고 사정을 전했다.")});
    return event("모의시험 준비", "남은 시간에 맞춰 학습 방식을 정한다. 비용 신청 여부와 학습 선택은 별개다.", {
        choice("긴 모의시험을 풀고 복습한다", 2, "실전 연습과 오답 정리를 했다.", Memory::Count, {}, Pending::None, study),
        choice(tokyo ? "무료 자료로 짧게 자습한다" : "정해진 시간에 무료 온라인 학습 모임에 참석한다", 1,
            tokyo ? "자기 일정에 맞춰 핵심 문제를 골랐다." : "다른 참가자와 풀이를 나눴다.", Memory::Count, {}, Pending::None, tokyo ? Effect{} : social),
        choice("이미 가진 자료만 확인하고 일정을 비워 둔다", 0, "다음 약속에 쓸 시간을 남겼다.")});
}
inline std::size_t count(const Player& p) { return p.ageMonths <= aidMonth ? 3 : 2; }
}
