#include "platform/lag_switch.hpp"

#include "platform/system.hpp"

#include <cstring>
#include <ws2tcpip.h>
#include <iphlpapi.h>

namespace etu {

using namespace std::chrono_literals;

namespace {

constexpr auto kRetryDelay = 500ms;
constexpr auto kScanInterval = 1000ms;
constexpr auto kDirectPulse = 9500ms;
constexpr auto kBothBlockedPulse = 19900ms;
constexpr auto kOutboundPulse = 290000ms;
constexpr auto kPulseLength = 250ms;
constexpr std::size_t kSmallestMovement = 90;
constexpr unsigned char kOutboundMark = 0x1F;
constexpr unsigned char kInboundMark = 0x17;

bool IsMovement(std::span<const char> payload, bool outbound) {
    const std::array<unsigned char, 6> start{0x01, 0x00, 0x00, outbound ? kOutboundMark : kInboundMark, 0x01, 0x11};
    return payload.size() >= kSmallestMovement && std::memcmp(payload.data(), start.data(), start.size()) == 0;
}

std::optional<std::chrono::milliseconds> PulseInterval(const LagSwitchSettings& settings, bool directServer) {
    if (directServer) {
        return kDirectPulse;
    }
    if (!settings.blockOutbound) {
        return std::nullopt;
    }
    return settings.blockInbound ? kBothBlockedPulse : kOutboundPulse;
}

std::vector<std::byte> UdpTable(ULONG family) {
    std::vector<std::byte> table;
    DWORD size = 0;
    DWORD result = GetExtendedUdpTable(nullptr, &size, FALSE, family, UDP_TABLE_OWNER_PID, 0);
    while (result == ERROR_INSUFFICIENT_BUFFER) {
        table.resize(size);
        result = GetExtendedUdpTable(table.data(), &size, FALSE, family, UDP_TABLE_OWNER_PID, 0);
    }
    return result == NO_ERROR ? table : std::vector<std::byte>();
}

template <class Table>
void AddPorts(ULONG family, const std::vector<DWORD>& processes, std::set<int>& ports) {
    const std::vector<std::byte> buffer = UdpTable(family);
    if (buffer.empty()) {
        return;
    }
    const Table& table = *reinterpret_cast<const Table*>(buffer.data());
    for (const auto& row : std::span(table.table, table.dwNumEntries)) {
        const int port = ntohs(static_cast<u_short>(row.dwLocalPort));
        if (port != 0 && std::ranges::find(processes, row.dwOwningPid) != processes.end()) {
            ports.insert(port);
        }
    }
}

std::set<int> UdpPortsOf(const std::vector<DWORD>& processes) {
    std::set<int> ports;
    if (!processes.empty()) {
        AddPorts<MIB_UDPTABLE_OWNER_PID>(AF_INET, processes, ports);
        AddPorts<MIB_UDP6TABLE_OWNER_PID>(AF_INET6, processes, ports);
    }
    return ports;
}

}

LagSwitch::~LagSwitch() {
    Stop();
}

LagSwitch::StartResult LagSwitch::Start() {
    const std::scoped_lock lifecycle(lifecycle_);
    if (IsRunning()) {
        return StartResult::Started;
    }
    if (!platform::IsAdmin()) {
        return StartResult::NeedsAdmin;
    }
    std::string error;
    const bool loaded = library_.Load(error, CurrentRules().settings.ownDriver);
    {
        const std::scoped_lock lock(mutex_);
        error_ = loaded ? std::string() : std::move(error);
    }
    if (!loaded) {
        return StartResult::Failed;
    }
    StartThreads();
    running_.store(true, std::memory_order_release);
    return StartResult::Started;
}

void LagSwitch::Stop() {
    const std::scoped_lock lifecycle(lifecycle_);
    SetBlocking(false);
    if (!running_.exchange(false, std::memory_order_acq_rel)) {
        return;
    }
    StopThreads();
    library_.Unload();
}

bool LagSwitch::IsRunning() const {
    return running_.load(std::memory_order_acquire);
}

void LagSwitch::Configure(const LagSwitchSettings& settings) {
    {
        const std::scoped_lock lock(mutex_);
        const bool reopen = divert::ChangesFilter(settings_, settings);
        settings_ = settings;
        if (!reopen) {
            return;
        }
        ++filterVersion_;
    }
    ShutDownHandle();
}

void LagSwitch::SetTargets(const std::vector<DWORD>& processes) {
    {
        const std::scoped_lock lock(mutex_);
        targets_ = processes;
        const bool running = !processes.empty();
        if (std::exchange(roblox_.running, running) == running) {
            return;
        }
        ++filterVersion_;
    }
    ShutDownHandle();
}

void LagSwitch::SetBlocking(bool blocking) {
    blocking_.store(blocking, std::memory_order_release);
}

bool LagSwitch::IsBlocking() const {
    return blocking_.load(std::memory_order_acquire);
}

std::string LagSwitch::Error() const {
    const std::scoped_lock lock(mutex_);
    return error_;
}

void LagSwitch::StartThreads() {
    {
        const std::scoped_lock lock(mutex_);
        stopping_ = false;
        delayed_.clear();
    }
    lastPulse_ = Clock::now();
    threads_.emplace_back([this] { CaptureLoop(); });
    threads_.emplace_back([this] { DelayLoop(); });
    threads_.emplace_back([this] { ScanLoop(); });
}

void LagSwitch::StopThreads() {
    {
        const std::scoped_lock lock(mutex_);
        stopping_ = true;
    }
    stopRequested_.notify_all();
    delayChanged_.notify_all();
    ShutDownHandle();
    threads_.clear();
    const std::scoped_lock lock(mutex_);
    delayed_.clear();
}

bool LagSwitch::SleepUnlessStopped(std::chrono::milliseconds duration) {
    std::unique_lock lock(mutex_);
    return !stopRequested_.wait_for(lock, duration, [this] { return stopping_; });
}

void LagSwitch::CaptureLoop() {
    bool active = true;
    while (active) {
        const HANDLE handle = OpenHandle();
        if (handle == INVALID_HANDLE_VALUE) {
            active = SleepUnlessStopped(kRetryDelay);
            continue;
        }
        const DWORD reason = ReceivePackets(handle);
        ReleaseHandle();
        active = SleepUnlessStopped(reason == ERROR_NO_DATA ? 0ms : kRetryDelay);
    }
}

HANDLE LagSwitch::OpenHandle() {
    std::string filter;
    std::uint64_t version = 0;
    {
        const std::scoped_lock lock(mutex_);
        filter = divert::BuildFilter(settings_, roblox_);
        version = filterVersion_;
    }
    const HANDLE handle = library_.open(filter.c_str(), WINDIVERT_LAYER_NETWORK, 0, 0);
    if (handle == INVALID_HANDLE_VALUE) {
        NoteOpenError(GetLastError());
        return handle;
    }
    {
        const std::unique_lock lock(handleMutex_);
        handle_ = handle;
    }
    bool outdated = false;
    {
        const std::scoped_lock lock(mutex_);
        error_.clear();
        outdated = stopping_ || version != filterVersion_;
    }
    if (outdated) {
        ShutDownHandle();
    }
    return handle;
}

void LagSwitch::ReleaseHandle() {
    const std::unique_lock lock(handleMutex_);
    library_.close(std::exchange(handle_, INVALID_HANDLE_VALUE));
}

void LagSwitch::ShutDownHandle() {
    const std::shared_lock lock(handleMutex_);
    if (handle_ != INVALID_HANDLE_VALUE) {
        library_.shutdown(handle_, WINDIVERT_SHUTDOWN_RECV);
    }
}

void LagSwitch::NoteOpenError(DWORD error) {
    const std::scoped_lock lock(mutex_);
    if (error == ERROR_INVALID_PARAMETER) {
        roblox_.servers.clear();
    }
    error_ = "WinDivert could not catch the packets. ETU tries again. (Windows error " + std::to_string(error) + ")";
}

DWORD LagSwitch::ReceivePackets(HANDLE handle) {
    std::vector<char> buffer(WINDIVERT_MTU_MAX);
    WINDIVERT_ADDRESS address{};
    UINT length = 0;
    while (library_.receive(handle, buffer.data(), static_cast<UINT>(buffer.size()), &length, &address)) {
        HandlePacket(Bytes(buffer.data(), length), address);
    }
    return GetLastError();
}

void LagSwitch::HandlePacket(Bytes packet, const WINDIVERT_ADDRESS& address) {
    if (!IsBlocking()) {
        lastPulse_ = Clock::now();
        Send(packet, address);
        return;
    }
    const Rules rules = CurrentRules();
    const LagSwitchSettings& settings = rules.settings;
    const bool outbound = address.Outbound != 0;
    if (outbound ? settings.blockOutbound : settings.blockInbound) {
        if (PassesBlock(packet, outbound, rules)) {
            Send(packet, address);
        }
        return;
    }
    const bool lagged = settings.fakeLag && settings.fakeLagMs > 0 && (outbound ? settings.lagOutbound : settings.lagInbound);
    if (lagged) {
        Delay(packet, address, std::chrono::milliseconds(settings.fakeLagMs));
    } else {
        Send(packet, address);
    }
}

bool LagSwitch::PassesBlock(Bytes packet, bool outbound, const Rules& rules) {
    if (!rules.settings.preventDisconnect) {
        return false;
    }
    const Bytes payload = PayloadOf(packet);
    if (const auto interval = PulseInterval(rules.settings, rules.directServer)) {
        const auto now = Clock::now();
        const auto quiet = now - lastPulse_;
        if (quiet >= *interval + kPulseLength) {
            lastPulse_ = now;
        } else if (quiet >= *interval && !payload.empty()) {
            return true;
        }
    }
    return !rules.directServer && !IsMovement(payload, outbound);
}

LagSwitch::Bytes LagSwitch::PayloadOf(Bytes packet) const {
    void* data = nullptr;
    UINT length = 0;
    const BOOL parsed = library_.parsePacket(packet.data(), static_cast<UINT>(packet.size()), nullptr, nullptr, nullptr, nullptr,
        nullptr, nullptr, nullptr, &data, &length, nullptr, nullptr);
    return parsed && data ? Bytes(static_cast<const char*>(data), length) : Bytes();
}

LagSwitch::Rules LagSwitch::CurrentRules() const {
    const std::scoped_lock lock(mutex_);
    return {settings_, directServer_};
}

void LagSwitch::Send(Bytes packet, const WINDIVERT_ADDRESS& address) {
    const std::shared_lock lock(handleMutex_);
    if (handle_ != INVALID_HANDLE_VALUE) {
        library_.send(handle_, packet.data(), static_cast<UINT>(packet.size()), nullptr, &address);
    }
}

void LagSwitch::Delay(Bytes packet, const WINDIVERT_ADDRESS& address, std::chrono::milliseconds duration) {
    DelayedPacket delayed{Clock::now() + duration, std::vector<char>(packet.begin(), packet.end()), address};
    {
        const std::scoped_lock lock(mutex_);
        delayed_.push_back(std::move(delayed));
    }
    delayChanged_.notify_one();
}

void LagSwitch::DelayLoop() {
    std::unique_lock lock(mutex_);
    while (true) {
        delayChanged_.wait(lock, [this] { return stopping_ || !delayed_.empty(); });
        if (stopping_) {
            return;
        }
        const Clock::time_point sendAt = delayed_.front().sendAt;
        if (delayChanged_.wait_until(lock, sendAt, [this] { return stopping_; })) {
            return;
        }
        const DelayedPacket packet = std::move(delayed_.front());
        delayed_.pop_front();
        lock.unlock();
        Send(packet.bytes, packet.address);
        lock.lock();
    }
}

void LagSwitch::ScanLoop() {
    do {
        Scan();
    } while (SleepUnlessStopped(kScanInterval));
}

void LagSwitch::Scan() {
    std::vector<DWORD> targets;
    {
        const std::scoped_lock lock(mutex_);
        targets = targets_;
    }
    std::set<int> ports = UdpPortsOf(targets);
    const auto server = log_.Poll();
    {
        const std::scoped_lock lock(mutex_);
        bool changed = ports != roblox_.ports;
        roblox_.ports = std::move(ports);
        if (server) {
            directServer_ = server->relay.empty();
            for (const std::string& address : {server->relay, server->host}) {
                changed |= !address.empty() && roblox_.servers.insert(address).second;
            }
        }
        if (!changed) {
            return;
        }
        ++filterVersion_;
    }
    ShutDownHandle();
}

}