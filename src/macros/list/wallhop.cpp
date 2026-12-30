#include "macros/catalog.hpp"

#include "macros/actions.hpp"

namespace etu {

namespace {

class Wallhop final : public Macro {
public:
    void Tick(MacroContext& context) override {
        const std::vector<WallhopSettings>& instances = context.settings->wallhops;
        edges_.resize(instances.size());
        for (std::size_t index = 0; index < instances.size(); ++index) {
            const WallhopSettings& settings = instances[index];
            if (edges_[index].Rising(context.IsPressed(settings.trigger))) {
                context.workers.Run([settings] { actions::Wallhop(settings); });
            }
        }
    }

private:
    std::vector<Edge> edges_;
};

}

MacroPtr MakeWallhop() {
    return std::make_unique<Wallhop>();
}

}