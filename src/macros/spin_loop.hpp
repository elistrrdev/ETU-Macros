#pragma once

#include "macros/actions.hpp"
#include "macros/round_loop.hpp"

namespace etu {

class SpinLoop {
public:
    void Update(WorkerPool& workers, bool active, const Settings& settings) {
        if (!active) {
            loop_.Stop();
            return;
        }
        loop_.Run(workers, {settings.speedglitch.pixels, settings.global.fps},
            [](const Round& round, const auto&) { actions::Spin(round.pixels, round.fps); });
    }

    void Stop() {
        loop_.Stop();
    }

private:
    struct Round {
        int pixels = 0;
        int fps = 1;
    };

    RoundLoop<Round> loop_;
};

}