#include <Geode/Geode.hpp>
#include "include/Amellia.hpp"
#include "include/AmelliaUI.hpp"

using namespace geode::prelude;

$execute {
    log::info("Amellia macro bot v1.0.0 loaded (Geode 6.1.0 / GD 2.209)");
}

// ============================================================================
//  GJBaseGameLayer Hooks
//
//  update() and resetLevel() are defined on GJBaseGameLayer (the common base
//  of PlayLayer and LevelEditorLayer). PlayLayer inherits them WITHOUT
//  overriding, so we must hook them here and filter to the active PlayLayer
//  via `this == PlayLayer::get()` (GJBaseGameLayer is PlayLayer's first base,
//  so the pointer compares equal).
// ============================================================================

class $modify(GJBaseGameLayer) {
    void update(float dt) {
        // Inject playback inputs BEFORE the game update so they are processed
        // in the same physics tick as during recording.
        if (this == PlayLayer::get()) {
            Amellia::get()->tickPlayback();
        }

        GJBaseGameLayer::update(dt);

        if (this == PlayLayer::get()) {
            Amellia::get()->onFrameEnd();
            Amellia::get()->updateStatusLabel(static_cast<PlayLayer*>(this));
        }
    }

    void resetLevel() {
        GJBaseGameLayer::resetLevel();
        if (this == PlayLayer::get()) {
            Amellia::get()->onLevelReset();
        }
    }
};

// ============================================================================
//  PlayLayer Hooks
//
//  levelComplete() and onExit() ARE overridden by PlayLayer, so they are
//  hooked directly here.
// ============================================================================

class $modify(PlayLayer) {
    void levelComplete() {
        PlayLayer::levelComplete();
        Amellia::get()->onLevelComplete();
    }

    void onExit() {
        PlayLayer::onExit();
        Amellia::get()->onLevelExit();
    }
};

// ============================================================================
//  PlayerObject Hooks
//
//  pushButton() and releaseButton() return bool on GD 2.209.
//  Player 1 vs Player 2 is determined by comparing `this` against
//  PlayLayer::m_player2 (m_player1 is the implicit other).
// ============================================================================

class $modify(PlayerObject) {
    bool pushButton(PlayerButton button) {
        bool ret = PlayerObject::pushButton(button);

        if (Amellia::get()->isRecording()) {
            auto pl = PlayLayer::get();
            bool isPlayer2 = pl && pl->m_player2 == this;
            Amellia::get()->recordInput(static_cast<int>(button), true, isPlayer2);
        }
        return ret;
    }

    bool releaseButton(PlayerButton button) {
        bool ret = PlayerObject::releaseButton(button);

        if (Amellia::get()->isRecording()) {
            auto pl = PlayLayer::get();
            bool isPlayer2 = pl && pl->m_player2 == this;
            Amellia::get()->recordInput(static_cast<int>(button), false, isPlayer2);
        }
        return ret;
    }
};

// ============================================================================
//  PauseLayer Hook
//
//  Adds an "Amellia" button to the pause menu that opens the control panel.
//  The modified class is named so menu_selector can reference its callback.
// ============================================================================

class $modify(AmelliaPauseLayer, PauseLayer) {
    void customSetup() {
        PauseLayer::customSetup();

        auto winSize = CCDirector::sharedDirector()->getWinSize();

        auto menu = CCMenu::create();
        menu->setPosition({0, 0});
        menu->setAnchorPoint({0, 0});
        this->addChild(menu, 10);

        auto btn = CCMenuItemSpriteExtra::create(
            ButtonSprite::create("Amellia"),
            this,
            menu_selector(AmelliaPauseLayer::onAmelliaButton)
        );
        btn->setID("amellia-button"_spr);
        btn->setPosition({winSize.width / 2 + 165, winSize.height / 2 - 130});
        menu->addChild(btn);
    }

    void onAmelliaButton(CCObject*) {
        AmelliaPanel::create()->show();
    }
};
