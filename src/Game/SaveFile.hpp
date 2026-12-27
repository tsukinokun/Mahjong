//-------------------------------------------------------------
//! @file    SaveFile.hpp
//! @brief   保存ファイルを安全に書く
//-------------------------------------------------------------
#pragma once
#include <string>

namespace Mahjong::Game {
    //! 仮のファイルに全部書いてから入れ替える（途中で落ちても、前の保存が残る）。フォルダが無ければ作る
    bool WriteSaveFile(const std::string& path, const std::string& text);
}    // namespace Mahjong::Game
