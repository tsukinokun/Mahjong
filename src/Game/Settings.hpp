//-------------------------------------------------------------
//! @file    Settings.hpp
//! @brief   遊ぶ人の設定（速さ・音量・動き・ルール）。Saved/Settings.ini に保存する
//-------------------------------------------------------------
#pragma once
#include "Mahjong/RuleConfig.hpp"

#include <array>
#include <string>

namespace Mahjong::Game {
    struct UserSettings {
        int  speed       = 1;       //!< 0 = ゆっくり、1 = ふつう、2 = はやい
        int  volume      = 4;       //!< 効果音の音量（0〜5）
        bool calmMotion  = false;   //!< UI の動きを控えめにする
        bool redFives    = true;    //!< 赤ドラ
        bool openTanyao  = true;    //!< 喰いタン
        bool showTells   = true;    //!< くせ（読みのヒント）を見せる
        int  assist      = 1;       //!< アシスト（そうだん）。0 = なし、1 = きいたら、2 = いつも
        int  length      = 0;       //!< 対局の長さ。0 = 半荘戦、1 = 東風戦、2 = 一局戦
        bool sanma       = false;   //!< 三人打ち（false なら四人打ち）
        bool extraWind   = false;   //!< だれも返しの点に届かなければ、もう1場続ける（西入）
        bool doubleRon   = false;   //!< ダブロン（false なら頭ハネ）
        int  special     = 0;       //!< 特別ルール。0 = なし、1 = Wドラ、2 = 割れ目

        std::array<int, 4> cast = {3, 0, 1, 2};    //!< 顔ぶれ（Character::AllCharacters() の番号。先頭が自分のキャラ、続いて相手3人。三人打ちは先頭の3人だけ使う）

        //! 演出の速さの倍率
        float SpeedScale() const;
        //! 効果音の音量の倍率（0〜1）
        float VolumeScale() const;
        //! UI の動きの強さ（0〜1）
        float MotionAmount() const { return calmMotion ? 0.35f : 1.0f; }
        //! 対局のルール
        RuleConfig Rules() const;
        //! 対局の形（例: 四人打ち 半荘戦）
        std::string FormatName() const;
    };

    //! 顔ぶれが正しいか（番号が範囲内で、同じ子がいない）
    bool IsValidCast(const std::array<int, 4>& cast);

    //! 読み込む（無ければ既定値）
    UserSettings LoadSettings(const std::string& path = "Saved/Settings.ini");
    //! 保存する（フォルダが無ければ作る）
    bool SaveSettings(const UserSettings& settings, const std::string& path = "Saved/Settings.ini");
}    // namespace Mahjong::Game
