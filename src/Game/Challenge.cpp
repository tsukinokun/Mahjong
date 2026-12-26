//-------------------------------------------------------------
//! @file    Challenge.cpp
//! @brief   挑戦状30枚の一覧
//-------------------------------------------------------------
#include "Game/Challenge.hpp"

#include "Game/Arrivals.hpp"

#include <algorithm>
#include <map>
#include <set>

namespace Mahjong::Game {
    namespace {
        using Win = MatchTally::Win;

        // 条件の書き方をそろえるための短い形。どれも、挑戦する人の和了だけを数える
        int  Count(const MatchTally& t, bool (*match)(const Win&)) {
            return t.CountWins([match](const Win& w) { return w.mine && match(w); });
        }
        int  Mine(const MatchTally& t) { return Count(t, [](const Win&) { return true; }); }
        int  Limit(const MatchTally& t, LimitKind least) {
            return t.CountWins([least](const Win& w) { return w.mine && w.limit >= least; });
        }
        int  Has(const Win& w, Yaku yaku) { return std::find(w.yaku.begin(), w.yaku.end(), yaku) != w.yaku.end() ? 1 : 0; }
        int  Yakuhai(const Win& w) {
            return Has(w, Yaku::Haku) + Has(w, Yaku::Hatsu) + Has(w, Yaku::Chun) + Has(w, Yaku::SeatWind) + Has(w, Yaku::RoundWind);
        }
        int  Points(const MatchTally& t, int (*points)(const Win&)) {
            int sum = 0;
            for(const Win& w : t.Wins()) {
                sum += w.mine ? points(w) : 0;
            }
            return sum;
        }
        int  Kinds(const MatchTally& t) {
            std::set<Yaku> kinds;
            for(const Win& w : t.Wins()) {
                if(w.mine) {
                    kinds.insert(w.yaku.begin(), w.yaku.end());
                }
            }
            return static_cast<int>(kinds.size());
        }
        bool Done(const MatchTally& t) { return t.Rank() > 0; }
        bool RankIn(const MatchTally& t, int worst) { return Done(t) && t.Rank() <= worst; }
        bool BeatsHost(const MatchTally& t) { return Done(t) && t.Rank() < t.FinalRank(1); }
    }    // namespace

    RuleConfig Challenge::Rules() const {
        RuleConfig rules;
        rules.roundWindCount  = tonpuu ? 1 : 2;
        rules.redFivesPerSuit = redFives;
        rules.openTanyao      = openTanyao;
        rules.startingBonus   = {-handicap, handicap / 3, handicap / 3, handicap / 3};
        return rules;
    }

    std::string Challenge::RuleText() const {
        std::string text = tonpuu ? "東風戦" : "半荘戦";
        if(redFives != 1) {
            text += redFives == 0 ? "・赤ドラなし" : "・赤ドラ" + std::to_string(redFives * 3) + "枚";
        }
        if(!openTanyao) {
            text += "・喰いタンなし";
        }
        if(handicap > 0) {
            text += "・" + std::to_string(RuleConfig{}.startingPoints - handicap) + "点から";
        }
        return text;
    }

    const std::vector<Challenge>& AllChallenges() {
        static const std::vector<Challenge> kAll = {
            {"Minato1", "Minato", 1, "はじめの一本！", "最初の挑戦状は\nオレからだぜ！", "1回 和了る", "", true, 1, true, 0, 1,
             [](const MatchTally& t) -> int { return Mine(t); }, nullptr, Material::Yarn, ""},
            {"Minato2", "Minato", 2, "かけっこ勝負", "東風戦はかけっこだ。\nオレを追いぬいてみろ！", "ミナトより上の順位", "", true, 1, true, 3000, 1,
             [](const MatchTally& t) -> int { return BeatsHost(t); }, nullptr, Material::Star, ""},
            {"Minato3", "Minato", 3, "てっぺん決戦", "ハンデつきでも\n一番になれるか!?", "1位になる", "", false, 1, true, 6000, 1,
             [](const MatchTally& t) -> int { return RankIn(t, 1); }, nullptr, Material::Ribbon, "GoldBonito"},
            {"Shion1", "Shion", 1, "お茶会のマナー", "ゆったり、こぼさず。\nそれだけですよ", "振り込まずに終わる", "", true, 1, true, 0, 1,
             [](const MatchTally& t) -> int { return Done(t) && t.DealIns() == 0; }, [](const MatchTally& t) { return t.DealIns() > 0; }, Material::Nut, ""},
            {"Shion2", "Shion", 2, "三時のおやつ", "おやつの前に、\n上品な一局をどうぞ", "2位以上・振り込み1回まで", "", false, 1, false, 0, 1,
             [](const MatchTally& t) -> int { return RankIn(t, 2) && t.DealIns() <= 1; }, [](const MatchTally& t) { return t.DealIns() > 1; }, Material::Button, ""},
            {"Shion3", "Shion", 3, "こわがらない勇気", "大きな手をねらうのは、\nこわくて、楽しいのです", "満貫いじょうを2回", "", false, 1, true, 0, 2,
             [](const MatchTally& t) -> int { return Limit(t, LimitKind::Mangan); }, nullptr, Material::Glass, "HoneyFall"},
            {"Haru1", "Haru", 1, "ぴよぴよ早あがり", "ないてないて、\nあがっちゃおっ！", "鳴いて1回 和了る", "", true, 1, true, 0, 1,
             [](const MatchTally& t) -> int { return Count(t, [](const Win& w) { return w.open; }); }, nullptr, Material::Nut, ""},
            {"Haru2", "Haru", 2, "うたのおくりもの", "みんなでならすと、\nおうたになるのっ！", "挑戦ポイント 3点", "鳴いて和了ると2点、役牌は1つ1点", false, 1, true, 0, 3,
             [](const MatchTally& t) -> int { return Points(t, [](const Win& w) { return (w.open ? 2 : 0) + Yakuhai(w); }); }, nullptr, Material::Ribbon, "Treasure"},
            {"Haru3", "Haru", 3, "さえずり大合唱", "いっぱいうたって、\nいっぱいかってねっ！", "3回和了って2位以上", "", false, 1, true, 0, 1,
             [](const MatchTally& t) -> int { return Mine(t) >= 3 && RankIn(t, 2); }, nullptr, Material::Star, "MusicBox"},
            {"Tsumugi1", "Tsumugi", 1, "ひと目、ひと目", "あせらず、門前で\n編んでいこうね", "リーチを3回かける", "", false, 1, false, 0, 3,
             [](const MatchTally& t) -> int { return t.Riichis(); }, nullptr, Material::Yarn, ""},
            {"Tsumugi2", "Tsumugi", 2, "色とりどりの糸", "きれいな形を、\nたくさん見せてほしいな", "挑戦ポイント 3点", "断幺九・平和は2点、一盃口・三色は3点", false, 1, true, 0, 3,
             [](const MatchTally& t) -> int { return Points(t, [](const Win& w) { return 2 * (Has(w, Yaku::Tanyao) + Has(w, Yaku::Pinfu)) + 3 * (Has(w, Yaku::Iipeikou) + Has(w, Yaku::Sanshoku)); }); }, nullptr, Material::Ribbon, ""},
            {"Tsumugi3", "Tsumugi", 3, "みんなで編もう", "いろんな糸をつないで、\n1まいにするの", "役を5種類 集める", "", false, 0, true, 0, 5,
             [](const MatchTally& t) -> int { return Kinds(t); }, nullptr, Material::Yarn, "Tapestry"},
            {"Luka1", "Luka", 1, "ぴったりの答え", "持ち点を増やす。\n単純だが、奥が深い", "30000点いじょうで終わる", "", false, 1, true, 0, 30000,
             [](const MatchTally& t) -> int { return t.Points(); }, nullptr, Material::Star, ""},
            {"Luka2", "Luka", 2, "赤のない数式", "赤ドラに頼らず、\n高い手を証明したまえ", "満貫いじょうを1回", "", false, 0, true, 0, 1,
             [](const MatchTally& t) -> int { return Limit(t, LimitKind::Mangan); }, nullptr, Material::Glass, ""},
            {"Luka3", "Luka", 3, "答えのない問題", "不利な条件でこそ、\n答えは美しくなる", "35000点いじょうで終わる", "", false, 1, true, 6000, 35000,
             [](const MatchTally& t) -> int { return t.Points(); }, nullptr, Material::Star, "IceCastle"},
            {"Moko1", "Moko", 1, "ごろごろ日和", "のんびりでいいよぉ。\nびりじゃなければねぇ", "3位以上で終わる", "", true, 1, true, 0, 1,
             [](const MatchTally& t) -> int { return RankIn(t, 3); }, nullptr, Material::Yarn, ""},
            {"Moko2", "Moko", 2, "ねながらツモ", "むにゃ……。まってれば、\n牌のほうから来るよぉ", "ツモで1回 和了る", "", true, 1, true, 0, 1,
             [](const MatchTally& t) -> int { return Count(t, [](const Win& w) { return w.tsumo; }); }, nullptr, Material::Button, ""},
            {"Moko3", "Moko", 3, "夢のような一手", "ぼくが夢で見た手、\n見せてほしいなぁ", "跳満いじょうで和了る", "", false, 1, true, 0, 1,
             [](const MatchTally& t) -> int { return Limit(t, LimitKind::Haneman); }, nullptr, Material::Star, "CloudBed"},
            {"Kohaku1", "Kohaku", 1, "葉っぱかくれんぼ", "リーチの棒なんて、\n見せちゃだめよ？", "リーチせずに1回 和了る", "", false, 1, true, 0, 1,
             [](const MatchTally& t) -> int { return Count(t, [](const Win& w) { return !Has(w, Yaku::Riichi) && !Has(w, Yaku::DoubleRiichi); }); }, nullptr, Material::Nut, ""},
            {"Kohaku2", "Kohaku", 2, "化かしあい合戦", "赤い牌がいっぱい。\nどれが本物かしらね", "ドラを6枚 集める", "和了った手の、赤と裏もふくむドラの数", false, 3, true, 0, 6,
             [](const MatchTally& t) -> int { return Points(t, [](const Win& w) { return w.dora; }); }, nullptr, Material::Star, "Carousel"},
            {"Kohaku3", "Kohaku", 3, "しっぽを見せない", "すきを見せたら負けよ。\nあたしみたいにね", "振り込まずに2位以上", "", false, 1, true, 0, 1,
             [](const MatchTally& t) -> int { return RankIn(t, 2) && t.DealIns() == 0; }, [](const MatchTally& t) { return t.DealIns() > 0; }, Material::Ribbon, "FoxMask"},
            {"Rin1", "Rin", 1, "どっしり半荘", "守りはすべての根っこ。\nまずはそこからじゃ", "振り込みを1回までにする", "", false, 1, true, 0, 1,
             [](const MatchTally& t) -> int { return Done(t) && t.DealIns() <= 1; }, [](const MatchTally& t) { return t.DealIns() > 1; }, Material::Nut, ""},
            {"Rin2", "Rin", 2, "竹のようにのびる", "低いところから、\nぐんと伸びるのじゃ", "2位以上になる", "", false, 1, true, 9000, 1,
             [](const MatchTally& t) -> int { return RankIn(t, 2); }, nullptr, Material::Nut, ""},
            {"Rin3", "Rin", 3, "百年の大物", "大きな一手を、\nどっしり待つのじゃ", "挑戦ポイント 3点", "満貫は2点、跳満は3点、倍満からは5点", false, 0, true, 0, 3,
             [](const MatchTally& t) -> int { return Points(t, [](const Win& w) { return w.limit >= LimitKind::Baiman ? 5 : w.limit >= LimitKind::Haneman ? 3 : w.limit >= LimitKind::Mangan ? 2 : 0; }); }, nullptr, Material::Glass, "Bamboo"},
            {"Ame1", "Ame", 1, "ぴょんぴょん和了", "とまらないケロ！\nどんどんあがるケロ！", "3回 和了る", "", false, 1, true, 0, 3,
             [](const MatchTally& t) -> int { return Mine(t); }, nullptr, Material::Nut, ""},
            {"Ame2", "Ame", 2, "雨つぶポイント", "ぽつぽつ、ざあざあ、\nあつめるケロ！", "挑戦ポイント 3点", "和了ると1点、鳴くかツモなら もう1点", true, 1, true, 0, 3,
             [](const MatchTally& t) -> int { return Points(t, [](const Win& w) { return 1 + (w.open || w.tsumo ? 1 : 0); }); }, nullptr, Material::Glass, ""},
            {"Ame3", "Ame", 3, "百回とべるかな", "4回だケロ！\nぴょんぴょんぴょんぴょん！", "4回 和了る", "", false, 2, true, 0, 4,
             [](const MatchTally& t) -> int { return Mine(t); }, nullptr, Material::Ribbon, "Rainbow"},
            {"Togemaru1", "Togemaru", 1, "すみっこ作戦", "め、目立たずに、\nそっと終わりましょう……", "振り込まずに3位以上", "", true, 1, true, 0, 1,
             [](const MatchTally& t) -> int { return RankIn(t, 3) && t.DealIns() == 0; }, [](const MatchTally& t) { return t.DealIns() > 0; }, Material::Button, ""},
            {"Togemaru2", "Togemaru", 2, "まよわないリーチ", "リーチのときだけは、\nま、まけませんっ！", "リーチで2回 和了る", "", false, 1, true, 0, 2,
             [](const MatchTally& t) -> int { return Count(t, [](const Win& w) { return Has(w, Yaku::Riichi) || Has(w, Yaku::DoubleRiichi); }); }, nullptr, Material::Star, ""},
            {"Togemaru3", "Togemaru", 3, "まんなかの席へ", "ボクも、いっしょに\nまんなかへ行きますっ！", "トゲマルに勝って2位以上", "", false, 1, true, 6000, 1,
             [](const MatchTally& t) -> int { return RankIn(t, 2) && BeatsHost(t); }, nullptr, Material::Button, "GroupPhoto"},
        };
        return kAll;
    }

    const Challenge* FindChallenge(const std::string& id) {
        const auto& all = AllChallenges();
        const auto  it  = std::find_if(all.begin(), all.end(), [&](const Challenge& c) { return c.id == id; });
        return it == all.end() ? nullptr : &*it;
    }

    const std::array<std::string, 3>& ChallengeRivals(const std::string& host) {
        static const std::map<std::string, std::array<std::string, 3>> kRivals = {
            {"Minato", {"Minato", "Haru", "Luka"}},     {"Shion", {"Shion", "Tsumugi", "Moko"}}, {"Haru", {"Haru", "Minato", "Moko"}},
            {"Tsumugi", {"Tsumugi", "Shion", "Haru"}},  {"Luka", {"Luka", "Minato", "Shion"}},   {"Moko", {"Moko", "Tsumugi", "Luka"}},
            {"Kohaku", {"Kohaku", "Minato", "Shion"}},  {"Rin", {"Rin", "Haru", "Moko"}},        {"Ame", {"Ame", "Luka", "Haru"}},
            {"Togemaru", {"Togemaru", "Moko", "Tsumugi"}},
        };
        return kRivals.at(host);
    }

    int ChallengeLevel(int number) { return number <= 1 ? 1 : number == 2 ? 2 : 4; }

    bool IsChallengeOpen(const Challenge& challenge, const Progress& progress) {
        return HasArrived(challenge.host, progress) && progress.friends.Level(challenge.host) >= ChallengeLevel(challenge.number) &&
               (challenge.number == 1 || progress.records.cleared.contains(challenge.host + std::to_string(challenge.number - 1)));
    }

    ChallengeResult SettleChallenge(const Challenge& challenge, const MatchTally& tally, Records& records, Clubhouse& club) {
        ChallengeResult result;
        result.met   = challenge.IsMet(tally);
        result.first = result.met && records.cleared.insert(challenge.id).second;
        if(result.first) {
            club.Add(challenge.reward, challenge.RewardCount());
        }
        if(result.met && !challenge.prize.empty()) {
            club.Win(challenge.prize);    // 記録の片方だけが残っていても、もう一度達成すれば手に入る
        }
        return result;
    }
}    // namespace Mahjong::Game
