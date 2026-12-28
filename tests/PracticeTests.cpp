//-------------------------------------------------------------
//! @file    PracticeTests.cpp
//! @brief   「なに切る？」と「はじめての麻雀」のテスト
//-------------------------------------------------------------
#include "Character/Lesson.hpp"
#include "Game/Quiz.hpp"
#include "Game/Records.hpp"
#include "Mahjong/Shanten.hpp"

#include <Tsukino/Core/Testing/UnitTest.hpp>

#include <algorithm>
#include <cstdio>
#include <filesystem>
#include <sstream>

using namespace Mahjong;

namespace {
    int Letters(const std::string& text) {
        return static_cast<int>(std::count_if(text.begin(), text.end(), [](char c) { return (static_cast<unsigned char>(c) & 0xC0) != 0x80; }));
    }
    bool Fits(const std::string& text) {
        std::istringstream rows(text);
        std::string        row;
        int                count = 0;
        bool               ok    = true;
        while(std::getline(rows, row)) {
            ++count;
            ok = ok && !row.empty() && Letters(row) <= 24;
        }
        return ok && count >= 1 && count <= 2;
    }
    std::vector<Tile> AllOf(const std::string& groups) {
        std::istringstream in(groups);
        std::string        group;
        std::vector<Tile>  tiles;
        while(in >> group) {
            const auto part = ParseTiles(group);
            tiles.insert(tiles.end(), part.begin(), part.end());
        }
        return tiles;
    }
}    // namespace

namespace {
    void CheckQuiz(std::uint64_t seed) {
        const auto quiz  = Game::MakeQuiz(seed);
        const auto again = Game::MakeQuiz(seed);
        CHECK(static_cast<int>(quiz.size()) == Game::kQuizCount && again.size() == quiz.size());
        for(std::size_t i = 0; i < quiz.size() && i < again.size(); ++i) {
            const auto& q = quiz[i];
            CHECK(q.hand.size() == 14 && ToNotation(q.hand) == ToNotation(again[i].hand) && q.indicator == again[i].indicator);
            CHECK(q.options.size() >= 2 && q.Best().shanten >= 1 && q.Best().left > q.options[1].left);
            CHECK(q.Points(q.Best().type) == Game::kQuizBest && q.Points(q.options[1].type) == Game::kQuizClose);
            CHECK(q.Points(Types::East) == 0 || q.Find(Types::East) != nullptr);
            int full = 0;
            for(const auto& o : q.options) {
                full += q.Points(o.type) == Game::kQuizBest ? 1 : 0;
                CHECK(std::any_of(q.hand.begin(), q.hand.end(), [&o](const Tile& t) { return t.type == o.type; }));
            }
            CHECK(full == 1);
        }
        CHECK(std::adjacent_find(quiz.begin(), quiz.end(), [](const auto& a, const auto& b) { return ToNotation(a.hand) == ToNotation(b.hand); }) == quiz.end());
        std::printf("    %s  -> %s (%d / %d)\n", ToNotation(quiz[0].hand).c_str(), ToNotation(quiz[0].Best().type).c_str(), quiz[0].Best().left, quiz[0].options[1].left);
    }
}    // namespace
TEST(Quiz_ClearAndRepeatable1) { CheckQuiz(1); }
TEST(Quiz_ClearAndRepeatable2) { CheckQuiz(2); }
TEST(Quiz_ClearAndRepeatable3) { CheckQuiz(3); }

TEST(Quiz_CompareCuts) {
    // 456m 789m 234p 67s 11z + 9p: 9p を切れば 58s 待ちのテンパイ
    const auto options = Game::CompareCuts(ParseTiles("456789m2349p67s11z"), Tile{});
    CHECK(options.front().type == MakeType(Suit::Pin, 9) && options.front().shanten == 0 && options.front().left == 8 && options.front().types.size() == 2);
    // 表示牌に見えている分は、枚数から引く
    CHECK(Game::CompareCuts(ParseTiles("456789m2349p67s11z"), ParseTiles("5s").front()).front().left == 7);
}

TEST(Lesson_TextsAndTiles) {
    const auto& lessons = Character::AllLessons();
    CHECK(static_cast<int>(lessons.size()) == Character::kLessonCount);
    for(const auto& lesson : lessons) {
        CHECK(!lesson.title.empty() && Letters(lesson.title) <= 10 && lesson.pages.size() >= 3);
        for(const auto& page : lesson.pages) {
            CHECK(Fits(page.text));
            CHECK(AllOf(page.tiles).size() <= 14);
        }
        CHECK(Fits(lesson.question) && Fits(lesson.right) && Fits(lesson.wrong));
        // 正解は、選べる牌の中にちょうど1つ
        const auto tiles  = AllOf(lesson.tiles);
        const Tile answer = ParseTiles(lesson.answer).front();
        CHECK(tiles.size() >= 5 && tiles.size() <= 14);
        CHECK(std::count_if(tiles.begin(), tiles.end(), [&answer](const Tile& t) { return t.type == answer.type; }) == 1);
        CHECK(std::any_of(tiles.begin(), tiles.end(), [&answer](const Tile& t) { return t.type == answer.type && t.red == answer.red; }));
    }
}

TEST(Lesson_FactsMatchTheRules) {
    const auto& lessons = Character::AllLessons();
    // あがりの形: 見本はあがり、テンパイの見本は 47m 待ち、問題は 7z を切ったときだけテンパイ
    const auto& shape = lessons[1];
    CHECK(Shanten(CountTypes(AllOf(shape.pages.front().tiles)), 0) == -1);
    CHECK((WaitingTypes(CountTypes(AllOf(shape.pages.back().tiles)), 0) == std::vector<TileType>{MakeType(Suit::Man, 4), MakeType(Suit::Man, 7)}));
    const auto cuts = Game::CompareCuts(AllOf(shape.tiles), Tile{});
    CHECK(cuts[0].type == ParseTiles(shape.answer).front().type && cuts[0].shanten == 0 && cuts[1].shanten > 0);
    CHECK((cuts[0].types == std::vector<TileType>{MakeType(Suit::Man, 1), MakeType(Suit::Man, 4)}));
    // 断幺九の見本は、あがっていて1・9・字牌が無い
    const auto tanyao = AllOf(lessons[2].pages[1].tiles);
    CHECK(Shanten(CountTypes(tanyao), 0) == -1 && std::none_of(tanyao.begin(), tanyao.end(), [](const Tile& t) { return IsYaochu(t.type); }));
    // ドラの説明
    CHECK(DoraFromIndicator(MakeType(Suit::Man, 9), 4) == ParseTiles(lessons[3].answer).front().type);
    CHECK(DoraFromIndicator(MakeType(Suit::Pin, 4), 4) == MakeType(Suit::Pin, 5));
    CHECK(DoraFromIndicator(MakeType(Suit::Man, 1), 3) == MakeType(Suit::Man, 9));
}

TEST(Practice_RecordsKeepBest) {
    const std::string path = (std::filesystem::temp_directory_path() / "MahjongPracticeTest" / "Records.ini").string();
    Game::Records     records;
    records.quizBest = 85;
    records.lessons  = 5;
    CHECK(records.Save(path));
    const auto loaded = Game::Records::Load(path);
    CHECK(loaded.quizBest == 85 && loaded.lessons == 5);
    std::filesystem::remove(path);
}
