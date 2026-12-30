#pragma once

#include "core/settings.hpp"

namespace etu {

class SharedState {
public:
    std::atomic<bool> bindingKey{false};
    std::atomic<bool> waitForRelease{false};
    std::atomic<bool> typing{false};
    std::atomic<bool> robloxFound{false};
    std::atomic<bool> adminNeeded{false};
    std::atomic<bool> restartAsAdmin{false};
    std::atomic<bool> restartForUpdate{false};

    void Publish(const Settings& settings) {
        settings_.store(std::make_shared<const Settings>(settings));
    }

    std::shared_ptr<const Settings> Read() const {
        return settings_.load();
    }

private:
    std::atomic<std::shared_ptr<const Settings>> settings_{std::make_shared<const Settings>()};
};

}