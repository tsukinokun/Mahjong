//-------------------------------------------------------------
//! @file    StoryTests.cpp
//! @brief   仲良し度とおはなしのテスト
//-------------------------------------------------------------
#include "Character/Characters.hpp"
#include "Character/Story.hpp"
#include "Game/Friendship.hpp"

#include <Tsukino/Core/Testing/UnitTest.hpp>

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <sstream>

using namespace Mahjong;
using namespace Mahjong::Game;

namespace {
    std::string BookPath() { return (std::filesystem::temp_directory_path() / "MahjongFriendshipTest" / "Friendship.ini").string(); }

    int Letters(const std::string& text) {
        return static_cast<int>(std::count_if(text.begin(), text.end(), [](char c) { return (static_cast<unsigned char>(c) & 0xC0) != 0x80; }));
    }
}    // namespace

TEST(Story_TextFitsTheWindow) {
    for(const auto& info : Character::AllCharacters()) {
        const auto& episodes = Character::EpisodesOf(info.id);
        CHECK(static_cast<int>(episodes.size()) == kMaxFriendLevel);
        for(const auto& episode : episodes) {
            CHECK(!episode.title.empty() && Letters(episode.title) <= 14);
            CHECK(episode.lines.size() >= 6);
            for(const auto& line : episode.lines) {
                std::istringstream rows(line.text);
                std::string        row;
                int                count = 0;
                while(std::getline(rows, row)) {
                    ++count;
                    CHECK(!row.empty() && Letters(row) <= 24);
                }
                CHECK(count == 1 || count == 2);
            }
        }
    }
}

TEST(Story_GuestsExist) {
    const auto& all = Character::AllCharacters();
    for(const auto& info : all) {
        for(const auto& episode : Character::EpisodesOf(info.id)) {
            const bool speaks = std::any_of(episode.lines.begin(), episode.lines.end(), [](const auto& l) { return l.speaker == Character::Speaker::Guest; });
            CHECK(speaks == !episode.guest.empty());
            if(speaks) {
                CHECK(episode.guest != info.id);
                CHECK(std::any_of(all.begin(), all.end(), [&](const auto& other) { return other.id == episode.guest; }));
            }
        }
    }
}

TEST(Friendship_Levels) {
    CHECK(FriendLevel(0) == 1 && FriendLevel(19) == 1 && FriendLevel(20) == 2 && FriendLevel(60) == 3 && FriendLevel(120) == 4 && FriendLevel(199) == 4 && FriendLevel(200) == 5 && FriendLevel(300) == 6 && FriendLevel(9999) == 6);
    CHECK(PointsToNextLevel(0) == 20 && PointsToNextLevel(59) == 1 && PointsToNextLevel(120) == 80 && PointsToNextLevel(300) == 0);
    CHECK(PartnerGain(1) > PartnerGain(2) && PartnerGain(3) > PartnerGain(4) && PartnerGain(4) > RivalGain());
}

TEST(Friendship_UnlockAndRead) {
    FriendshipBook book;
    CHECK(book.IsUnlocked("Luka", 0) && !book.IsUnlocked("Luka", 1) && book.HasNewStory("Luka"));
    book.MarkRead("Luka", 0);
    CHECK(!book.HasNewStory("Luka"));
    CHECK(!book.Add("Luka", 19));
    CHECK(book.Add("Luka", 1));
    CHECK(book.IsUnlocked("Luka", 1) && book.HasNewStory("Luka") && !book.IsRead("Luka", 1));
}

TEST(Friendship_SaveAndLoad) {
    FriendshipBook book;
    book.Add("Luka", 34);
    book.MarkRead("Luka", 1);
    CHECK(book.Save(BookPath()));
    book.Add("Moko", 5);
    CHECK(book.Save(BookPath()));    // 前の記録があっても上書きできる
    std::ofstream(BookPath(), std::ios::app) << "broken\n=3 1\nHaru=abc\nShion=-50 255\n";
    const FriendshipBook loaded = FriendshipBook::Load(BookPath());
    CHECK(loaded.Of("Luka").points == 34 && loaded.IsRead("Luka", 1) && !loaded.IsRead("Luka", 0));
    CHECK(loaded.Of("Moko").points == 5 && loaded.Of("Haru").points == 0);
    CHECK(loaded.Of("Shion").points == 0 && loaded.Of("Shion").read == 63u);
    CHECK(FriendshipBook::Load(BookPath() + ".none").Of("Luka").points == 0);
}
