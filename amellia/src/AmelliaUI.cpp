#include "include/AmelliaUI.hpp"
#include "include/Amellia.hpp"

using namespace geode::prelude;

// ============================================================================
//  AmelliaPanel — Main control panel
// ============================================================================

AmelliaPanel* AmelliaPanel::create() {
    auto ret = new AmelliaPanel();
    if (ret->init()) {
        ret->autorelease();
        return ret;
    }
    delete ret;
    return nullptr;
}

bool AmelliaPanel::init() {
    if (!CCLayer::init()) return false;

    auto winSize = CCDirector::sharedDirector()->getWinSize();
    auto center = ccp(winSize.width / 2, winSize.height / 2);

    // Semi-transparent dark overlay
    auto overlay = CCLayerColor::create(ccc4(0, 0, 0, 125), winSize.width, winSize.height);
    overlay->setPosition(0, 0);
    this->addChild(overlay);

    // Panel background (9-slice scaled sprite)
    auto panel = CCScale9Sprite::create("GJ_dialogBg_001.png");
    panel->setContentSize({360, 340});
    panel->setPosition(center);
    this->addChild(panel);

    // Title
    auto title = CCLabelBMFont::create("Amellia", "goldFont.fnt");
    title->setPosition(center.x, center.y + 140);
    this->addChild(title);

    // Subtitle
    auto subtitle = CCLabelBMFont::create("Macro Bot", "chatFont.fnt");
    subtitle->setPosition(center.x, center.y + 120);
    subtitle->setScale(0.7f);
    subtitle->setColor(ccc3(150, 150, 150));
    this->addChild(subtitle);

    // Status label (updated periodically)
    m_statusLabel = CCLabelBMFont::create("", "chatFont.fnt");
    m_statusLabel->setPosition(center.x, center.y + 88);
    m_statusLabel->setScale(0.75f);
    this->addChild(m_statusLabel);

    // ===== Buttons =====
    auto menu = CCMenu::create();
    menu->setPosition(center.x, center.y);
    this->addChild(menu);

    // Row 1: Record | Play | Stop
    auto recordBtn = CCMenuItemSpriteExtra::create(
        ButtonSprite::create("Record"),
        this,
        menu_selector(AmelliaPanel::onRecord)
    );
    recordBtn->setPosition(-100, 35);
    menu->addChild(recordBtn);

    auto playBtn = CCMenuItemSpriteExtra::create(
        ButtonSprite::create("Play"),
        this,
        menu_selector(AmelliaPanel::onPlay)
    );
    playBtn->setPosition(0, 35);
    menu->addChild(playBtn);

    auto stopBtn = CCMenuItemSpriteExtra::create(
        ButtonSprite::create("Stop"),
        this,
        menu_selector(AmelliaPanel::onStop)
    );
    stopBtn->setPosition(100, 35);
    menu->addChild(stopBtn);

    // Row 2: Save | Load
    auto saveBtn = CCMenuItemSpriteExtra::create(
        ButtonSprite::create("Save"),
        this,
        menu_selector(AmelliaPanel::onSave)
    );
    saveBtn->setPosition(-55, -30);
    menu->addChild(saveBtn);

    auto loadBtn = CCMenuItemSpriteExtra::create(
        ButtonSprite::create("Load"),
        this,
        menu_selector(AmelliaPanel::onLoad)
    );
    loadBtn->setPosition(55, -30);
    menu->addChild(loadBtn);

    // Macro name text input
    // NOTE: CCTextInputNode::create signature may vary by GD version.
    // The overload used here is: create(width, height, caption, font)
    // If compilation fails, try: create(caption, font, width, 0)
    m_nameInput = CCTextInputNode::create(220.0f, 30.0f, "Macro name...", "chatFont.fnt");
    m_nameInput->setPosition(center.x, center.y - 80);
    m_nameInput->setAnchorPoint({0.5f, 0.5f});
    m_nameInput->setMaxLabelWidth(220.0f);
    m_nameInput->setAllowedChars("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_ -");
    this->addChild(m_nameInput);

    // Close button
    auto closeBtn = CCMenuItemSpriteExtra::create(
        ButtonSprite::create("Close"),
        this,
        menu_selector(AmelliaPanel::onClose)
    );
    closeBtn->setPosition(0, -130);
    menu->addChild(closeBtn);

    // Schedule periodic status updates (10 Hz)
    this->schedule(schedule_selector(AmelliaPanel::updateStatus), 0.1f);

    return true;
}

void AmelliaPanel::onEnter() {
    CCLayer::onEnter();
    setTouchEnabled(true);
    setKeypadEnabled(true);
}

void AmelliaPanel::onExit() {
    CCLayer::onExit();
    this->unschedule(schedule_selector(AmelliaPanel::updateStatus));
}

void AmelliaPanel::registerWithTouchDispatcher() {
    CCDirector::sharedDirector()->getTouchDispatcher()->addTargetedDelegate(this, -140, true);
}

bool AmelliaPanel::ccTouchBegan(CCTouch*, CCEvent*) {
    return true; // Swallow all touches
}

void AmelliaPanel::keyBackClicked() {
    onClose(nullptr);
}

void AmelliaPanel::updateStatus(float) {
    auto amellia = Amellia::get();

    const char* modeStr = "IDLE";
    ccColor3B color = ccc3(180, 180, 180);

    if (amellia->isRecording()) {
        modeStr = "RECORDING";
        color = ccc3(255, 80, 80);
    } else if (amellia->isPlaying()) {
        modeStr = "PLAYING";
        color = ccc3(80, 255, 80);
    }

    m_statusLabel->setString(fmt::format(
        "Mode: {} | Frame: {} | Actions: {}",
        modeStr, amellia->getCurrentFrame(), amellia->getActionCount()
    ).c_str());
    m_statusLabel->setColor(color);
}

void AmelliaPanel::onRecord(CCObject*) {
    auto amellia = Amellia::get();

    if (amellia->isRecording()) {
        // Already recording → stop
        amellia->stopRecording();
    } else {
        // Switch from playback if needed, then start recording
        if (amellia->isPlaying()) amellia->stopPlayback();
        amellia->startRecording();
    }

    // Close the panel so the user can play
    onClose(nullptr);
}

void AmelliaPanel::onPlay(CCObject*) {
    auto amellia = Amellia::get();

    if (amellia->isPlaying()) {
        // Already playing → stop
        amellia->stopPlayback();
    } else {
        // Switch from recording if needed, then start playback
        if (amellia->isRecording()) amellia->stopRecording();
        amellia->startPlayback();
    }

    onClose(nullptr);
}

void AmelliaPanel::onStop(CCObject*) {
    Amellia::get()->stopAll();
}

void AmelliaPanel::onSave(CCObject*) {
    std::string name = m_nameInput ? m_nameInput->getString() : "";
    if (name.empty()) name = "macro";

    if (Amellia::get()->saveMacro(name)) {
        Notification::create("Macro saved: " + name, NotificationIcon::Success, 2.0f)->show();
    } else {
        Notification::create("Failed to save macro!", NotificationIcon::Error, 2.0f)->show();
    }
}

void AmelliaPanel::onLoad(CCObject*) {
    AmelliaLoadPopup::create()->show();
}

void AmelliaPanel::onClose(CCObject*) {
    this->removeFromParent();
}

void AmelliaPanel::show() {
    auto scene = CCDirector::sharedDirector()->getRunningScene();
    if (scene) {
        scene->addChild(this, 1000);
    }
}

// ============================================================================
//  AmelliaLoadPopup — Macro selection list
// ============================================================================

AmelliaLoadPopup* AmelliaLoadPopup::create() {
    auto ret = new AmelliaLoadPopup();
    if (ret->init()) {
        ret->autorelease();
        return ret;
    }
    delete ret;
    return nullptr;
}

bool AmelliaLoadPopup::init() {
    if (!CCLayer::init()) return false;

    auto winSize = CCDirector::sharedDirector()->getWinSize();
    auto center = ccp(winSize.width / 2, winSize.height / 2);

    // Overlay
    auto overlay = CCLayerColor::create(ccc4(0, 0, 0, 125), winSize.width, winSize.height);
    this->addChild(overlay);

    // Panel
    auto panel = CCScale9Sprite::create("GJ_dialogBg_001.png");
    panel->setContentSize({300, 380});
    panel->setPosition(center);
    this->addChild(panel);

    // Title
    auto title = CCLabelBMFont::create("Load Macro", "goldFont.fnt");
    title->setPosition(center.x, center.y + 155);
    this->addChild(title);

    // List menu (absolute positioning)
    m_listMenu = CCMenu::create();
    m_listMenu->setPosition({0, 0});
    this->addChild(m_listMenu);

    // Fetch saved macros
    m_savedMacros = Amellia::get()->getSavedMacros();

    if (m_savedMacros.empty()) {
        auto emptyLabel = CCLabelBMFont::create("No saved macros found", "chatFont.fnt");
        emptyLabel->setPosition(center);
        emptyLabel->setScale(0.8f);
        emptyLabel->setColor(ccc3(150, 150, 150));
        this->addChild(emptyLabel);
    } else {
        // Create a button for each saved macro
        float yPos = center.y + 110;
        float step = 40.0f;

        // Limit to 7 visible macros to fit the panel
        int count = std::min((int)m_savedMacros.size(), 7);

        for (int i = 0; i < count; i++) {
            auto btn = CCMenuItemSpriteExtra::create(
                ButtonSprite::create(m_savedMacros[i].c_str()),
                this,
                menu_selector(AmelliaLoadPopup::onMacroSelected)
            );
            btn->setPosition(center.x, yPos);
            btn->setTag(i);
            m_listMenu->addChild(btn);
            yPos -= step;
        }

        if ((int)m_savedMacros.size() > 7) {
            auto moreLabel = CCLabelBMFont::create(
                ("...and " + std::to_string(m_savedMacros.size() - 7) + " more").c_str(),
                "chatFont.fnt"
            );
            moreLabel->setPosition(center.x, yPos);
            moreLabel->setScale(0.7f);
            moreLabel->setColor(ccc3(150, 150, 150));
            this->addChild(moreLabel);
        }
    }

    // Close button
    auto closeBtn = CCMenuItemSpriteExtra::create(
        ButtonSprite::create("Close"),
        this,
        menu_selector(AmelliaLoadPopup::onClose)
    );
    closeBtn->setPosition(center.x, center.y - 155);

    auto closeMenu = CCMenu::create();
    closeMenu->setPosition({0, 0});
    closeMenu->addChild(closeBtn);
    this->addChild(closeMenu);

    return true;
}

void AmelliaLoadPopup::onEnter() {
    CCLayer::onEnter();
    setTouchEnabled(true);
    setKeypadEnabled(true);
}

void AmelliaLoadPopup::registerWithTouchDispatcher() {
    CCDirector::sharedDirector()->getTouchDispatcher()->addTargetedDelegate(this, -150, true);
}

bool AmelliaLoadPopup::ccTouchBegan(CCTouch*, CCEvent*) {
    return true;
}

void AmelliaLoadPopup::keyBackClicked() {
    onClose(nullptr);
}

void AmelliaLoadPopup::onClose(CCObject*) {
    this->removeFromParent();
}

void AmelliaLoadPopup::onMacroSelected(CCObject* sender) {
    auto node = static_cast<CCNode*>(sender);
    int index = node->getTag();

    if (index >= 0 && index < (int)m_savedMacros.size()) {
        const std::string& name = m_savedMacros[index];

        if (Amellia::get()->loadMacro(name)) {
            Notification::create("Macro loaded: " + name, NotificationIcon::Success, 2.0f)->show();
        } else {
            Notification::create("Failed to load macro!", NotificationIcon::Error, 2.0f)->show();
        }
    }

    onClose(nullptr);
}

void AmelliaLoadPopup::show() {
    auto scene = CCDirector::sharedDirector()->getRunningScene();
    if (scene) {
        scene->addChild(this, 1001);
    }
}
