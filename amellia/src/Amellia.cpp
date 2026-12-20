#include "include/Amellia.hpp"

using namespace geode::prelude;

// ============================================================================
//  Singleton
// ============================================================================

Amellia* Amellia::get() {
    static Amellia instance;
    return &instance;
}

fs::path Amellia::getMacrosDir() const {
    return Mod::get()->getSaveDir() / "macros";
}

// ============================================================================
//  Recording
// ============================================================================

void Amellia::startRecording() {
    m_macro.clear();
    m_mode = AmelliaMode::Recording;
    m_currentFrame = 0;
    m_playbackIndex = 0;
    m_manualReset = true;

    // Capture level metadata for the macro file.
    // On GD 2.209, m_levelID is a geode::SeedValueRSV which has an implicit
    // operator int(), so the assignment below works directly.
    auto pl = PlayLayer::get();
    if (pl && pl->m_level) {
        m_macro.levelName = pl->m_level->m_levelName;
        m_macro.levelID = pl->m_level->m_levelID;
    }

    // Restart the level so recording starts from frame 0
    if (pl) {
        pl->resetLevel();
    }

    Notification::create("Recording started", NotificationIcon::Success, 2.0f)->show();
}

void Amellia::stopRecording() {
    m_mode = AmelliaMode::Idle;
    Notification::create(
        fmt::format("Recording stopped. {} actions captured.", m_macro.actions.size()),
        NotificationIcon::Info, 2.0f
    )->show();
}

// ============================================================================
//  Playback
// ============================================================================

void Amellia::startPlayback() {
    if (m_macro.actions.empty()) {
        Notification::create("No macro to play! Record or load one first.", NotificationIcon::Error, 2.5f)->show();
        return;
    }

    m_mode = AmelliaMode::Playing;
    m_currentFrame = 0;
    m_playbackIndex = 0;
    m_manualReset = true;

    auto pl = PlayLayer::get();
    if (pl) {
        pl->resetLevel();
    }

    Notification::create("Playback started", NotificationIcon::Success, 2.0f)->show();
}

void Amellia::stopPlayback() {
    m_mode = AmelliaMode::Idle;
    Notification::create("Playback stopped", NotificationIcon::Info, 2.0f)->show();
}

void Amellia::stopAll() {
    if (m_mode != AmelliaMode::Idle) {
        m_mode = AmelliaMode::Idle;
    }
    m_currentFrame = 0;
    m_playbackIndex = 0;
    m_manualReset = false;
}

// ============================================================================
//  Frame tracking & playback logic
// ============================================================================

void Amellia::tickPlayback() {
    if (m_mode != AmelliaMode::Playing) return;

    auto pl = PlayLayer::get();
    if (!pl) return;

    // Apply all actions that should have happened by the current frame.
    // Using <= handles multiple actions occurring on the same frame.
    while (m_playbackIndex < m_macro.actions.size() &&
           m_macro.actions[m_playbackIndex].frame <= m_currentFrame) {

        const auto& action = m_macro.actions[m_playbackIndex];

        // Select the correct player object.
        // m_player1 / m_player2 live on GJBaseGameLayer (PlayLayer's base).
        PlayerObject* player = action.player2 ? pl->m_player2 : pl->m_player1;
        if (player) {
            auto btn = static_cast<PlayerButton>(action.button);
            if (action.press) {
                player->pushButton(btn);
            } else {
                player->releaseButton(btn);
            }
        }

        m_playbackIndex++;
    }
}

void Amellia::onFrameEnd() {
    m_currentFrame++;
}

void Amellia::onLevelReset() {
    m_currentFrame = 0;
    m_playbackIndex = 0;

    if (!m_manualReset) {
        // This was a death reset (not triggered by us)

        if (m_mode == AmelliaMode::Recording) {
            // Clear the macro for a fresh attempt
            m_macro.clear();
            auto pl = PlayLayer::get();
            if (pl && pl->m_level) {
                m_macro.levelName = pl->m_level->m_levelName;
                m_macro.levelID = pl->m_level->m_levelID;
            }
            Notification::create("Restarted - recording fresh attempt", NotificationIcon::Info, 1.5f)->show();
        }
        else if (m_mode == AmelliaMode::Playing) {
            bool autoRestart = Mod::get()->getSettingValue<bool>("auto-restart");
            if (!autoRestart) {
                m_mode = AmelliaMode::Idle;
                Notification::create("Playback stopped (player died)", NotificationIcon::Info, 2.0f)->show();
            }
            // If auto-restart is enabled, playback continues from frame 0
            // (m_currentFrame and m_playbackIndex are already reset above)
        }
    }

    m_manualReset = false;
}

void Amellia::onLevelComplete() {
    if (m_mode == AmelliaMode::Recording) {
        m_mode = AmelliaMode::Idle;
        Notification::create(
            fmt::format("Recording complete! {} actions in {} frames",
                m_macro.actions.size(), m_currentFrame),
            NotificationIcon::Success, 3.0f
        )->show();
    }
    else if (m_mode == AmelliaMode::Playing) {
        m_mode = AmelliaMode::Idle;
        Notification::create("Playback complete!", NotificationIcon::Success, 3.0f)->show();
    }
}

void Amellia::onLevelExit() {
    if (m_mode != AmelliaMode::Idle) {
        stopAll();
    }
}

// ============================================================================
//  Input recording
// ============================================================================

void Amellia::recordInput(int button, bool press, bool player2) {
    if (m_mode != AmelliaMode::Recording) return;

    m_macro.actions.push_back({
        m_currentFrame,
        button,
        press,
        player2
    });
}

// ============================================================================
//  Status display
// ============================================================================

void Amellia::updateStatusLabel(PlayLayer* pl) {
    bool showStatus = Mod::get()->getSettingValue<bool>("show-status");

    auto existing = pl->getChildByID("amellia-status"_spr);

    if (!showStatus) {
        if (existing) existing->setVisible(false);
        return;
    }

    auto label = static_cast<CCLabelBMFont*>(existing);
    if (!label) {
        // Lazily create the status label
        label = CCLabelBMFont::create("", "chatFont.fnt");
        label->setID("amellia-status"_spr);
        label->setAnchorPoint({0, 0});
        label->setPosition({10, 10});
        // Float settings are read as double on Geode v6
        label->setScale(static_cast<float>(Mod::get()->getSettingValue<double>("status-scale")));
        pl->addChild(label, 1000);
    }

    // Determine display text and color based on mode
    const char* modeStr;
    ccColor3B color;

    switch (m_mode) {
        case AmelliaMode::Recording:
            modeStr = "REC";
            color = ccc3(255, 80, 80);   // Red
            break;
        case AmelliaMode::Playing:
            modeStr = "PLAY";
            color = ccc3(80, 255, 80);   // Green
            break;
        default:
            modeStr = "IDLE";
            color = ccc3(180, 180, 180); // Gray
            break;
    }

    label->setVisible(true);
    label->setColor(color);
    label->setString(fmt::format(
        "Amellia | {} | Frame: {} | Actions: {}",
        modeStr, m_currentFrame, m_macro.actions.size()
    ).c_str());
}

// ============================================================================
//  Macro file management
// ============================================================================

bool Amellia::saveMacro(const std::string& name) {
    auto dir = getMacrosDir();
    if (!fs::exists(dir)) {
        std::error_code ec;
        fs::create_directories(dir, ec);
        if (ec) return false;
    }

    auto path = dir / (name + ".amellia");
    return m_macro.saveToFile(path.string());
}

bool Amellia::loadMacro(const std::string& name) {
    auto path = getMacrosDir() / (name + ".amellia");

    if (!fs::exists(path)) return false;

    bool success = m_macro.loadFromFile(path.string());
    if (success) {
        m_playbackIndex = 0;
    }
    return success;
}

std::vector<std::string> Amellia::getSavedMacros() const {
    std::vector<std::string> result;
    auto dir = getMacrosDir();

    if (!fs::exists(dir)) return result;

    std::error_code ec;
    for (const auto& entry : fs::directory_iterator(dir, ec)) {
        if (entry.path().extension() == ".amellia") {
            result.push_back(entry.path().stem().string());
        }
    }

    return result;
}
