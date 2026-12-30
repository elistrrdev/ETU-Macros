#include "macros/roblox.hpp"

#include "platform/process.hpp"

namespace etu {

using namespace std::chrono_literals;

namespace {

constexpr auto kSearchInterval = 1s;
constexpr auto kForegroundLifetime = 25ms;

}

void Roblox::Refresh(const Settings& settings, bool force) {
    Query query{settings.global.processName, settings.freeze.allProcesses};
    const bool recent = searchedAt_ && Clock::now() - *searchedAt_ < kSearchInterval;
    if (recent && !force && query == query_) {
        return;
    }
    query_ = std::move(query);
    Search();
}

void Roblox::Search() {
    searchedAt_ = Clock::now();
    Processes found = process::FindAll(query_.name);
    Processes targets;
    if (query_.all) {
        targets = found;
    } else if (const auto newest = process::Newest(found)) {
        targets.push_back(*newest);
    }
    if (found != found_ || targets != targets_) {
        foreground_.reset();
    }
    found_ = std::move(found);
    targets_ = std::move(targets);
}

bool Roblox::IsFound() const {
    return !targets_.empty();
}

const Roblox::Processes& Roblox::Targets() const {
    return targets_;
}

Roblox::Processes Roblox::CurrentTargets(const Settings& settings) {
    if (targets_.empty()) {
        Refresh(settings, true);
    }
    return targets_;
}

bool Roblox::IsForeground() {
    const auto now = Clock::now();
    if (!foreground_ || now - foreground_->askedAt >= kForegroundLifetime) {
        foreground_ = ForegroundAnswer{now, std::ranges::find(found_, process::ForegroundId()) != found_.end()};
    }
    return foreground_->isRoblox;
}

bool Roblox::Allows(const GlobalSettings& global) {
    return !global.robloxOnly || IsForeground();
}

bool Roblox::SetFrozen(const Processes& processes, bool frozen) {
    bool worked = false;
    for (const DWORD id : processes) {
        worked |= frozen ? process::Suspend(id) : process::Resume(id);
    }
    return worked;
}

FrozenScope::FrozenScope(Roblox::Processes processes) : suspended_(std::move(processes)) {
    std::erase_if(suspended_, [](DWORD id) { return !process::Suspend(id); });
}

FrozenScope::~FrozenScope() {
    Roblox::SetFrozen(suspended_, false);
}

}