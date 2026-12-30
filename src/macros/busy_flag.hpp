#pragma once

namespace etu {

class BusyFlag {
public:
    bool TryAcquire() {
        return !busy_->exchange(true, std::memory_order_acq_rel);
    }

    std::function<void()> Guard(std::function<void()> task) const {
        return [busy = busy_, task = std::move(task)] {
            const Release release{*busy};
            task();
        };
    }

private:
    struct Release {
        std::atomic<bool>& busy;

        ~Release() { busy.store(false, std::memory_order_release); }
    };

    std::shared_ptr<std::atomic<bool>> busy_ = std::make_shared<std::atomic<bool>>(false);
};

}