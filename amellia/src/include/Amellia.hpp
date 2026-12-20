#pragma once

#include <Geode/Geode.hpp>
#include "Macro.hpp"
#include <filesystem>
#include <string>
#include <vector>

using namespace geode::prelude;

namespace fs = std::filesystem;

/// Operating mode of the Amellia macro engine
enum class AmelliaMode {
    Idle,       ///< Not recording or playing
    Recording,  ///< Currently capturing player inputs
    Playing     ///< Currently replaying a recorded macro
};

/**
 * Amellia — the core macro engine singleton.
 *
 * Manages recording, playback, frame counting, and macro file I/O.
 * Hooks in main.cpp call into this class to coordinate all functionality.
 */
class Amellia {
public:
    /// Get the singleton instance
    static Amellia* get();

    // ===== Recording =====
    void startRecording();
    void stopRecording();

    // ===== Playback =====
    void startPlayback();
    void stopPlayback();

    /// Stop all active modes (recording or playback)
    void stopAll();

    // ===== Frame tracking (called from PlayLayer hooks) =====

    /// Apply any pending playback actions for the current frame.
    /// Called BEFORE PlayLayer::update so inputs are processed in the same tick.
    void tickPlayback();

    /// Increment the frame counter. Called AFTER PlayLayer::update.
    void onFrameEnd();

    /// Called when the level is reset (death, restart, or manual).
    void onLevelReset();

    /// Called when the level is completed.
    void onLevelComplete();

    /// Called when the player exits the level.
    void onLevelExit();

    // ===== Input recording (called from PlayerObject hooks) =====

    /// Record a button press or release
    void recordInput(int button, bool press, bool player2);

    // ===== Status display =====

    /// Update or create the on-screen status label on the PlayLayer
    void updateStatusLabel(PlayLayer* pl);

    // ===== Macro file management =====

    /// Save the current macro with the given name
    bool saveMacro(const std::string& name);

    /// Load a macro by name
    bool loadMacro(const std::string& name);

    /// List all saved macro names
    std::vector<std::string> getSavedMacros() const;

    // ===== Getters =====
    AmelliaMode getMode() const { return m_mode; }
    uint32_t getCurrentFrame() const { return m_currentFrame; }
    size_t getActionCount() const { return m_macro.actions.size(); }
    bool isRecording() const { return m_mode == AmelliaMode::Recording; }
    bool isPlaying() const { return m_mode == AmelliaMode::Playing; }
    bool isIdle() const { return m_mode == AmelliaMode::Idle; }
    const Macro& getMacro() const { return m_macro; }

private:
    Amellia() = default;

    AmelliaMode m_mode = AmelliaMode::Idle;
    Macro m_macro;
    uint32_t m_currentFrame = 0;
    size_t m_playbackIndex = 0;

    /// Flag set when WE trigger a reset (via startRecording/startPlayback)
    /// to distinguish our reset from a death reset.
    bool m_manualReset = false;

    /// Get the directory where macros are saved
    fs::path getMacrosDir() const;
};
