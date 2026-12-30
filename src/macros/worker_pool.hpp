#pragma once

#include <list>

namespace etu {

class WorkerPool {
public:
    ~WorkerPool();

    void Run(std::function<void()> task);
    void Prune();
    void JoinAll();

private:
    struct Worker {
        std::atomic<bool> finished{false};
        std::jthread thread;
    };

    std::list<Worker> workers_;
};

}