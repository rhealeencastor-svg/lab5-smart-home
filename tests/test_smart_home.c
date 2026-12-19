#include <assert.h>
#include <stdio.h>
#include "plug.h"
#include "light.h"

static int samples(button_t *button, bool pressed, int count)
{
    int presses = 0;
    for (int i = 0; i < count; i++) presses += button_press(button, pressed);
    return presses;
}

static void check_plug(void)
{
    button_t button = {0};
    assert(samples(&button, true, 4) == 0);
    assert(samples(&button, false, 1) == 0);
    assert(samples(&button, true, 4) == 0);
    assert(button_press(&button, true));
    assert(samples(&button, true, 100) == 0);
    assert(samples(&button, false, 4) == 0);
    assert(samples(&button, true, 10) == 0);
    assert(samples(&button, false, 5) == 0);
    assert(samples(&button, true, 5) == 1);

    // A held button at boot must be released before it can toggle the plug.
    button_t held = {.pressed = true};
    assert(samples(&held, true, 20) == 0);
    assert(samples(&held, false, 6) == 0);
    assert(samples(&held, true, 6) == 1);

    assert(!relay_level(false, false));
    assert(relay_level(true, false));
    assert(relay_level(false, true));
    assert(!relay_level(true, true));
    puts("Plug: button debounce, held button, release and both relay polarities passed.");
}

static void check_light(void)
{
    assert(light_lux(0, 0, false) == 0);
    assert(light_lux(1000, 0, false) == 486);
    assert(light_lux(16000, 0, true) == 486);
    assert(light_lux(1000, 1400, false) == 0);
    assert(light_percent(light_lux(-1, 0, false)) == LIGHT_MISSING);
    assert(light_percent(light_lux(100, -1, true)) == LIGHT_MISSING);
    assert(light_percent(light_lux(65000, 10, false)) == LIGHT_OVER_RANGE);
    assert(light_percent(light_lux(10, 65000, false)) == LIGHT_OVER_RANGE);

    assert(light_percent(0) == 0);
    assert(light_percent(512) == 25);
    assert(light_percent(532) == 25);
    assert(light_percent(533) == 26);
    assert(light_percent(2047) == 99);
    assert(light_percent(2048) == 100);
    assert(light_percent(4000) == 100);
    puts("Light: gain, missing data, saturation, 25% threshold and upper limit passed.");
}

int main(void)
{
    check_plug();
    check_light();
    return 0;
}
