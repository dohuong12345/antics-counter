#include "UI.hpp"

#include <algorithm>

using namespace geode::prelude;

ccColor3B windowColor(int size) {
    if (size <= 2) return {255, 90, 90};
    if (size <= 4) return {255, 160, 60};
    if (size <= 8) return {255, 230, 80};
    return {110, 230, 120};
}

static std::string shortName(std::string const& s, size_t max = 30) {
    return s.size() <= max ? s : s.substr(0, max - 3) + "...";
}

static bool endsWithNoCase(std::string s, std::string_view suffix) {
    if (s.size() < suffix.size()) return false;
    std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c) { return std::tolower(c); });
    return s.compare(s.size() - suffix.size(), suffix.size(), suffix) == 0;
}

static CCLabelBMFont* makeLabel(std::string const& text, char const* font, float scale, CCPoint pos, CCPoint anchor, ccColor3B color = {255, 255, 255}) {
    auto label = CCLabelBMFont::create(text.c_str(), font);
    label->setScale(scale);
    label->setAnchorPoint(anchor);
    label->setPosition(pos);
    label->setColor(color);
    return label;
}

// ---------------------------------------------------------------- driver

EngineDriver* EngineDriver::create() {
    auto ret = new EngineDriver();
    if (ret->init()) {
        ret->autorelease();
        return ret;
    }
    delete ret;
    return nullptr;
}

void EngineDriver::update(float) {
    Engine::get().driverTick();
}

// ---------------------------------------------------------------- HUD

CounterHUD* CounterHUD::create() {
    auto ret = new CounterHUD();
    if (ret->init()) {
        ret->autorelease();
        return ret;
    }
    delete ret;
    return nullptr;
}

bool CounterHUD::init() {
    if (!CCNode::init()) return false;
    this->setContentSize({280.f, 96.f});
    this->setAnchorPoint({0.f, 0.f});

    m_bg = CCLayerColor::create({0, 0, 0, 150}, 280.f, 96.f);
    this->addChild(m_bg);

    m_title = makeLabel("Counting...", "bigFont.fnt", 0.4f, {10.f, 82.f}, {0.f, 0.5f});
    this->addChild(m_title);
    m_line = makeLabel("", "bigFont.fnt", 0.35f, {10.f, 64.f}, {0.f, 0.5f});
    this->addChild(m_line);
    m_eta = makeLabel("", "chatFont.fnt", 0.6f, {10.f, 48.f}, {0.f, 0.5f}, {200, 200, 200});
    this->addChild(m_eta);

    m_bar = CCNode::create();
    m_bar->setPosition({12.f, 16.f});
    this->addChild(m_bar);

    auto menu = CCMenu::create();
    menu->setPosition({0.f, 0.f});
    auto spr = ButtonSprite::create("Stop", 40, 0, 0.5f, true, "bigFont.fnt", "GJ_button_06.png");
    auto btn = CCMenuItemSpriteExtra::create(spr, this, menu_selector(CounterHUD::onStop));
    btn->setPosition({248.f, 80.f});
    menu->addChild(btn);
    this->addChild(menu);

    this->applySettings();
    return true;
}

void CounterHUD::applySettings() {
    auto mod = Mod::get();
    float scale = static_cast<float>(mod->getSettingValue<double>("hud-scale"));
    auto opacity = static_cast<GLubyte>(mod->getSettingValue<int64_t>("hud-opacity"));
    auto corner = mod->getSettingValue<std::string>("hud-corner");

    this->setScale(scale);
    m_bg->setOpacity(static_cast<GLubyte>(opacity * 0.6f));
    m_title->setOpacity(opacity);
    m_line->setOpacity(opacity);
    m_eta->setOpacity(opacity);

    auto win = CCDirector::get()->getWinSize();
    float margin = 8.f;
    bool right = corner.find("Right") != std::string::npos;
    bool bottom = corner.find("Bottom") != std::string::npos;
    float w = 280.f * scale;
    float h = 96.f * scale;
    this->setPosition({
        right ? win.width - margin - w : margin,
        bottom ? margin : win.height - margin - h
    });
}

void CounterHUD::setProgress(int done, int total, int trials, double etaSeconds) {
    m_title->setString(fmt::format("Counting {} / {}", std::min(done + 1, total), total).c_str());
    std::string eta = "ETA --:--";
    if (done > 0) {
        int secs = static_cast<int>(etaSeconds);
        eta = fmt::format("ETA {:02}:{:02}", secs / 60, secs % 60);
    }
    m_eta->setString(fmt::format("{}   |   {} replays", eta, trials).c_str());
}

void CounterHUD::showWindow(InputWindow const& w, int index, double fps) {
    m_bar->removeAllChildren();

    if (w.unreachable) {
        m_line->setString(fmt::format("#{}  skipped (macro dies first)", index + 1).c_str());
        m_line->setColor({180, 180, 180});
        return;
    }

    std::string text = fmt::format("#{}  {}f  (-{} / +{})", index + 1, w.size(), w.early, w.late);
    if (Mod::get()->getSettingValue<bool>("show-ms")) {
        text += fmt::format("  {:.1f}ms", w.size() * 1000.0 / fps);
    }
    m_line->setString(text.c_str());
    m_line->setColor(windowColor(w.size()));

    int e = std::min(w.early, 12);
    int l = std::min(w.late, 12);
    auto c = windowColor(w.size());
    for (int k = -e; k <= l; ++k) {
        auto cell = CCLayerColor::create({c.r, c.g, c.b, 255}, 9.f, 16.f);
        cell->setPosition({(k + 12) * 10.f, 4.f});
        m_bar->addChild(cell);
        if (k == 0) {
            auto mark = CCLayerColor::create({255, 255, 255, 255}, 9.f, 3.f);
            mark->setPosition({(k + 12) * 10.f, 0.f});
            m_bar->addChild(mark);
        }
    }
}

void CounterHUD::onStop(CCObject*) {
    Engine::get().stop(false);
}

// ---------------------------------------------------------------- panel base

bool PanelLayer::initPanel(char const* title, CCSize size) {
    if (!CCLayerColor::initWithColor({0, 0, 0, 150})) return false;
    m_panelSize = size;
    this->setTouchEnabled(true);
    this->setKeypadEnabled(true);

    auto win = CCDirector::get()->getWinSize();

    m_panel = CCNode::create();
    m_panel->setPosition({win.width / 2 - size.width / 2, win.height / 2 - size.height / 2});
    this->addChild(m_panel);

    auto bg = CCScale9Sprite::create("GJ_square01.png");
    bg->setContentSize(size);
    bg->setAnchorPoint({0.f, 0.f});
    m_panel->addChild(bg);

    m_panel->addChild(makeLabel(title, "goldFont.fnt", 0.8f, {size.width / 2, size.height - 20.f}, {0.5f, 0.5f}));

    m_menu = CCMenu::create();
    m_menu->setPosition({0.f, 0.f});
    m_panel->addChild(m_menu, 10);

    auto closeSpr = CCSprite::createWithSpriteFrameName("GJ_closeBtn_001.png");
    auto closeBtn = CCMenuItemSpriteExtra::create(closeSpr, this, menu_selector(PanelLayer::onClose));
    closeBtn->setPosition({4.f, size.height - 4.f});
    m_menu->addChild(closeBtn);
    return true;
}

void PanelLayer::registerWithTouchDispatcher() {
    CCTouchDispatcher::get()->addTargetedDelegate(this, -500, true);
}

void PanelLayer::show() {
    if (auto scene = CCDirector::get()->getRunningScene()) {
        scene->addChild(this, 2000);
    }
}

void PanelLayer::keyBackClicked() {
    this->onClose(nullptr);
}

void PanelLayer::onClose(CCObject*) {
    this->setKeypadEnabled(false);
    this->setTouchEnabled(false);
    this->removeFromParentAndCleanup(true);
}

// ---------------------------------------------------------------- macro picker

MacroPicker* MacroPicker::create(PauseLayer* pause) {
    auto ret = new MacroPicker();
    if (ret->init(pause)) {
        ret->autorelease();
        return ret;
    }
    delete ret;
    return nullptr;
}

bool MacroPicker::init(PauseLayer* pause) {
    if (!this->initPanel("Pick a macro", {360.f, 250.f})) return false;
    m_pause = pause;

    auto dir = Mod::get()->getSaveDir() / "macros";
    (void) file::createDirectoryAll(dir);
    auto listing = file::readDirectory(dir);
    if (listing.isOk()) {
        for (auto const& p : listing.unwrap()) {
            std::string name = p.filename().value_or("").string();
            if (endsWithNoCase(name, ".gdr2") || endsWithNoCase(name, ".gdr") || endsWithNoCase(name, ".txt")) {
                m_files.emplace_back(name, p);
            }
        }
        std::sort(m_files.begin(), m_files.end(), [](auto const& a, auto const& b) { return a.first < b.first; });
    }

    m_list = CCNode::create();
    m_panel->addChild(m_list);

    auto folderSpr = ButtonSprite::create("Open folder", 90, 0, 0.5f, true, "bigFont.fnt", "GJ_button_04.png");
    auto folderBtn = CCMenuItemSpriteExtra::create(folderSpr, this, menu_selector(MacroPicker::onOpenFolder));
    folderBtn->setPosition({m_panelSize.width / 2, 22.f});
    m_menu->addChild(folderBtn);

    auto prevSpr = CCSprite::createWithSpriteFrameName("GJ_arrow_01_001.png");
    auto prev = CCMenuItemSpriteExtra::create(prevSpr, this, menu_selector(MacroPicker::onPage));
    prev->setTag(-1);
    prev->setPosition({28.f, 22.f});
    m_menu->addChild(prev);
    auto nextSpr = CCSprite::createWithSpriteFrameName("GJ_arrow_01_001.png");
    nextSpr->setFlipX(true);
    auto next = CCMenuItemSpriteExtra::create(nextSpr, this, menu_selector(MacroPicker::onPage));
    next->setTag(1);
    next->setPosition({m_panelSize.width - 28.f, 22.f});
    m_menu->addChild(next);

    this->rebuild();
    return true;
}

void MacroPicker::rebuild() {
    m_list->removeAllChildren();
    constexpr size_t perPage = 6;

    if (m_files.empty()) {
        m_list->addChild(makeLabel(
            "No macros found. Press Open folder and\nadd a .gdr2, .gdr or .txt macro.",
            "chatFont.fnt", 0.7f, {m_panelSize.width / 2, m_panelSize.height / 2 + 10.f}, {0.5f, 0.5f}
        ));
        return;
    }

    auto menu = CCMenu::create();
    menu->setPosition({0.f, 0.f});
    m_list->addChild(menu);

    size_t start = m_page * perPage;
    for (size_t i = start; i < std::min(start + perPage, m_files.size()); ++i) {
        auto spr = ButtonSprite::create(shortName(m_files[i].first).c_str(), 280, 0, 0.55f, true, "bigFont.fnt", "GJ_button_01.png");
        auto btn = CCMenuItemSpriteExtra::create(spr, this, menu_selector(MacroPicker::onPick));
        btn->setTag(static_cast<int>(i));
        btn->setPosition({m_panelSize.width / 2, m_panelSize.height - 62.f - (i - start) * 28.f});
        menu->addChild(btn);
    }
}

void MacroPicker::onPage(CCObject* sender) {
    int dir = static_cast<CCNode*>(sender)->getTag();
    constexpr size_t perPage = 6;
    size_t pages = std::max<size_t>(1, (m_files.size() + perPage - 1) / perPage);
    if (dir < 0) m_page = (m_page + pages - 1) % pages;
    else m_page = (m_page + 1) % pages;
    this->rebuild();
}

void MacroPicker::onOpenFolder(CCObject*) {
    auto dir = Mod::get()->getSaveDir() / "macros";
    (void) file::createDirectoryAll(dir);
    file::openFolder(dir);
}

void MacroPicker::onPick(CCObject* sender) {
    size_t idx = static_cast<size_t>(static_cast<CCNode*>(sender)->getTag());
    if (idx >= m_files.size()) return;

    auto loaded = loadMacroFile(m_files[idx].second, m_files[idx].first);
    if (loaded.isErr()) {
        FLAlertLayer::create("Could not load macro", loaded.unwrapErr(), "OK")->show();
        return;
    }
    if (!Engine::get().start(std::move(loaded.unwrap()))) {
        FLAlertLayer::create("Could not start", "Open a level first, then pause it and try again.", "OK")->show();
        return;
    }
    if (m_pause) m_pause->onResume(nullptr);
    this->onClose(nullptr);
}

// ---------------------------------------------------------------- results

ResultsLayer* ResultsLayer::create(Macro macro, std::vector<InputWindow> windows) {
    auto ret = new ResultsLayer();
    if (ret->init(std::move(macro), std::move(windows))) {
        ret->autorelease();
        return ret;
    }
    delete ret;
    return nullptr;
}

bool ResultsLayer::init(Macro macro, std::vector<InputWindow> windows) {
    if (!this->initPanel("Window results", {420.f, 280.f})) return false;
    m_macro = std::move(macro);
    m_windows = std::move(windows);

    // summary
    int counted = 0;
    int tightest = 1 << 30;
    size_t tightestIdx = 0;
    double sum = 0;
    for (size_t i = 0; i < m_windows.size(); ++i) {
        auto const& w = m_windows[i];
        if (w.unreachable) continue;
        ++counted;
        sum += w.size();
        if (w.size() < tightest) {
            tightest = w.size();
            tightestIdx = i;
        }
    }
    std::string summary = counted == 0
        ? "Nothing could be counted."
        : fmt::format("{} counted   avg {:.1f}f   tightest {}f (#{})", counted, sum / counted, tightest, tightestIdx + 1);
    m_panel->addChild(makeLabel(summary, "chatFont.fnt", 0.65f, {m_panelSize.width / 2, m_panelSize.height - 44.f}, {0.5f, 0.5f}, {220, 220, 220}));

    m_list = CCNode::create();
    m_panel->addChild(m_list);

    auto prevSpr = CCSprite::createWithSpriteFrameName("GJ_arrow_01_001.png");
    auto prev = CCMenuItemSpriteExtra::create(prevSpr, this, menu_selector(ResultsLayer::onPage));
    prev->setTag(-1);
    prev->setPosition({28.f, 22.f});
    m_menu->addChild(prev);
    auto nextSpr = CCSprite::createWithSpriteFrameName("GJ_arrow_01_001.png");
    nextSpr->setFlipX(true);
    auto next = CCMenuItemSpriteExtra::create(nextSpr, this, menu_selector(ResultsLayer::onPage));
    next->setTag(1);
    next->setPosition({m_panelSize.width - 28.f, 22.f});
    m_menu->addChild(next);

    this->rebuild();
    return true;
}

constexpr size_t RESULT_ROWS = 11;

void ResultsLayer::rebuild() {
    m_list->removeAllChildren();
    size_t pages = std::max<size_t>(1, (m_windows.size() + RESULT_ROWS - 1) / RESULT_ROWS);

    float top = m_panelSize.height - 66.f;
    float left = 30.f;
    auto header = ccColor3B{170, 170, 170};
    m_list->addChild(makeLabel("#", "chatFont.fnt", 0.6f, {left, top}, {0.f, 0.5f}, header));
    m_list->addChild(makeLabel("Tick", "chatFont.fnt", 0.6f, {left + 40.f, top}, {0.f, 0.5f}, header));
    m_list->addChild(makeLabel("Window", "chatFont.fnt", 0.6f, {left + 110.f, top}, {0.f, 0.5f}, header));
    m_list->addChild(makeLabel("Range", "chatFont.fnt", 0.6f, {left + 175.f, top}, {0.f, 0.5f}, header));
    m_list->addChild(makeLabel("Time", "chatFont.fnt", 0.6f, {left + 250.f, top}, {0.f, 0.5f}, header));

    size_t start = m_page * RESULT_ROWS;
    for (size_t i = start; i < std::min(start + RESULT_ROWS, m_windows.size()); ++i) {
        auto const& w = m_windows[i];
        float y = top - 16.f - (i - start) * 15.f;
        m_list->addChild(makeLabel(fmt::format("{}", i + 1), "chatFont.fnt", 0.6f, {left, y}, {0.f, 0.5f}));
        m_list->addChild(makeLabel(fmt::format("{}", w.tick), "chatFont.fnt", 0.6f, {left + 40.f, y}, {0.f, 0.5f}));
        if (w.unreachable) {
            m_list->addChild(makeLabel("skipped (macro dies first)", "chatFont.fnt", 0.6f, {left + 110.f, y}, {0.f, 0.5f}, {150, 150, 150}));
            continue;
        }
        m_list->addChild(makeLabel(fmt::format("{}f", w.size()), "chatFont.fnt", 0.6f, {left + 110.f, y}, {0.f, 0.5f}, windowColor(w.size())));
        m_list->addChild(makeLabel(fmt::format("-{} / +{}", w.early, w.late), "chatFont.fnt", 0.6f, {left + 175.f, y}, {0.f, 0.5f}));
        m_list->addChild(makeLabel(fmt::format("{:.1f}ms", w.size() * 1000.0 / m_macro.fps), "chatFont.fnt", 0.6f, {left + 250.f, y}, {0.f, 0.5f}));
    }

    m_list->addChild(makeLabel(
        fmt::format("Page {} / {}", m_page + 1, pages), "chatFont.fnt", 0.6f,
        {m_panelSize.width / 2, 22.f}, {0.5f, 0.5f}, header
    ));
}

void ResultsLayer::onPage(CCObject* sender) {
    int dir = static_cast<CCNode*>(sender)->getTag();
    size_t pages = std::max<size_t>(1, (m_windows.size() + RESULT_ROWS - 1) / RESULT_ROWS);
    if (dir < 0) m_page = (m_page + pages - 1) % pages;
    else m_page = (m_page + 1) % pages;
    this->rebuild();
}
