#include "macros/catalog.hpp"

#include "core/camera_math.hpp"
#include "macros/actions.hpp"

namespace etu {

namespace {

constexpr double kFlickDegrees = 178.0;

class PrisonWindow final : public Macro {
public:
    void Tick(MacroContext& context) override {
        const PrisonWindowSettings& settings = context.settings->prisonWindow;
        if (!edge_.Rising(context.IsPressed(settings.trigger))) {
            return;
        }
        const GlobalSettings& global = context.settings->global;
        WallhopSettings flick;
        flick.degrees = kFlickDegrees;
        flick.pixels = camera::FlickPixels(kFlickDegrees, global.sensitivity, global.camFix);
        flick.jumpKey = settings.jumpKey;
        context.workers.Run([flick] { actions::Wallhop(flick); });
    }

private:
    Edge edge_;
};

}

MacroPtr MakePrisonWindow() {
    return std::make_unique<PrisonWindow>();
}

}