# Lab 5 – Smart Home

Two ESP32-WROOM boards share one ESP RainMaker account. A button or the phone app switches the relay on the first board. The second board displays temperature, humidity and light on an OLED. Our RainMaker rule turns the plug off when the light level rises above **25%**.

| Board | Hardware | Guide |
| --- | --- | --- |
| Lab 5 Plug | WROOM, relay, LED and push button | [Wiring, schedule and scene](Breadboard-1-WROOM-Smart-Plug/README.md) |
| Lab 5 Multisensor | WROOM, BME280, TSL2561 and SSD1306 OLED | [Wiring and light readings](Breadboard-2-WROOM-OLED-Multisensor/README.md) |

The Smart Home handout uses a C3 DevKitM-1 and an S3-BOX-Lite. We used two WROOMs with an external button, LED and display. The relay contacts stay empty for the bench demo. The LED shows the plug state.

## Build in VS Code

Open [Lab 5 - Smart Home.code-workspace](Lab%205%20-%20Smart%20Home.code-workspace) with PlatformIO installed. Both projects use ESP-IDF and C. Keep the folders together because they share [Lab5RainMaker.h](Lab5RainMaker.h).

Under **Terminal → Run Task**, choose **Lab 5 - Build both boards**. Choose **Lab 5 - Run offline checks** to check the button, relay polarity and light calculations with a local C compiler. Neither task writes to a board.

From a terminal in the repository folder, the same checks are

```sh
pio run -d Breadboard-1-WROOM-Smart-Plug
pio run -d Breadboard-2-WROOM-OLED-Multisensor
sh tests/run.sh
```

## Pair the devices

1. Run **Lab 5 - List USB ports**. Identify one board at a time. The **Monitor** task opens the selected port at 115200 baud. **Upload and monitor** replaces the firmware on that board.
2. On an unpaired board, open the monitor and press EN to display the pairing QR code. In ESP RainMaker, select **Add Device**. Enable Bluetooth and use a 2.4 GHz Wi-Fi network. Keep the QR code and pairing link private.
3. Pair `PROV_BB1_…` and `PROV_BB2_…` under the same account. A board with saved credentials can reconnect without showing a QR code.

Both boards enable over-the-air (OTA) updates through RainMaker and have two firmware slots. Schedules, scenes, automation and Alexa linking are configured in the apps.

## Demo

These steps follow *Smart Home*, pp. 415–425. The handout uses 20 as an example threshold. Our rule uses 25 on the same 0–100 scale.

1. Switch **Lab 5 Plug** from the app. Press the physical button and check that the LED and app agree.
2. Check temperature and light on the OLED and in **Lab 5 Multisensor**. Shade the sensor, then shine a light toward it. Allow about 15–20 seconds for the app to refresh.
3. Set a one-time ON schedule two minutes ahead. Run the OFF scene after the plug turns on.
4. In RainMaker, set **Light intensity > 25 → Lab 5 Plug → Power OFF**. Start at 25% or less, wait for the app to update, then turn the plug on. Raise the level above 25% and hold it until the app updates. Check that the LED and app both switch off.
5. Link the ESP RainMaker skill in Alexa to the same account. Discover both devices. With the plug on, try the app control and then the voice command “Alexa, turn off Lab 5 Plug.”

The offline checks cover firmware logic. App rules, account linking, live OTA and voice control need the paired devices.
