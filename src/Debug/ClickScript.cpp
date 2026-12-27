//-------------------------------------------------------------
//! @file    ClickScript.cpp
//! @brief   決めた時刻に決めた場所を押す処理の実装
//-------------------------------------------------------------
#include "Debug/ClickScript.hpp"

#include <Tsukino/Core/Log.hpp>

#include <SDL3/SDL.h>

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <sstream>

namespace Mahjong::Debug {
    ClickScript::ClickScript(const std::string& text) {
        std::istringstream list(text);
        std::string        item;
        while(std::getline(list, item, ';')) {
            Step step;
            const auto at = item.find('@');
            if(at != std::string::npos && item.find(',') == std::string::npos) {
                step.key = static_cast<int>(SDL_GetKeyFromName(item.substr(0, at).c_str()));
                step.at  = std::strtof(item.c_str() + at + 1, nullptr);
            }
            if(step.key == 0 && std::sscanf(item.c_str(), "%f,%f@%f", &step.x, &step.y, &step.at) != 3) {
                Tsukino::Core::Log::Warn("ClickScript: cannot read '" + item + "'");
                continue;
            }
            for(step.phase = 0; step.phase < 3; ++step.phase) {
                m_steps.push_back(step);
                step.at += 0.12f;
            }
        }
        std::stable_sort(m_steps.begin(), m_steps.end(), [](const Step& a, const Step& b) { return a.at < b.at; });
    }

    void ClickScript::Update(float deltaTime) {
        m_time += deltaTime;
        // 1フレームに1つずつ（押すと離すが同じフレームに重ならないように）
        if(m_next >= m_steps.size() || m_steps[m_next].at > m_time) {
            return;
        }
        const Step&   step    = m_steps[m_next++];
        int           count   = 0;
        SDL_Window**  windows = SDL_GetWindows(&count);
        const SDL_WindowID id = count > 0 ? SDL_GetWindowID(windows[0]) : 0;
        SDL_free(windows);

        SDL_Event event{};
        if(step.key != 0) {
            if(step.phase == 0) {
                return;
            }
            event.type         = step.phase == 1 ? SDL_EVENT_KEY_DOWN : SDL_EVENT_KEY_UP;
            event.key.windowID = id;
            event.key.key      = static_cast<SDL_Keycode>(step.key);
            event.key.scancode = SDL_GetScancodeFromKey(event.key.key, nullptr);
            event.key.down     = step.phase == 1;
            SDL_PushEvent(&event);
            if(step.phase == 2) {
                Tsukino::Core::Log::Info(std::string("Key: ") + SDL_GetKeyName(event.key.key));
            }
            return;
        }
        if(step.phase == 0) {
            event.type            = SDL_EVENT_MOUSE_MOTION;
            event.motion.windowID = id;
            event.motion.x        = step.x;
            event.motion.y        = step.y;
        } else {
            event.type            = step.phase == 1 ? SDL_EVENT_MOUSE_BUTTON_DOWN : SDL_EVENT_MOUSE_BUTTON_UP;
            event.button.windowID = id;
            event.button.button   = SDL_BUTTON_LEFT;
            event.button.down     = step.phase == 1;
            event.button.clicks   = 1;
            event.button.x        = step.x;
            event.button.y        = step.y;
        }
        SDL_PushEvent(&event);
        if(step.phase == 2) {
            Tsukino::Core::Log::Info("Click: " + std::to_string(static_cast<int>(step.x)) + "," + std::to_string(static_cast<int>(step.y)));
        }
    }
}    // namespace Mahjong::Debug
