#include "macros/worker_pool.hpp"

namespace etu {

WorkerPool::~WorkerPool() {
    JoinAll();
}

void WorkerPool::Run(std::function<void()> task) {
    std::list<Worker> added;
    Worker& worker = added.emplace_back();
    worker.thread = std::jthread([&worker, task = std::move(task)] {
        task();
        worker.finished.store(true, std::memory_order_release);
    });
    workers_.splice(workers_.end(), added);
}

void WorkerPool::Prune() {
    std::erase_if(workers_, [](const Worker& worker) { return worker.finished.load(std::memory_order_acquire); });
}

void WorkerPool::JoinAll() {
    workers_.clear();
}

}