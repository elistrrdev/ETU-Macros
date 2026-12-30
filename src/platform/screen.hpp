#pragma once

namespace etu::platform {

inline int DefaultOverlayX() {
    return GetSystemMetrics(SM_CXSCREEN) * 4 / 5;
}

}