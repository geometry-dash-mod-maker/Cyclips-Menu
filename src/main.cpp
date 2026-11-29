#include <Geode/Geode.hpp>
#include <Geode/ui/GeodeUI.hpp>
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
		openSettingsPopup(Mod::get(), false);
	}
};

// ---------- hotkey: press 1 to open the menu ----------

class $modify(CCKeyboardDispatcher) {
	bool dispatchKeyboardMSG(enumKeyCodes key, bool isKeyDown, bool isKeyRepeat, double timestamp) {
		if (isKeyDown && !isKeyRepeat && key == enumKeyCodes::KEY_One) {
			openSettingsPopup(Mod::get(), false);
			return true; // swallow the key press
		}
		return CCKeyboardDispatcher::dispatchKeyboardMSG(key, isKeyDown, isKeyRepeat, timestamp);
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
			Mod::get()->getSettingValue
