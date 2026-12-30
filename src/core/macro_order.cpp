#include "core/macro_order.hpp"

namespace etu {

namespace {

bool IsIn(int id, Category category) {
    return InfoOf(static_cast<MacroId>(id)).category == category;
}

std::vector<int> OrderOf(const std::array<int, kMacroCount>& order, Category category) {
    std::vector<int> ids;
    std::ranges::copy_if(order, std::back_inserter(ids), [category](int id) { return IsIn(id, category); });
    return ids;
}

}

bool HasDefaultOrder(const Settings& settings, Category category) {
    return OrderOf(settings.order, category) == OrderOf(DefaultMacroOrder(), category);
}

void ResetOrder(Settings& settings, Category category) {
    const std::vector<int> defaults = OrderOf(DefaultMacroOrder(), category);
    auto next = defaults.begin();
    for (int& id : settings.order) {
        if (IsIn(id, category)) {
            id = *next++;
        }
    }
}

}