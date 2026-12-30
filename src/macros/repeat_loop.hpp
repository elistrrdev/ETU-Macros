#pragma once

#include "macros/round_loop.hpp"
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

    void Run(WorkerPool& workers, const Round& round) {
        loop_.Run(workers, round, [ending = ending_](const Round& current, const auto& isActive) {
            input::Tap(current.output, current.halfMs);
            if (ending == Ending::FullRound || isActive()) {
                Wait(current.halfMs);
            }
        });
    }

    void Stop() {
        loop_.Stop();
    }

private:
    Ending ending_;
    RoundLoop<Round> loop_;
};

}