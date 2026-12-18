#pragma once
#include "engine.hpp"
namespace layoutfix {
// Optional Windows Notepad mode.
class GlobalKeyboardHook {
public:
    explicit GlobalKeyboardHook(LayoutFixEngine& engine);
    ~GlobalKeyboardHook();
    void run();
private:
    LayoutFixEngine& engine_;
};
}
