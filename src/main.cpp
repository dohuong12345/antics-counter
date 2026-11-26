#include <Geode/Geode.hpp>
#include <Geode/modify/GJBaseGameLayer.hpp>
#include <Geode/modify/PauseLayer.hpp>
#include <Geode/modify/PlayLayer.hpp>

#include "Engine.hpp"
#include "UI.hpp"

using namespace geode::prelude;

// Adds the "Window Counter" button to the pause menu.
class $modify(WCPauseLayer, PauseLayer) {
    void customSetup() {
        PauseLayer::customSetup();
        if (Engine::get().active()) return;

        auto win = CCDirector::get()->getWinSize();
        auto menu = CCMenu::create();
        menu->setPosition({0.f, 0.f});

        auto spr = ButtonSprite::create("Window Counter");
        spr->setScale(0.7f);
        auto btn = CCMenuItemSpriteExtra::create(spr, this, menu_selector(WCPauseLayer::onWindowCounter));
        btn->setPosition({win.width - 95.f, 28.f});
        menu->addChild(btn);
        this->addChild(menu);
    }

    void onWindowCounter(CCObject*) {
        if (auto picker = MacroPicker::create(this)) picker->show();
    }
};

// Feeds the (possibly shifted) macro inputs into the game, one tick at a time.
class $modify(WCBaseGameLayer, GJBaseGameLayer) {
    void processCommands(float dt, bool isHalfTick, bool isLastTick) {
        Engine::get().injectInputs(this);
        GJBaseGameLayer::processCommands(dt, isHalfTick, isLastTick);
    }
};

// Turns deaths into "this shifted click failed" results instead of real deaths.
class $modify(WCPlayLayer, PlayLayer) {
    void destroyPlayer(PlayerObject* player, GameObject* object) {
        if (Engine::get().onDeath(this)) return;
        PlayLayer::destroyPlayer(player, object);
    }

    void levelComplete() {
        if (Engine::get().onComplete(this)) return;
        PlayLayer::levelComplete();
    }

    void onQuit() {
        Engine::get().stop(false);
        PlayLayer::onQuit();
    }
};
