//-------------------------------------------------------------
//! @file    SaveFile.cpp
//! @brief   保存ファイルを安全に書く実装
//-------------------------------------------------------------
#include "Game/SaveFile.hpp"

#include <filesystem>
#include <fstream>

namespace Mahjong::Game {
    bool WriteSaveFile(const std::string& path, const std::string& text) {
        namespace fs = std::filesystem;
        std::error_code error;
        fs::create_directories(fs::path(path).parent_path(), error);
        const std::string temporary = path + ".tmp";
        {
            std::ofstream file(temporary, std::ios::trunc);
            file << text;
            file.flush();
            if(!file) {
                return false;
            }
        }
        fs::rename(temporary, path, error);
        return !error;
    }
}    // namespace Mahjong::Game
