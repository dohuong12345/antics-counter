#include "Engine.hpp"
#include "UI.hpp"

#include <algorithm>
#include <cctype>
#include <limits>

using namespace geode::prelude;

Engine& Engine::get() {
    static Engine instance;
    return instance;
}

// ------------------------------------------------------------------ setup

static bool sameKey(MacroInput const& a, MacroInput const& b) {
    return a.button == b.button && a.player2 == b.player2;
}

void Engine::buildWindows() {
    m_windows.clear();
    auto const& in = m_macro.inputs;

    for (size_t i = 0; i < in.size(); ++i) {
        if (!in[i].down) continue;

        InputWindow w;
        w.pressIdx = i;
        w.tick = in[i].tick;
        w.button = in[i].button;
        w.player2 = in[i].player2;

        // previous event on the same button limits how far the click can move earlier
        int64_t prevTick = -1;
        for (size_t j = 0; j < i; ++j) {
            if (sameKey(in[j], in[i])) prevTick = static_cast<int64_t>(in[j].tick);
        }

        // matching release, and the next event after it limits how far it can move later
        int64_t nextTick = -1;
        for (size_t j = i + 1; j < in.size(); ++j) {
            if (!sameKey(in[j], in[i])) continue;
            if (w.releaseIdx == NO_INDEX && !in[j].down) {
                w.releaseIdx = j;
                continue;
            }
            nextTick = static_cast<int64_t>(in[j].tick);
            break;
        }
        w.release = w.releaseIdx != NO_INDEX ? in[w.releaseIdx].tick : w.tick;

        int64_t earlyRoom = prevTick >= 0
            ? static_cast<int64_t>(w.tick) - prevTick - 1
            : static_cast<int64_t>(w.tick);
        w.minShift = -std::max<int64_t>(0, earlyRoom);

        int64_t lateRoom = nextTick >= 0
            ? nextTick - 1 - static_cast<int64_t>(w.release)
            : static_cast<int64_t>(m_maxOffset);
        w.maxShift = std::max<int64_t>(0, lateRoom);

        m_windows.push_back(w);
    }
}

std::vector<MacroInput> Engine::buildEvents(InputWindow const& w, int64_t shift) const {
    auto const& in = m_macro.inputs;
    std::vector<MacroInput> events;
    events.reserve(in.size());
    for (size_t i = 0; i < in.size(); ++i) {
        if (i == w.pressIdx || i == w.releaseIdx) continue;
        events.push_back(in[i]);
    }

    auto press = in[w.pressIdx];
    press.tick = static_cast<uint64_t>(static_cast<int64_t>(press.tick) + shift);
    events.push_back(press);

    if (w.releaseIdx != NO_INDEX) {
        auto release = in[w.releaseIdx];
        release.tick = static_cast<uint64_t>(static_cast<int64_t>(release.tick) + shift);
        events.push_back(release);
    }
    return events;
}

// The player has to survive until this tick for the shifted click to count as "working".
uint64_t Engine::endTickFor(InputWindow const& w, int64_t shift) const {
    // Shift the entire press/release pair, including when testing earlier timings.
    // The search bounds produced by buildWindows guarantee the shifted tick is >= 0.
    auto base = static_cast<int64_t>(std::max(w.release, w.tick));
    auto shifted = std::max<int64_t>(0, base + shift);
    auto horizon = static_cast<uint64_t>(std::max(m_horizon, 0));
    auto tick = static_cast<uint64_t>(shifted);
    if (tick > std::numeric_limits<uint64_t>::max() - horizon) {
        return std::numeric_limits<uint64_t>::max();
    }
    return tick + horizon;
}

bool Engine::start(Macro macro) {
    auto layer = PlayLayer::get();
    if (!layer || this->active() || macro.inputs.empty()) return false;

    auto mod = Mod::get();
    m_horizon = static_cast<int>(mod->getSettingValue<int64_t>("horizon"));
    m_maxOffset = static_cast<int>(mod->getSettingValue<int64_t>("max-offset"));
    m_timeScale = static_cast<float>(mod->getSettingValue<double>("time-scale"));

    sortMacroInputs(macro.inputs);
    m_macro = std::move(macro);
    this->buildWindows();
    if (m_windows.empty()) return false;

    m_baseDeath = -1;
    m_win = 0;
    m_dir = -1;
    m_d = 1;
    m_trials = 0;
    m_pendingStop = false;
    m_startTime = std::chrono::steady_clock::now();
    m_phase = Phase::Baseline;

    auto scene = CCDirector::get()->getRunningScene();
    if (!scene) {
        m_phase = Phase::Idle;
        return false;
    }
    m_driver = EngineDriver::create();
    scene->addChild(m_driver);
    m_driver->scheduleUpdate();

    m_hud = CounterHUD::create();
    scene->addChild(m_hud, 5000);
    m_hud->setProgress(0, static_cast<int>(m_windows.size()), 0, 0.0);

    CCDirector::get()->getScheduler()->setTimeScale(m_timeScale);

    // first run: the unmodified macro, to find where it dies (if at all)
    this->startTrial(m_macro.inputs, m_macro.inputs.back().tick + static_cast<uint64_t>(m_horizon));
    return true;
}

void Engine::stop(bool finished) {
    if (m_phase == Phase::Idle) return;
    m_phase = Phase::Idle;
    m_trialRunning = false;
    m_trialDone = true;
    m_pendingReset = false;
    m_pendingStop = false;

    CCDirector::get()->getScheduler()->setTimeScale(1.f);

    if (m_driver) {
        m_driver->unscheduleUpdate();
        m_driver->removeFromParentAndCleanup(true);
        m_driver = nullptr;
    }
    if (m_hud) {
        m_hud->removeFromParentAndCleanup(true);
        m_hud = nullptr;
    }

    if (finished) {
        if (Mod::get()->getSettingValue<bool>("export-csv")) this->exportCsv();
        if (auto layer = PlayLayer::get()) {
            layer->resetLevel();
            layer->pauseGame(false);
        }
        if (auto results = ResultsLayer::create(m_macro, m_windows)) {
            results->show();
        }
    }
}

// ------------------------------------------------------------------ trials

void Engine::startTrial(std::vector<MacroInput> events, uint64_t endTick) {
    m_events = std::move(events);
    sortMacroInputs(m_events);
    m_cursor = 0;
    m_endTick = endTick;
    m_trialRunning = false;
    m_trialDone = false;
    m_pendingReset = true;
    ++m_trials;
}

void Engine::finishTrial(bool survived, int64_t deathTick) {
    if (m_trialDone) return;
    m_trialDone = true;
    m_trialRunning = false;

    if (m_phase == Phase::Baseline) {
        if (!survived) m_baseDeath = deathTick;
        if (m_baseDeath >= 0) {
            for (auto& w : m_windows) {
                if (static_cast<int64_t>(this->endTickFor(w, 0)) > m_baseDeath) w.unreachable = true;
            }
        }
        m_phase = Phase::Search;
        m_win = 0;
        m_dir = -1;
        m_d = 1;
        this->nextTrial();
        return;
    }

    auto& w = m_windows[m_win];
    if (survived) {
        (m_dir < 0 ? w.early : w.late) = m_d;
        ++m_d;
    } else if (m_dir < 0) {
        m_dir = 1;
        m_d = 1;
    } else {
        this->completeWindow();
    }
    this->nextTrial();
}

void Engine::nextTrial() {
    while (m_win < m_windows.size()) {
        auto& w = m_windows[m_win];
        if (w.unreachable) {
            this->completeWindow();
            continue;
        }

        int64_t shift = static_cast<int64_t>(m_dir) * m_d;
        bool inRange = m_d <= m_maxOffset && shift >= w.minShift && shift <= w.maxShift;
        if (!inRange) {
            if (m_dir < 0) {
                m_dir = 1;
                m_d = 1;
            } else {
                this->completeWindow();
            }
            continue;
        }

        this->startTrial(this->buildEvents(w, shift), this->endTickFor(w, shift));
        return;
    }

    // everything counted; the driver finishes up on the next frame (not inside a game hook)
    m_pendingStop = true;
    m_trialRunning = false;
}

void Engine::completeWindow() {
    auto& w = m_windows[m_win];
    w.done = true;
    if (m_hud) m_hud->showWindow(w, static_cast<int>(m_win), m_macro.fps);
    if (!w.unreachable) this->ding(w.size());
    ++m_win;
    m_dir = -1;
    m_d = 1;
}

void Engine::ding(int size) {
    if (!Mod::get()->getSettingValue<bool>("ding")) return;
    // tighter window = higher pitch
    float speed = 0.8f + std::clamp(10 - size, 0, 9) * 0.07f;
    FMODAudioEngine::sharedEngine()->playEffect("playSound_01.ogg", speed, 0.f, 0.5f);
}

// ------------------------------------------------------------------ hooks

void Engine::injectInputs(GJBaseGameLayer* layer) {
    if (!this->active() || !m_trialRunning || m_trialDone) return;
    if (layer != static_cast<GJBaseGameLayer*>(PlayLayer::get())) return;

    uint64_t tick = layer->m_gameState.m_currentProgress;
    if (tick >= m_endTick) {
        this->finishTrial(true, -1);
        return;
    }
    while (m_cursor < m_events.size() && m_events[m_cursor].tick <= tick) {
        auto const& e = m_events[m_cursor++];
        layer->handleButton(e.down, e.button, !e.player2);
    }
}

bool Engine::onDeath(PlayLayer* layer) {
    if (!this->active()) return false;
    // swallow every death while counting so no death animation/respawn happens
    if (m_pendingStop || m_trialDone || !m_trialRunning) return true;
    this->finishTrial(false, static_cast<int64_t>(layer->m_gameState.m_currentProgress));
    return true;
}

bool Engine::onComplete(PlayLayer* layer) {
    if (!this->active()) return false;
    if (m_trialRunning && !m_trialDone) {
        // During the baseline, level completion is a terminal point just like death:
        // later inputs cannot be reached in this level. During a shifted trial,
        // reaching completion means the tested timing survived.
        if (m_phase == Phase::Baseline) {
            this->finishTrial(false, static_cast<int64_t>(layer->m_gameState.m_currentProgress));
        } else {
            this->finishTrial(true, -1);
        }
    }
    return true;
}

void Engine::driverTick() {
    if (!this->active()) return;

    auto layer = PlayLayer::get();
    if (!layer) {
        this->stop(false);
        return;
    }
    if (m_pendingStop) {
        this->stop(true);
        return;
    }
    if (m_pendingReset) {
        m_pendingReset = false;
        layer->resetLevel();
        m_trialRunning = true;
    }

    if (m_hud) {
        int total = static_cast<int>(m_windows.size());
        int done = static_cast<int>(m_win);
        double elapsed = std::chrono::duration<double>(std::chrono::steady_clock::now() - m_startTime).count();
        double eta = done > 0 ? elapsed * (total - done) / done : 0.0;
        m_hud->setProgress(done, total, m_trials, eta);
    }
}

// ------------------------------------------------------------------ export

void Engine::exportCsv() {
    std::string name = m_macro.name;
    for (auto& c : name) {
        if (!(std::isalnum(static_cast<unsigned char>(c)) || c == '-' || c == '_' || c == '.')) c = '_';
    }

    std::string csv = "index,tick,button,player,early,late,window_ticks,window_ms,skipped\n";
    for (size_t i = 0; i < m_windows.size(); ++i) {
        auto const& w = m_windows[i];
        csv += fmt::format(
            "{},{},{},{},{},{},{},{:.2f},{}\n",
            i + 1, w.tick, w.button, w.player2 ? 2 : 1, w.early, w.late,
            w.unreachable ? 0 : w.size(),
            w.unreachable ? 0.0 : w.size() * 1000.0 / m_macro.fps,
            w.unreachable ? 1 : 0
        );
    }

    auto dir = Mod::get()->getSaveDir() / "results";
    (void) file::createDirectoryAll(dir);
    auto res = file::writeString(dir / (name + ".csv"), csv);
    if (res.isErr()) {
        log::warn("Could not write the results csv");
    }
}
