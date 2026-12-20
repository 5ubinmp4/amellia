#pragma once

#include <Geode/Geode.hpp>
#include <string>
#include <vector>

using namespace geode::prelude;

/**
 * The main Amellia control panel popup.
 *
 * Shown when the user clicks the "Amellia" button on the pause menu.
 * Contains: Record / Play / Stop buttons, a macro name text input,
 * Save / Load buttons, and a live status display.
 */
class AmelliaPanel : public CCLayer {
public:
    static AmelliaPanel* create();

    bool init() override;
    void onEnter() override;
    void onExit() override;
    void keyBackClicked() override;
    void registerWithTouchDispatcher() override;
    bool ccTouchBegan(CCTouch* touch, CCEvent* event) override;

    /// Periodically refresh the status label (called via schedule)
    void updateStatus(float dt);

    // Button callbacks
    void onRecord(CCObject* sender);
    void onPlay(CCObject* sender);
    void onStop(CCObject* sender);
    void onSave(CCObject* sender);
    void onLoad(CCObject* sender);
    void onClose(CCObject* sender);

    /// Add this panel to the running scene
    void show();

private:
    CCLabelBMFont* m_statusLabel = nullptr;
    CCTextInputNode* m_nameInput = nullptr;
};

/**
 * Popup that lists all saved macros and lets the user pick one to load.
 */
class AmelliaLoadPopup : public CCLayer {
public:
    static AmelliaLoadPopup* create();

    bool init() override;
    void onEnter() override;
    void keyBackClicked() override;
    void registerWithTouchDispatcher() override;
    bool ccTouchBegan(CCTouch* touch, CCEvent* event) override;

    void onClose(CCObject* sender);
    void onMacroSelected(CCObject* sender);
    void show();

private:
    CCMenu* m_listMenu = nullptr;
    std::vector<std::string> m_savedMacros;
};
