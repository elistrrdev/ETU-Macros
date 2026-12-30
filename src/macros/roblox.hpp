#pragma once

#include "core/settings.hpp"

namespace etu {

class Roblox {
public:
    using Processes = std::vector<DWORD>;

    void Refresh(const Settings& settings, bool force = false);
    bool IsFound() const;
    const Processes& Targets() const;
    Processes CurrentTargets(const Settings& settings);
    bool IsForeground();
    bool Allows(const GlobalSettings& global);

    static bool SetFrozen(const Processes& processes, bool frozen);

private:
    using Clock = std::chrono::steady_clock;

    struct Query {
        std::string name;
        bool all = false;

        bool operator==(const Query&) const = default;
    };

    struct ForegroundAnswer {
        Clock::time_point askedAt;
        bool isRoblox;
    };

    void Search();

    Query query_;
    std::optional<Clock::time_point> searchedAt_;
    Processes found_;
    Processes targets_;
    std::optional<ForegroundAnswer> foreground_;
};

class FrozenScope {
public:
    explicit FrozenScope(Roblox::Processes processes);
    ~FrozenScope();
    FrozenScope(const FrozenScope&) = delete;
    FrozenScope& operator=(const FrozenScope&) = delete;

private:
    Roblox::Processes suspended_;
};

}