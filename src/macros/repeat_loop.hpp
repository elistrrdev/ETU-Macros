#pragma once

#include "macros/worker_pool.hpp"
#include "platform/input.hpp"
#include "platform/timing.hpp"

namespace etu {

class RepeatLoop {
public:
    enum class Ending { FullRound, AfterTap };

    struct Round {
        Hotkey output = keys::kNone;
        int halfMs = 1;
    };

    explicit RepeatLoop(Ending ending) : ending_(ending) {}
    ~RepeatLoop() {
        if (state_) {
            Stop();
        }
    }
    RepeatLoop(RepeatLoop&&) = default;
    RepeatLoop& operator=(RepeatLoop&&) = delete;

    void Run(WorkerPool& workers, const Round& round) {
        if (state_->Activate(round)) {
            workers.Run([state = state_, ending = ending_] { Repeat(*state, ending); });
        }
    }

    void Stop() {
        state_->Deactivate();
    }

private:
    class State {
    public:
        bool Activate(const Round& round) {
            const std::scoped_lock lock(mutex_);
            round_ = round;
            active_ = true;
            return !std::exchange(running_, true);
        }

        void Deactivate() {
            const std::scoped_lock lock(mutex_);
            active_ = false;
        }

        bool IsActive() const {
            const std::scoped_lock lock(mutex_);
            return active_;
        }

        std::optional<Round> Next() {
            const std::scoped_lock lock(mutex_);
            running_ = active_;
            return active_ ? std::optional<Round>(round_) : std::nullopt;
        }

    private:
        mutable std::mutex mutex_;
        Round round_;
        bool active_ = false;
        bool running_ = false;
    };

    static void Repeat(State& state, Ending ending) {
        while (const auto round = state.Next()) {
            input::Tap(round->output, round->halfMs);
            if (ending == Ending::FullRound || state.IsActive()) {
                Wait(round->halfMs);
            }
        }
    }

    Ending ending_;
    std::shared_ptr<State> state_ = std::make_shared<State>();
};

}