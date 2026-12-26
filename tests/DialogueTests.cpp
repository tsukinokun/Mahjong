//-------------------------------------------------------------
//! @file    DialogueTests.cpp
//! @brief   セリフの一覧と、話す人の選び方のテスト
//-------------------------------------------------------------
#include "AI/CpuPlayer.hpp"
#include "Character/Dialogue.hpp"
#include "TestHelpers.hpp"

#include <Tsukino/Core/Testing/UnitTest.hpp>

#include <algorithm>
#include <sstream>

using namespace Mahjong;
using namespace Mahjong::Character;
using namespace TestHelpers;

namespace {
    int CountChars(const std::string& text) {
        return static_cast<int>(std::count_if(text.begin(), text.end(), [](char c) { return (static_cast<unsigned char>(c) & 0xC0) != 0x80; }));
    }

    std::vector<CharacterInfo> Cast() {
        const auto& all = AllCharacters();
        return {all[3], all[0], all[1], all[2]};
    }
}    // namespace

TEST(Character_OrderMatchesCpuProfiles) {
    const auto profiles = AI::DefaultProfiles();
    CHECK(profiles.size() == AllCharacters().size());
    for(std::size_t i = 0; i < std::min(profiles.size(), AllCharacters().size()); ++i) {
        CHECK(profiles[i].name == AllCharacters()[i].name);
    }
}

TEST(Character_EveryCueHasLinesThatFit) {
    for(const CharacterInfo& c : AllCharacters()) {
        CHECK(!c.id.empty() && !c.kind.empty() && !c.likes.empty() && !c.personality.empty());
        for(int cue = 0; cue < static_cast<int>(Cue::Count); ++cue) {
            const auto found = c.lines.find(static_cast<Cue>(cue));
            CHECK(found != c.lines.end());
            if(found == c.lines.end()) {
                continue;
            }
            CHECK(found->second.size() >= 2);    // 続けて同じセリフにならない数
            for(const std::string& line : found->second) {
                std::istringstream stream(line);
                std::string        row;
                int                rows = 0;
                while(std::getline(stream, row)) {
                    ++rows;
                    CHECK(!row.empty() && CountChars(row) <= 12);
                }
                CHECK(rows >= 1 && rows <= 2);
            }
        }
    }
}

TEST(Dialogue_DealtInDoesNotRepeat) {
    Round    round(RuleConfig{}, MakeSetup(StackWall(kTwoWaiting, "9p3z6m")));
    Dialogue dialogue;
    dialogue.SetCast(Cast(), -1, 5);
    Event win;
    win.type     = EventType::Win;
    win.seat     = 0;
    win.fromSeat = 2;
    std::string last;
    for(int i = 0; i < 30; ++i) {
        const auto speeches = dialogue.OnEvent(win, round);
        CHECK(speeches.size() == 1 && speeches[0].seat == 2);
        if(speeches.size() != 1) {
            return;
        }
        CHECK(!speeches[0].text.empty() && speeches[0].text != last);
        last = speeches[0].text;
    }
}

TEST(Dialogue_HumanSeatNeverMutters) {
    Round    round(RuleConfig{}, MakeSetup(StackWall(kTwoWaiting, "9p3z6m")));
    Dialogue dialogue;
    dialogue.SetCast(Cast(), 0, 9);
    int spoken = 0;
    for(int i = 0; i < 2000; ++i) {
        Event e;
        e.type = EventType::Discard;
        e.seat = i % 4;
        for(const Speech& s : dialogue.OnEvent(e, round)) {
            CHECK(s.seat == e.seat && s.seat != 0);
            ++spoken;
        }
    }
    CHECK(spoken > 0);
}

TEST(Dialogue_RiichiSpeakersAreDistinct) {
    Round    round(RuleConfig{}, MakeSetup(StackWall(kTwoWaiting, "9p3z6m")));
    Dialogue dialogue;
    dialogue.SetCast(Cast(), 0, 4);
    for(int i = 0; i < 200; ++i) {
        Event e;
        e.type              = EventType::Discard;
        e.seat              = i % 4;
        e.riichi            = true;
        const auto speeches = dialogue.OnEvent(e, round);
        CHECK(!speeches.empty() && speeches[0].seat == e.seat);
        CHECK(speeches.size() < 2 || speeches[1].seat != e.seat);
    }
}
