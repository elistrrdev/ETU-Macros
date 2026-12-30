#pragma once

#include "core/settings.hpp"
#include "platform/divert_filter.hpp"
#include "platform/roblox_log.hpp"
#include "platform/windivert_library.hpp"

#include <shared_mutex>
#include <span>

namespace etu {

class LagSwitch {
public:
    enum class StartResult { Started, NeedsAdmin, Failed };

    LagSwitch() = default;
    ~LagSwitch();
    LagSwitch(const LagSwitch&) = delete;
    LagSwitch& operator=(const LagSwitch&) = delete;

    StartResult Start();
    void Stop();
    bool IsRunning() const;

    void Configure(const LagSwitchSettings& settings);
    void SetTargets(const std::vector<DWORD>& processes);
    void SetBlocking(bool blocking);
    bool IsBlocking() const;
    std::string Error() const;

private:
    using Clock = std::chrono::steady_clock;
    using Bytes = std::span<const char>;

    struct DelayedPacket {
        Clock::time_point sendAt;
        std::vector<char> bytes;
        WINDIVERT_ADDRESS address;
    };

    struct Rules {
        LagSwitchSettings settings;
        bool directServer;
    };

    void StartThreads();
    void StopThreads();
    bool SleepUnlessStopped(std::chrono::milliseconds duration);

    void CaptureLoop();
    HANDLE OpenHandle();
    void ReleaseHandle();
    void ShutDownHandle();
    void NoteOpenError(DWORD error);
    DWORD ReceivePackets(HANDLE handle);

    void HandlePacket(Bytes packet, const WINDIVERT_ADDRESS& address);
    bool PassesBlock(Bytes packet, bool outbound, const Rules& rules);
    Bytes PayloadOf(Bytes packet) const;
    Rules CurrentRules() const;
    void Send(Bytes packet, const WINDIVERT_ADDRESS& address);

    void DelayLoop();
    void Delay(Bytes packet, const WINDIVERT_ADDRESS& address, std::chrono::milliseconds duration);

    void ScanLoop();
    void Scan();

    std::mutex lifecycle_;
    WinDivertLibrary library_;
    std::vector<std::jthread> threads_;
    std::atomic<bool> running_{false};
    std::atomic<bool> blocking_{false};

    mutable std::mutex mutex_;
    std::condition_variable stopRequested_;
    std::condition_variable delayChanged_;
    bool stopping_ = false;
    LagSwitchSettings settings_;
    std::vector<DWORD> targets_;
    divert::RobloxTraffic roblox_;
    bool directServer_ = false;
    std::uint64_t filterVersion_ = 0;
    std::deque<DelayedPacket> delayed_;
    std::string error_;

    std::shared_mutex handleMutex_;
    HANDLE handle_ = INVALID_HANDLE_VALUE;

    Clock::time_point lastPulse_{};
    RobloxLog log_;
};

}