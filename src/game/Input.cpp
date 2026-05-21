#include "Input.h"
#include <raylib.h>

void Input::update()
{
    // Extend with game controls as needed.
}

bool Input::mouseLeftPressed() const
{
    return IsMouseButtonPressed(MOUSE_LEFT_BUTTON);
}
