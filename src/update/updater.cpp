#include "update/updater.hpp"

#include "core/version.hpp"
#include "platform/download.hpp"
#include "platform/sha256.hpp"
#include "platform/system.hpp"
#include "update/install.hpp"

namespace etu {

using namespace std::chrono_literals;

namespace {

constexpr int kRemoveTries = 20;
constexpr auto kRemoveInterval = 250ms;

constexpr const char* kDownloadError = "The download did not work. ETU tries it again at the next start.";
constexpr const char* kHashError = "The downloaded file was damaged and is not used. ETU tries it again at the next start.";
constexpr const char* kInstallError =
    "ETU could not replace its own file. Move it to a folder where files can be created, or download the new version by hand.";

void RemoveOldVersion(const std::filesystem::path& program, const std::stop_token& stop) {
    for (int attempt = 0; attempt < kRemoveTries && !stop.stop_requested(); ++attempt) {
        if (update::RemoveLeftovers(program)) {
            return;
        }
        std::this_thread::sleep_for(kRemoveInterval);
    }
}

}

void Updater::Start(bool search) {
    thread_ = std::jthread([this, search](std::stop_token stop) { Run(stop, search); });
}

Updater::Status Updater::Current() const {
    const std::scoped_lock lock(mutex_);
    return status_;
}

void Updater::Run(std::stop_token stop, bool search) {
    const std::filesystem::path program = platform::ExecutablePath();
    RemoveOldVersion(program, stop);
    if (search) {
        Search(stop, program);
    }
}

void Updater::Search(std::stop_token stop, const std::filesystem::path& program) {
    const auto releases = platform::Download(kReleasesUrl, stop);
    const auto release = releases ? update::NewestRelease(*releases, kVersion) : std::nullopt;
    if (!release) {
        return;
    }
    const auto own = update::ReadFile(program);
    if (own && platform::Sha256(*own) == release->sha256) {
        return;
    }
    Apply(stop, program, *release);
}

void Updater::Apply(std::stop_token stop, const std::filesystem::path& program, const update::Release& release) {
    Set({State::Downloading, release.version});
    const auto data = platform::Download(release.url, stop);
    if (stop.stop_requested()) {
        return;
    }
    if (!data) {
        Set({State::Failed, release.version, kDownloadError});
    } else if (platform::Sha256(*data) != release.sha256) {
        Set({State::Failed, release.version, kHashError});
    } else if (!update::Install(program, *data)) {
        Set({State::Failed, release.version, kInstallError});
    } else {
        Set({State::Ready, release.version});
    }
}

void Updater::Set(Status status) {
    const std::scoped_lock lock(mutex_);
    status_ = std::move(status);
}

}