#include "AimButton.h"
#include <windows.h>
namespace cf {
bool aimButtonDown() {
    return GetAsyncKeyState(GetSystemMetrics(SM_SWAPBUTTON) ? VK_LBUTTON : VK_RBUTTON) & 0x8000;
}
} // namespace cf
