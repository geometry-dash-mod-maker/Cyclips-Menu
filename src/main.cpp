#include <Geode/Geode.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/PauseLayer.hpp>
#include <Geode/modify/MenuLayer.hpp>
#include <Geode/modify/GameManager.hpp>
#include <Geode/modify/GameStatsManager.hpp>
#include <Geode/modify/CCKeyboardDispatcher.hpp>

using namespace geode::prelude;

// ---------- helpers ----------

static bool getBool(char const* key) {
	return Mod::get()->getSettingValue<bool>(key);
}

static void applySpeed() {
	float scale = 1.f;
	if (getBool("speed-enabled")) {
		scale = static_cast<float>(Mod::get()->getSettingValue<double>("speed"));
	}
	CCDirector::get()->getScheduler()->setTimeScale(scale);
}

static void applyFps() {
	if (!getBool("fps-enabled")) return;
	int fps = static_cast<int>(Mod::get()->getSettingValue<int64_t>("fps"));
	if (fps < 30) fps = 30;

	auto gm = GameManager::get();
	gm->m_customFPSTarget = static_cast<float>(fps);
	gm->setGameVariable("0116", true); // "Use custom FPS target"
	CCApplication::get()->setAnimationInterval(1.0 / fps);
}

$on_mod(Loaded) {
	listenForSettingChanges<bool>("speed-enabled", [](bool) { applySpeed(); });
	listenForSettingChanges<double>("speed", [](double) { applySpeed(); });
	listenForSettingChanges<bool>("fps-enabled", [](bool) { applyFps(); });
	listenForSettingChanges<int64_t>("fps", [](int64_t) { applyFps(); });
}

// ---------- in-game menu buttons ----------

class $modify(MenuLayer) {
	bool init() {
		if (!MenuLayer::init()) return false;
		applyFps();
		return true;
	}
};

class $modify(ModMenuPause, PauseLayer) {
	void customSetup() {
		PauseLayer::customSetup();

		auto spr = ButtonSprite::create("Mods", 40, true, "bigFont.fnt", "GJ_button_04.png", 30.f, .6f);
		auto btn = CCMenuItemSpriteExtra::create(spr, this, menu_selector(ModMenuPause::onModMenu));
		auto menu = CCMenu::create();
		menu->addChild(btn);
		auto win = CCDirector::get()->getWinSize();
		menu->setPosition({ win.width - 40.f, 25.f });
		this->addChild(menu);
	}

	void onModMenu(CCObject*) {
		// Opens this mod's settings, which is the menu.
		// If your Geode version wants a second arg, use openSettingsPopup(Mod::get(), false).
		openSettingsPopup(Mod::get());
	}
};

// ---------- hotkey: press 1 to open the menu ----------

class $modify(CCKeyboardDispatcher) {
	// If this fails to compile, your Geode version uses the other signature:
	// bool dispatchKeyboardMSG(enumKeyCodes key, bool down, bool isKeyRepeat, double timestamp)
	bool dispatchKeyboardMSG(enumKeyCodes key, bool down, bool isKeyRepeat) {
		if (down && !isKeyRepeat && key == enumKeyCodes::KEY_One) {
			openSettingsPopup(Mod::get());
			return true; // swallow the key press
		}
		return CCKeyboardDispatcher::dispatchKeyboardMSG(key, down, isKeyRepeat);
	}
};

// ---------- speedhack ----------

class $modify(SpeedPlayLayer, PlayLayer) {
	struct Fields {
		bool cheated = false;
	};

	bool init(GJGameLevel* level, bool useReplay, bool dontCreateObjects) {
		if (!PlayLayer::init(level, useReplay, dontCreateObjects)) return false;
		applySpeed();
		applyFps();
		return true;
	}

	void update(float dt) {
		PlayLayer::update(dt);
		if (getBool("speed-enabled") &&
			Mod::get()->getSettingValue<double>("speed") != 1.0) {
			m_fields->cheated = true;
		}
	}

	void resetLevel() {
		PlayLayer::resetLevel();
		m_fields->cheated = false; // fresh attempt, fresh flag
	}

	void onQuit() {
		CCDirector::get()->getScheduler()->setTimeScale(1.f); // never leak speed into menus
		PlayLayer::onQuit();
	}

	// ---------- noclip ----------
	void destroyPlayer(PlayerObject* player, GameObject* obj) {
		if (obj == m_anticheatSpike) {
			PlayLayer::destroyPlayer(player, obj);
			return;
		}
		if (getBool("noclip")) {
			m_fields->cheated = true;
			return;
		}
		PlayLayer::destroyPlayer(player, obj);
	}

	// ---------- safe mode ----------
	void levelComplete() {
		bool cheating = m_fields->cheated || getBool("noclip") ||
			(getBool("speed-enabled") && Mod::get()->getSettingValue<double>("speed") != 1.0);

		if (getBool("safe-mode") && cheating) {
			// Test mode: the completion is not saved or submitted.
			bool old = m_isTestMode;
			m_isTestMode = true;
			PlayLayer::levelComplete();
			m_isTestMode = old;

			Notification::create("Safe mode: completion not saved", NotificationIcon::Warning)->show();
			return;
		}
		PlayLayer::levelComplete();
	}
};

// ---------- unlock all icons / colors ----------

class $modify(GameManager) {
	bool isIconUnlocked(int id, IconType type) {
		if (getBool("unlock-all")) return true;
		return GameManager::isIconUnlocked(id, type);
	}

	bool isColorUnlocked(int id, UnlockType type) {
		if (getBool("unlock-all")) return true;
		return GameManager::isColorUnlocked(id, type);
	}
};

class $modify(GameStatsManager) {
	bool isItemUnlocked(UnlockType type, int id) {
		if (getBool("unlock-all")) return true;
		return GameStatsManager::isItemUnlocked(type, id);
	}
};
