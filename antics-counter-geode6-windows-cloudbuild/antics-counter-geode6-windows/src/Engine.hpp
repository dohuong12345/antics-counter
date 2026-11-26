#pragma once

#include <Geode/Geode.hpp>
#include "Macro.hpp"

#include <chrono>
#include <cstdint>
#include <vector>

constexpr size_t NO_INDEX = static_cast<size_t>(-1);

// One counted input (a click) and how far it can move before the run dies.
struct InputWindow {
    size_t pressIdx = NO_INDEX;
    size_t releaseIdx = NO_INDEX;
    uint64_t tick = 0;     // original press tick
    uint64_t release = 0;  // original release tick (== tick if never released)
    int button = 1;
    bool player2 = false;
    int64_t minShift = 0;  // furthest the click may move earlier (<= 0)
    int64_t maxShift = 0;  // furthest the click may move later (>= 0)
    int early = 0;         // working ticks before the original
    int late = 0;          // working ticks after the original
    bool unreachable = false;
    bool done = false;

    int size() const { return early + late + 1; }
};

class CounterHUD;
class EngineDriver;

class Engine {
public:
    static Engine& get();

    bool active() const { return m_phase != Phase::Idle; }

    // Begins counting on the currently running PlayLayer. Returns false if it can't start.
    bool start(Macro macro);
    // Stops counting. finished == true shows the results screen.
    void stop(bool finished);

    // Called from hooks
    void injectInputs(GJBaseGameLayer* layer);
    bool onDeath(PlayLayer* layer);
    bool onComplete(PlayLayer* layer);

    // Called every frame by the driver node
    void driverTick();

    std::vector<InputWindow> const& windows() const { return m_windows; }
    Macro const& macro() const { return m_macro; }

private:
    enum class Phase { Idle, Baseline, Search };

    void buildWindows();
    std::vector<MacroInput> buildEvents(InputWindow const& w, int64_t shift) const;
    uint64_t endTickFor(InputWindow const& w, int64_t shift) const;
    void startTrial(std::vector<MacroInput> events, uint64_t endTick);
    void finishTrial(bool survived, int64_t deathTick);
    void nextTrial();
    void completeWindow();
    void ding(int size);
    void exportCsv();

    Phase m_phase = Phase::Idle;
    Macro m_macro;
    std::vector<InputWindow> m_windows;

    // settings snapshot
    int m_horizon = 40;
    int m_maxOffset = 24;
    float m_timeScale = 8.f;

    // current trial
    std::vector<MacroInput> m_events;
    size_t m_cursor = 0;
    uint64_t m_endTick = 0;
    bool m_trialRunning = false;
    bool m_trialDone = true;
    bool m_pendingReset = false;
    bool m_pendingStop = false;

    // search state
    int64_t m_baseDeath = -1;
    size_t m_win = 0;
    int m_dir = -1;
    int m_d = 1;

    // stats
    int m_trials = 0;
    std::chrono::steady_clock::time_point m_startTime;

    EngineDriver* m_driver = nullptr;
    CounterHUD* m_hud = nullptr;
};
