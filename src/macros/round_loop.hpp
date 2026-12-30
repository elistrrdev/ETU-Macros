#pragma once

#include "macros/worker_pool.hpp"

namespace etu {

template <class Round>
class RoundLoop {
public:
    RoundLoop() = default;
    ~RoundLoop() {
        if (state_) {
            Stop();
        }
    }
    RoundLoop(RoundLoop&&) = default;
    RoundLoop& operator=(RoundLoop&&) = delete;

    template <class Step>
    void Run(WorkerPool& workers, const Round& round, Step step) {
        if (state_->Activate(round)) {
            workers.Run([state = state_, step] {
                SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_ABOVE_NORMAL);
                while (const auto next = state->Next()) {
                    step(*next, [&state] { return state->IsActive(); });
                }
            });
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
        Round round_{};
        bool active_ = false;
        bool running_ = false;
    };

    std::shared_ptr<State> state_ = std::make_shared<State>();
};

}