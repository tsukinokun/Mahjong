//-------------------------------------------------------------
//! @file    AdviceLines.cpp
//! @brief   「そうだん」の言葉。口調の決まりは Characters.cpp の先頭にある
//-------------------------------------------------------------
#include "Character/AdviceLines.hpp"

#include <array>
#include <map>

namespace Mahjong::Character {
    namespace {
        //! 和了・リーチ・ふつう（テンパイと手を進めるとき）・守り・鳴く・鳴かない
        using Openers = std::array<std::vector<std::string>, 6>;

        const std::map<std::string, Openers> kOpeners = {
            {"Minato",
             {{{"それだ、いけっ！"},
              {"勝負どころだぜ！", "攻めるならこれだろ"},
              {"たぶんこれだろ！", "オレならこれだぜ", "ズバッとこれだ！"},
              {"うぐ……ここはガマンだ", "くやしいけど、これだな"},
              {"それ、もらっとけ！", "鳴いて攻めるぜ！"},
              {"ここは見送りだぜ", "まだ鳴かなくていいぜ"}}}},
            {"Shion",
             {{{"おや、できていますよ"},
              {"そろそろ、いかがです？", "攻めどきかもですねえ"},
              {"これでしょうかねえ", "わたしなら、これです", "お茶でも飲んで、これを"},
              {"あぶないですねえ", "ここは守りましょう"},
              {"いただきましょうか", "これは、もらいどきです"},
              {"見送りましょうねえ", "あわてなくていいですよ"}}}},
            {"Haru",
             {{{"ぴっ！ それだよっ"},
              {"いっちゃおうよっ！", "ぴぴっ、いまだよっ"},
              {"これかなっ？", "ねえねえ、これはっ？", "たぶんこれだよっ"},
              {"わわっ、にげよっ", "こわいから、これっ"},
              {"鳴いちゃおっ！", "もらっちゃおうよっ"},
              {"ここは、がまんだよっ", "いまは鳴かないでねっ"}}}},
            {"Tsumugi",
             {{{"ふふ、そろったね"},
              {"ここが勝負かな", "いってみようか"},
              {"これはどうかな", "私ならこれかな", "うん、これだね"},
              {"ここは守ろうかな", "むりはしないでおこうね"},
              {"もらっておこうかな", "これは鳴きたいね"},
              {"ここは見送ろうかな", "まだ鳴かなくていいかな"}}}},
            {"Luka",
             {{{"正解がそろったね"},
              {"計算上は、いまだ", "攻めるのが得だね"},
              {"計算ではこれだ", "確率で選ぶとこれだね", "ぼくの答えはこれだ"},
              {"守るのが得だね", "損を小さくしよう"},
              {"鳴くのが最短だ", "これは鳴く価値がある"},
              {"鳴かないのが正解だね", "見送るのが得だ"}}}},
            {"Moko",
             {{{"あれぇ、できてるよぉ"},
              {"なんか、いけそうだよぉ", "リーチして寝よぉ"},
              {"これかなぁ……むにゃ", "なんとなく、これぇ", "夢ではこれだったよぉ"},
              {"こわいから、これぇ", "おふとんに、にげよぉ"},
              {"もらっちゃおうよぉ", "それ、ふかふかだよぉ"},
              {"いらないかなぁ……", "ねて待とうよぉ"}}}},
            {"Kohaku",
             {{{"あら、もう化けてるわ"},
              {"正直にいってみる？", "ふふ、しかけどきよ"},
              {"あたしなら、これよ", "これじゃないかしら", "ほんとよ？ これよ"},
              {"ここは、かくれましょ", "しっぽはしまうのよ"},
              {"あら、いただきましょ", "もらっちゃいなさいな"},
              {"知らんぷりしましょ", "がまんするのも手よ"}}}},
            {"Rin",
             {{{"ほっほ、実っておるぞ"},
              {"機は熟したかのう", "どれ、腰を上げるかの"},
              {"これがよいかのう", "わしなら、これじゃ", "あせらず、これじゃな"},
              {"ここは守りじゃ", "山のように、がまんじゃ"},
              {"もらっておくかのう", "これは鳴きどきじゃ"},
              {"どっしり見送りじゃ", "あわてるでないぞ"}}}},
            {"Ame",
             {{{"ゴールだケロ！"},
              {"とぶならいまケロ！", "ジャンプのときケロ"},
              {"これだケロ！", "はやいのは、これケロ", "ぴょんっと、これケロ"},
              {"いったん、しゃがむケロ", "葉っぱにかくれるケロ"},
              {"とびつくケロ！", "はやく鳴くケロ！"},
              {"ここは、とばないケロ", "むずむずするけど待つケロ"}}}},
            {"Togemaru",
             {{{"で、できてます……！"},
              {"い、いきましょうっ！", "いまですっ！"},
              {"た、たぶん、これです", "ボクなら、これを……", "あ、あの、これ……"},
              {"ま、まるまりましょう", "こわいので、これを……"},
              {"も、もらいましょうっ", "な、鳴いていいかと……"},
              {"や、やめておきましょう", "そ、そっとしておいて……"}}}},
        };

        std::size_t GroupOf(AI::AdviceKind kind) {
            switch(kind) {
                case AI::AdviceKind::Win: return 0;
                case AI::AdviceKind::Riichi: return 1;
                case AI::AdviceKind::Safe: return 3;
                case AI::AdviceKind::Call: return 4;
                case AI::AdviceKind::Skip: return 5;
                default: return 2;
            }
        }

        std::string CallFact(const AI::Advice& advice) {
            const std::string name = advice.action.type == ActionType::Pon ? "ポン" : "チー";
            const std::string gain = advice.shanten == 0 ? "テンパイ" : "テンパイまであと" + std::to_string(advice.shanten) + "枚";
            return advice.yakuhai ? name + "で役がつく（" + gain + "）" : name + "で" + gain;
        }

        std::string SkipFact(AI::SkipReason reason) {
            switch(reason) {
                case AI::SkipReason::Danger: return "あぶない相手がいるので、守る";
                case AI::SkipReason::NoYaku: return "鳴くと、役がなくなりそう";
                case AI::SkipReason::KeepClosed: return "鳴かずに、リーチをねらえる";
                default: return "鳴いても、手は進まない";
            }
        }
    }    // namespace

    const std::vector<std::string>& AdviceOpeners(const std::string& characterId, AI::AdviceKind kind) { return kOpeners.at(characterId)[GroupOf(kind)]; }

    std::string AdviceFact(const AI::Advice& advice) {
        const std::string left  = std::to_string(advice.left) + "枚";
        const std::string risky = advice.danger >= AI::kRiskyDanger ? "・当たるかも" : "";
        switch(advice.kind) {
            case AI::AdviceKind::Win: return advice.action.type == ActionType::Ron ? "ロンであがり" : "ツモであがり";
            case AI::AdviceKind::Call: return CallFact(advice);
            case AI::AdviceKind::Skip: return SkipFact(advice.skip);
            case AI::AdviceKind::Kita: return "北を抜いて、ドラを1枚ふやす";
            case AI::AdviceKind::Riichi: return "リーチできる（待ち" + left + "）" + risky;
            case AI::AdviceKind::Tenpai:
                switch(advice.limit) {
                    case AI::WaitLimit::Furiten: return "テンパイ（フリテン。ツモだけ）" + risky;
                    case AI::WaitLimit::TsumoOnly: return "テンパイ（役なし。ツモだけ）" + risky;
                    case AI::WaitLimit::NoWin: return "テンパイ（役なし。あがれない）" + risky;
                    default: return "テンパイ（待ち" + left + "）" + risky;
                }
            case AI::AdviceKind::Safe:
                return advice.danger == 0 ? "あぶない相手に当たらない牌" : advice.danger < AI::kRiskyDanger ? "くらべると安全そうな牌" : "安全な牌がない中で、ましな牌";
            default: return "テンパイまであと" + std::to_string(advice.shanten) + "枚（進む牌" + left + "）";
        }
    }

    std::string AdviceText(const std::string& characterId, const AI::Advice& advice, int turn) {
        const auto& openers = AdviceOpeners(characterId, advice.kind);
        return openers[static_cast<std::size_t>(turn) % openers.size()] + "\n" + AdviceFact(advice);
    }
}    // namespace Mahjong::Character
