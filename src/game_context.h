#pragma once
#include "asset/asset_pak.h"
#include "constant/constant.h"
#include "manager/manager_audio.h"
#include "manager/manager_input.h"
#include "engine/engine_renderer.h"
#include "engine/engine_text.h"
#include "manager/manager_texture.h"
#include "factory/factory_font.h"
#include "manager/manager_time.h"
#include "manager/manager_event.h"

namespace rgp {
    class GameContext {
    public:
        GameContext() :
            m_pakFile(constant::pak::PAK_FILE),
            m_textEngine(m_rendererEngine),
            m_fontFactory(m_pakFile),
            m_textureManager(m_rendererEngine, m_pakFile),
            m_audioManager(m_pakFile) {}

        [[nodiscard]] auto getRendererEngine()  -> RendererEngine&  { return m_rendererEngine; }
        [[nodiscard]] auto getTextEngine()      -> TextEngine&      { return m_textEngine; }
        [[nodiscard]] auto getFontFactory()     -> FontFactory&     { return m_fontFactory; }
        [[nodiscard]] auto getAudioManager()    -> AudioManager&    { return m_audioManager; }
        [[nodiscard]] auto getTextureManager()  -> TextureManager&  { return m_textureManager; }
        [[nodiscard]] auto getInputManager()    -> InputManager&    { return m_inputManager; }
        [[nodiscard]] auto getTimeManager()     -> TimeManager&     { return m_timeManager; }
        [[nodiscard]] auto getEventManager()    -> EventManager&    { return m_eventManager; }

    private:
        // Declared first so it is destroyed last: streams opened from the pak
        // (fonts keep theirs until the font closes) view this file's buffer.
        PakFile         m_pakFile;
        RendererEngine  m_rendererEngine;
        TextEngine      m_textEngine;
        FontFactory     m_fontFactory;
        TextureManager  m_textureManager;
        InputManager    m_inputManager;
        AudioManager    m_audioManager;
        TimeManager     m_timeManager;
        EventManager    m_eventManager;
    };
}

