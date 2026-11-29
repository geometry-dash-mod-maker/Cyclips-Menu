
#include <Geode/Geode.hpp>
#include <Geode/ui/GeodeUI.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/PauseLayer.hpp>
#include <Geode/modify/MenuLayer.hpp>
#include <Geode/modify/GameManager.hpp>
#include <Geode/modify/CCKeyboardDispatcher.hpp>

using namespace geode::prelude;

// ---------- helpers ----------

static bool getBool(char const* key) {
    return Mod::get()->getSettingValue<bool>(key);
}

static double getSpeed() {
    if (!getBool("speed-enabled")) return 1.0;
    return Mod::get()->getSettingValue<double>("speed");
}

static int getFps() {
    int64_t v = Mod::get()->getSettingValue<int64_t>("fps");
    if (v < 30) v = 30;
    return static_cast<int>(v);
}

static bool isCheating() {
    return getBool("noclip") || getSpeed() != 1.0;
}

static void applySpeed() {
    CCDirector::get()->getScheduler()->setTimeScale(
        static_cast<float>(getSpeed())
    );
}

static void applyFps() {
    if (!getBool("fps-enabled")) return;

    int fps = getFps();
    auto gm = GameManager::get();

    gm->m_customFPSTarget = static_cast<float>(fps);
    gm->setGameVariable("0116", true);
    CCApplication::get()->setAnimationInterval(1.0 / fps);
}

// ---------- settings listeners ----------

$on_mod(Loaded) {
    listenForSettingChanges<bool>("speed-enabled", [](bool) {
        applySpeed();
    });

    listenForSettingChanges<double>("speed", [](double) {
        applySpeed();
    });

    listenForSettingChanges<bool>("fps-enabled", [](bool) {
        applyFps();
    });

    listenForSettingChanges<int64_t>("fps", [](int64_t) {
        applyFps();
    });
}

// ---------- main menu ----------

class $modify(MenuLayer) {
    bool init() {
        if (!MenuLayer::init()) return false;

        applyFps();
        return true;
    }
};

// ---------- pause menu button ----------

class $modify(ModMenuPause, PauseLayer) {
    void customSetup() {
        PauseLayer::customSetup();

        auto spr = ButtonSprite::create(
            "Mods", 40, true,
            "bigFont.fnt", "GJ_button_04.png", 30.f, .6f
        );

        auto btn = CCMenuItemSpriteExtra::create(
            spr, this, menu_selector(ModMenuPause::onModMenu)
        );

        auto menu = CCMenu::create();
        menu->addChild(btn);

        auto win = CCDirector::get()->getWinSize();
        menu->setPosition({win.width - 40.f, 25.f});

        this->addChild(menu);
    }

    void onModMenu(CCObject*) {
        openSettingsPopup(Mod::get(), false);
    }
};

// ---------- keyboard shortcut ----------

class $modify(CCKeyboardDispatcher) {
    bool dispatchKeyboardMSG(
        enumKeyCodes key,
        bool isKeyDown,
        bool isKeyRepeat,
        double timestamp
    ) {
        if (
            isKeyDown &&
            !isKeyRepeat &&
            key == enumKeyCodes::KEY_One
        ) {
            openSettingsPopup(Mod::get(), false);
            return true;
        }

        return CCKeyboardDispatcher::dispatchKeyboardMSG(
            key, isKeyDown, isKeyRepeat, timestamp
        );
    }
};

// ---------- gameplay modifications ----------

class $modify(SpeedPlayLayer, PlayLayer) {
    struct Fields {
        bool cheated = false;
    };

    bool init(
        GJGameLevel* level,
        bool useReplay,
        bool dontCreateObjects
    ) {
        if (!PlayLayer::init(level, useReplay, dontCreateObjects))
            return false;

        applySpeed();
        applyFps();
        return true;
    }

    void update(float dt) {
        PlayLayer::update(dt);

        if (isCheating()) {
            m_fields->cheated = true;
        }
    }

    void resetLevel() {
        PlayLayer::resetLevel();
        m_fields->cheated = false;
    }

    void onQuit() {
        CCDirector::get()->getScheduler()->setTimeScale(1.f);
        PlayLayer::onQuit();
    }

    void destroyPlayer(PlayerObject* player, GameObject* obj) {
        if (getBool("noclip")) {
            m_fields->cheated = true;
            return;
        }

        PlayLayer::destroyPlayer(player, obj);
    }

    void levelComplete() {
        bool cheating = m_fields->cheated || isCheating();

        if (getBool("safe-mode") && cheating) {
            // Safe mode: do not alter the completion flow here.
            // A verified save-protection implementation is still needed.
        }

        CCDirector::get()->getScheduler()->setTimeScale(1.f);
        PlayLayer::levelComplete();
    }
};
