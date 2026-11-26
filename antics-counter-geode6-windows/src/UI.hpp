#pragma once

#include <Geode/Geode.hpp>
#include "Engine.hpp"
#include "Macro.hpp"

#include <string>
#include <utility>
#include <vector>

// Runs once per frame while counting (drives resets and the HUD).
class EngineDriver : public cocos2d::CCNode {
public:
    static EngineDriver* create();
    void update(float dt) override;
};

// The on-screen counter shown while counting.
class CounterHUD : public cocos2d::CCNode {
public:
    static CounterHUD* create();
    void setProgress(int done, int total, int trials, double etaSeconds);
    void showWindow(InputWindow const& w, int index, double fps);
    void onStop(cocos2d::CCObject*);

protected:
    bool init() override;
    void applySettings();

    cocos2d::CCLayerColor* m_bg = nullptr;
    cocos2d::CCLabelBMFont* m_title = nullptr;
    cocos2d::CCLabelBMFont* m_line = nullptr;
    cocos2d::CCLabelBMFont* m_eta = nullptr;
    cocos2d::CCNode* m_bar = nullptr;
};

// Shared look + behaviour for the popups (dark overlay, panel, close button).
class PanelLayer : public cocos2d::CCLayerColor {
public:
    void show();

protected:
    bool initPanel(char const* title, cocos2d::CCSize size);
    void registerWithTouchDispatcher() override;
    bool ccTouchBegan(cocos2d::CCTouch*, cocos2d::CCEvent*) override { return true; }
    void keyBackClicked() override;
    void onClose(cocos2d::CCObject*);

    cocos2d::CCSize m_panelSize;
    cocos2d::CCNode* m_panel = nullptr;
    cocos2d::CCMenu* m_menu = nullptr;
};

// Lets the player choose a macro from the mod's macros folder.
class MacroPicker : public PanelLayer {
public:
    static MacroPicker* create(PauseLayer* pause);

protected:
    bool init(PauseLayer* pause);
    void rebuild();
    void onPick(cocos2d::CCObject* sender);
    void onPage(cocos2d::CCObject* sender);
    void onOpenFolder(cocos2d::CCObject*);

    PauseLayer* m_pause = nullptr;
    std::vector<std::pair<std::string, asp::fs::Path>> m_files;
    size_t m_page = 0;
    cocos2d::CCNode* m_list = nullptr;
};

// Results list shown when counting finishes.
class ResultsLayer : public PanelLayer {
public:
    static ResultsLayer* create(Macro macro, std::vector<InputWindow> windows);

protected:
    bool init(Macro macro, std::vector<InputWindow> windows);
    void rebuild();
    void onPage(cocos2d::CCObject* sender);

    Macro m_macro;
    std::vector<InputWindow> m_windows;
    size_t m_page = 0;
    cocos2d::CCNode* m_list = nullptr;
};

cocos2d::ccColor3B windowColor(int size);
