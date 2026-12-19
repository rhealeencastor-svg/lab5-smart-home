# Breadboard 1 – Smart plug

[Lab 5 setup](../README.md) · [Plug firmware](src/main.c) · [Button and relay logic](src/plug.h)

| Part | ESP32-WROOM connection |
| --- | --- |
| Optoisolated relay | IN to GPIO25, GND to GND and VCC to the module's rated supply. Use a 3.3 V compatible input. |
| LED | GPIO26 to the long leg, short leg through 220 Ω to GND |
| Button | GPIO27 to one switch contact, the opposite contact to GND. The internal pull-up is on. |

Leave COM, NO and NC empty. The plug starts off. The LED follows the power state, even for an active-low relay. The default is active-high. For a low-trigger module, set `ACTIVE_LOW` to `true` in `src/main.c` before building.

Pressing the button toggles the plug once. The code waits for five stable 10 ms samples on both press and release. Holding the button down does not repeat the action. RainMaker and the button use the same relay and LED outputs.

## Schedule and scene

Keep the multisensor at 25% or less while demonstrating the schedule so the light rule does not switch the plug off.

1. In ESP RainMaker, start with **Lab 5 Plug** off. Under **Schedules**, set **Power ON** for two minutes from now, using the phone's local time. Save and enable the schedule.
2. Wait for the LED and app to show ON. Disable the schedule afterward if it repeats.
3. Under **Scenes**, create **Lights Out** with **Lab 5 Plug → Power OFF**. Activate it and check that both the LED and the app show OFF.
