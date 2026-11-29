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
	CCDirector::get()->getScheduler()->setTimeScale(static_cast<float>(getSpeed()));
}

static void applyFps() {
	if (!getBool("fps-enabled")) return;
	int fps = getFps();
	auto gm = GameManager::get();
	gm->m_customFPSTarget = static_cast<float>(fps);
	gm->setGameVariable("0116", true);
	CCApplication::get()->setAnimationInterval(1.0 / fps);
}

$on_mod(Loaded) {
	listenForSettingChanges<bool>("speed-enabled", [](bool) { applySpeed(); });
	listenForSettingChanges<double>("speed", [](double) { applySpeed(); });
	listenForSettingChanges<bool>("fps-enabled", [](bool) { applyFps(); });
	listenForSettingChanges<int64_t>("fps", [](int64_t) { applyFps(); });
}

// ---------- menu button ----------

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

	void onModMenu(CCObject*)
