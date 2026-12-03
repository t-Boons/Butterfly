#pragma once
#include "Core/Common.hpp"
#include "Core/EventDispatcher.hpp"

namespace Butterfly
{
    struct WindowResizeEvent
    {
        uint32_t Width;
        uint32_t Height;
    };

    struct KeyEvent
    {
        int Key;
        bool Pressed;
    };

    struct MouseButtonEvent
    {
        int Button;
        bool Pressed;
    };

    struct MousePointerEvent
    {
        int X;
        int Y;
    };

    struct MouseScrollEvent
    {
        int Delta;
    };

    struct WindowEvents
    {
        EventDispatcher<WindowResizeEvent> OnWindowResize;
        EventDispatcher<KeyEvent> OnKeyEvent;
        EventDispatcher<MousePointerEvent> OnPointerEvent;
        EventDispatcher<MouseButtonEvent> OnMouseEvent;
        EventDispatcher<MouseScrollEvent> OnScrollEvent;
        EventDispatcher<> OnWindowRefresh;
    };
}
