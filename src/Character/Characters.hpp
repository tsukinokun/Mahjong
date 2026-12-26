//-------------------------------------------------------------
//! @file    Characters.hpp
//! @brief   登場するキャラクターの一覧（名前・性格・見た目・セリフ）
//!
//! 並びは AI::DefaultProfiles()（打ち方の個性）と同じ。保存した顔ぶれは番号で残るので、増やすときは末尾に足す。
//! 7匹目からは、条件を満たすと遊びに来る（Game/Arrivals.hpp）。
//-------------------------------------------------------------
#pragma once
#include <cstdint>
#include <map>
#include <string>
#include <vector>

namespace Mahjong::Character {
    enum class Species { Rabbit, Cat, Bear, Bird, Penguin, Sheep, Fox, Panda, Frog, Hedgehog };

    //! セリフを言う場面。どれも卓の全員に見えている出来事だけを使い、手の内は漏らさない
    enum class Cue {
        MatchStart,      //!< 半荘の始め
        LastRound,       //!< オーラスの始め
        Call,            //!< 自分が鳴いた
        Riichi,          //!< 自分がリーチした
        RivalRiichi,     //!< ほかの人がリーチした
        Win,             //!< 和了した
        BigWin,          //!< 満貫以上で和了した
        DealtIn,         //!< 放銃した
        RivalTsumo,      //!< ほかの人にツモられた
        DrawTenpai,      //!< 流局でテンパイ
        DrawNoten,       //!< 流局でノーテン
        Mutter,          //!< 打牌のときのひとりごと
        MatchWin,        //!< 半荘でトップ
        Relax,           //!< もふもふ荘の部屋でくつろいでいる
        Count,
    };

    struct CharacterInfo {
        std::string   id;                  // 顔の画像の名前に使う英字（Face_<id>_Calm など）
        std::string   name;
        Species       species = Species::Rabbit;
        std::uint32_t fur     = 0xFFFFFF;    // 体の色（sRGB）
        std::uint32_t light   = 0xFFFFFF;    // おなか・口もと・耳の内側の色
        std::uint32_t accent  = 0xF7A8B8;    // その子の色（紹介・選択画面。卓では席の色のスカーフを巻く）
        std::string   kind;                  // 動物の呼び名
        std::string   likes;                 // 好きなもの
        std::string   personality;           // 性格の紹介（2文まで。文ごとに改行）
        std::map<Cue, std::vector<std::string>> lines;    // 改行は2行まで、1行は12文字まで
    };

    const std::vector<CharacterInfo>& AllCharacters();
}    // namespace Mahjong::Character
