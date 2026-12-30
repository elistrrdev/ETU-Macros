#pragma once

#include "update/release.hpp"

#include <stop_token>

namespace etu {

class Updater {
public:
    enum class State { Idle, Downloading, Ready, Failed };

    struct Status {
        State state = State::Idle;
        std::string version;
        const char* error = "";
    };

    void Start(bool search);
    Status Current() const;

private:
    void Run(std::stop_token stop, bool search);
    void Search(std::stop_token stop, const std::filesystem::path& program);
    void Apply(std::stop_token stop, const std::filesystem::path& program, const update::Release& release);
    void Set(Status status);

    mutable std::mutex mutex_;
    Status status_;
    std::jthread thread_;
};

}