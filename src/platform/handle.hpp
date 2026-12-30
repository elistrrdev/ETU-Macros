#pragma once

namespace etu::platform {

struct HandleCloser {
    void operator()(void* handle) const { CloseHandle(handle); }
};

using UniqueHandle = std::unique_ptr<void, HandleCloser>;

inline UniqueHandle Own(HANDLE handle) {
    return UniqueHandle(handle == INVALID_HANDLE_VALUE ? nullptr : handle);
}

}