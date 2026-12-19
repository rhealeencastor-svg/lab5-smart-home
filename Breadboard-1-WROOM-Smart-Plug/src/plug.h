#pragma once
#include <stdbool.h>

typedef struct {
    bool pressed;
    unsigned int changes;
} button_t;

// Called every 10 ms. Require five consecutive samples for either edge.
static inline bool button_press(button_t *button, bool pressed)
{
    if (pressed == button->pressed) {
        button->changes = 0;
        return false;
    }
    if (++button->changes < 5) return false;
    button->changes = 0;
    button->pressed = pressed;
    return pressed;
}

static inline bool relay_level(bool on, bool active_low)
{
    return active_low ? !on : on;
}
