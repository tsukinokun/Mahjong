//-------------------------------------------------------------
//! @file    AdviceLines.cpp
//! @brief   「そうだん」の言葉。口調の決まりは Characters.cpp の先頭にある
//-------------------------------------------------------------
#include "Character/AdviceLines.hpp"

#include <array>
#include <map>

namespace Mahjong::Character {
    namespace {
        //! 和了・リーチ・ふつう（テンパイと手を進めるとき）・守り
        using Openers = std::array<std::vector<std::string>, 4>;

        const std::map<std::string, Openers> kOpeners = {
            {"Minato",
             {{{"それだ、いけっ！"},
              {"勝負どころだぜ！", "攻めるならこれだろ"},
              {"たぶんこれだろ！", "オレならこれだぜ", "ズバッとこれだ！"},
              {"うぐ……ここはガマンだ", "くやしいけど、これだな"}}}},
            {"Shion",
             {{{"おや、できていますよ"},
              {"そろそろ、いかがです？", "攻めどきかもですねえ"},
              {"これでしょうかねえ", "わたしなら、これです", "お茶でも飲んで、これを"},
              {"あぶないですねえ", "ここは守りましょう"}}}},
            {"Haru",
             {{{"ぴっ！ それだよっ"},
              {"いっちゃおうよっ！", "ぴぴっ、いまだよっ"},
              {"これかなっ？", "ねえねえ、これはっ？", "たぶんこれだよっ"},
              {"わわっ、にげよっ", "こわいから、これっ"}}}},
            {"Tsumugi",
             {{{"ふふ、そろったね"},
              {"ここが勝負かな", "いってみようか"},
              {"これはどうかな", "私ならこれかな", "うん、これだね"},
              {"ここは守ろうかな", "むりはしないでおこうね"}}}},
            {"Luka",
             {{{"正解がそろったね"},
              {"計算上は、いまだ", "攻めるのが得だね"},
              {"計算ではこれだ", "確率で選ぶとこれだね", "ぼくの答えはこれだ"},
              {"守るのが得だね", "損を小さくしよう"}}}},
            {"Moko",
             {{{"あれぇ、できてるよぉ"},
              {"なんか、いけそうだよぉ", "リーチして寝よぉ"},
              {"これかなぁ……むにゃ", "なんとなく、これぇ", "夢ではこれだったよぉ"},
              {"こわいから、これぇ", "おふとんに、にげよぉ"}}}},
            {"Kohaku",
             {{{"あら、もう化けてるわ"},
              {"正直にいってみる？", "ふふ、しかけどきよ"},
              {"あたしなら、これよ", "これじゃないかしら", "ほんとよ？ これよ"},
              {"ここは、かくれましょ", "しっぽはしまうのよ"}}}},
            {"Rin",
             {{{"ほっほ、実っておるぞ"},
              {"機は熟したかのう", "どれ、腰を上げるかの"},
              {"これがよいかのう", "わしなら、これじゃ", "あせらず、これじゃな"},
              {"ここは守りじゃ", "山のように、がまんじゃ"}}}},
            {"Ame",
             {{{"ゴールだケロ！"},
              {"とぶならいまケロ！", "ジャンプのときケロ"},
              {"これだケロ！", "はやいのは、これケロ", "ぴょんっと、これケロ"},
              {"いったん、しゃがむケロ", "葉っぱにかくれるケロ"}}}},
            {"Togemaru",
             {{{"で、できてます……！"},
              {"い、いきましょうっ！", "いまですっ！"},
              {"た、たぶん、これです", "ボクなら、これを……", "あ、あの、これ……"},
              {"ま、まるまりましょう", "こわいので、これを……"}}}},
        };

        std::size_t GroupOf(AI::AdviceKind kind) {
            switch(kind) {
                case AI::AdviceKind::Win: return 0;
                case AI::AdviceKind::Riichi: return 1;
                case AI::AdviceKind::Safe: return 3;
                default: return 2;
            }
        }
    }    // namespace

    const std::vector<std::string>& AdviceOpeners(const std::string& characterId, AI::AdviceKind kind) { return kOpeners.at(characterId)[GroupOf(kind)]; }

    std::string AdviceFact(const AI::Advice& advice) {
        const std::string left  = std::to_string(advice.left) + "枚";
        const std::string risky = advice.danger >= AI::kRiskyDanger ? "・当たるかも" : "";
        switch(advice.kind) {
            case AI::AdviceKind::Win: return "ツモであがり";
            case AI::AdviceKind::Riichi: return "リーチできる（待ち" + left + "）" + risky;
            case AI::AdviceKind::Tenpai:
                if(advice.furiten) {
                    return "テンパイ（ロンはできない）" + risky;
                }
                return "テンパイ（待ち" + left + "）" + risky;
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
