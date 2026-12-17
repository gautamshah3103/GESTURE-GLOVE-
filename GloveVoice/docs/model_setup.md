# Glove Voice recognition and voice setup

The ESP32 uses calibrated thresholds and a lookup table for recognition. Glove Voice uses a bundled translation table and Android’s installed text-to-speech voices. Setup consists of calibrating the glove and installing the desired offline voices.

## 1. Calibrate the glove

1. Upload the firmware with the GPIO order for your wiring. Use the diagnostic sketch if you want to inspect live values from your phone.
2. Run the glove on the power source you will use for the demonstration. Join **GestureGlove** and open `http://192.168.4.1/debug` with the diagnostic firmware running.
3. Hold the MPU6050 flat and still. For each finger, record several ADC averages with the finger straight and then bent. Refresh while holding each pose.
4. If the bent range is higher and the two ranges are separated, set that channel’s threshold midway between the highest straight reading and the lowest bent reading. Upload the revised thresholds and repeat the test.
5. If a channel repeatedly reads **4095** in both poses, check the sensor, divider and ground connection before selecting a threshold. A threshold of **4094** makes the input switch state between adjacent counts. Verify that the hold timer can pass **700 ms** while the pose is steady.
6. Turn the sensor face up and face down and verify that the diagnostic orientation changes. Run a known gesture and check that the `/latest` counter advances.

## 2. Install offline voices

1. Before joining the glove’s Wi-Fi, connect the Android phone to the internet.
2. Search the phone’s Settings for **Text-to-speech output**. Select a speech engine and open its voice-data settings. Download an offline voice for each desired language where the engine offers one.
3. Close and reopen Glove Voice after installation. Select the language in **Live** and tap **Test voice**. Repeat the test on the glove’s Wi-Fi.

| Language | App speech locale | Test status on the project phone |
| --- | --- | --- |
| English | `en-IN` | Playback observed |
| Hindi | `hi-IN` | Verify on the target phone |
| Kannada | `kn-IN` | Playback observed |
| Tamil | `ta-IN` | Offline voice reported missing |
| Telugu | `te-IN` | Offline voice reported missing |

The app prefers the Indian locale and can use an installed offline voice for the same language when an exact locale match is unavailable. If no compatible offline voice is installed, the app can still show the translation and store it in History.

## 3. Add or change a phrase

Update the relevant pose entry in the Arduino sketch and the matching English key and translations in `app/src/main/assets/phrases.js`. Upload the firmware and rebuild the app. Test the pose, the `/latest` reply, the displayed text, and speech in each available voice. The face-up open-hand pose serves as the silent rest position.
