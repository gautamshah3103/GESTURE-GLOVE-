<div align="center">

# 🧤 Smart Hand Gesture Glove

**A low-cost wearable that turns hand gestures into speech, in five Indian languages.**

![ESP32](https://img.shields.io/badge/ESP32-Arduino%20C%2B%2B-blue) ![Android](https://img.shields.io/badge/Android-Java%20%2B%20WebView-green) ![Languages](https://img.shields.io/badge/Languages-EN%20%C2%B7%20HI%20%C2%B7%20KN%20%C2%B7%20TA%20%C2%B7%20TE-orange) ![Status](https://img.shields.io/badge/Status-working%20prototype-lightgrey)

<img src="docs/images/demo.gif" alt="Demo: a gesture on the glove appears and is spoken on the phone" width="260">

*Hold a pose for 0.7 s and the phone shows and speaks the message.* &nbsp;·&nbsp; [▶ Full demo video](docs/demo.mp4)

</div>

An Experiential Learning project at **RV College of Engineering, Bengaluru** (Academic Year 2026–27), by Team NXT. Four flex sensors and an MPU6050 motion sensor on a fabric glove are read by an **ESP32**, which recognises a hand pose and publishes a phrase over its own Wi-Fi network. The companion Android app, [**Glove Voice**](GloveVoice/), shows the phrase in the listener's language, speaks it aloud and keeps a history. No camera, cloud service or internet connection is needed.

![Prototype glove with the Glove Voice app showing PLEASE HELP ME in Kannada](docs/images/hero-demo.jpg)

## Why this exists

Many people with speech or hearing impairments communicate with gestures, but most listeners cannot read them. The WHO estimates that 1.5 billion people live with some degree of hearing loss, and India's 2011 Census counted about 1.99 million people with a speech disability. Interpreters are scarce and costly. This project explores a cheap, camera-free alternative: pick a short, useful message such as *PLEASE HELP ME* or *CALL AN AMBULANCE* with a hand pose, and let a nearby phone say it for you.

## Highlights

- **31 predefined phrases** from 4 finger states × 2 hand orientations
- **5 languages** on the phone: English, Hindi, Kannada, Tamil, Telugu (translations are stored on the device)
- **0.7 s hold time** so passing movements do not trigger messages
- **Per-wearer calibration mode** that prints min, max and a proposed threshold for every finger
- **Fully offline**: the ESP32 hosts the Wi-Fi network; speech uses the phone's installed offline voices
- **Portable**: runs from a USB power bank, or a 3.7 V cell with a boost converter
- **Message history** with replay in the originally selected language

## How it works

![System block diagram: flex sensors and MPU6050 to ESP32, Wi-Fi web server, Android app, text-to-speech](docs/images/block-diagram.jpg)

1. **Sense.** Each flex sensor is the lower half of a voltage divider read by an ESP32 ADC pin. The MPU6050 reports which way its face points.
2. **Decide.** The firmware averages 8 ADC samples per finger, compares each with a calibrated threshold, builds a 4-bit code (index is the leftmost bit, 1 = bent) and adds the orientation. The open hand with the sensor face up is a silent rest pose.
3. **Hold.** The pose must stay unchanged for 700 ms. It then fires exactly one event, and holding it longer does not repeat it.
4. **Send.** The ESP32 runs a tiny web server. `GET /latest` returns `counter|PHRASE`, for example `19|HELLO`.
5. **Speak.** Glove Voice polls that endpoint, notices the counter change, looks up the translation, shows it, speaks it with Android text-to-speech and saves it to history.

The counter matters: it lets the phone tell a *new* repetition of the same phrase from a re-read of the old one.

## Gesture map

Four fingers give 16 codes; two sensor orientations give 32 combinations. The open hand with the sensor face **up** is the silent rest pose, which leaves **31 phrases**. In the *Pattern* column, `B` is a bent finger and `-` is a straight one, read index → middle → ring → little. *Sensor face* is the direction the MPU6050 faces; it sits on the back of the hand, so *Up* means the back of the hand is up.

| # | Finger code | Pattern | Sensor face | Phrase |
| ---: | :---: | :---: | :---: | --- |
| 1 | `0000` | `----` | Up | *(rest, silent)* |
| 2 | `0001` | `---B` | Up | YES |
| 3 | `0010` | `--B-` | Up | NO |
| 4 | `0011` | `--BB` | Up | THANK YOU |
| 5 | `0100` | `-B--` | Up | SO SORRY |
| 6 | `0101` | `-B-B` | Up | GOOD BYE |
| 7 | `0110` | `-BB-` | Up | EXCUSE ME |
| 8 | `0111` | `-BBB` | Up | I NEED MEDICINE |
| 9 | `1000` | `B---` | Up | I AM DEAF |
| 10 | `1001` | `B--B` | Up | TAKE ME HOME |
| 11 | `1010` | `B-B-` | Up | GIVE ME FOOD |
| 12 | `1011` | `B-BB` | Up | HELLO |
| 13 | `1100` | `BB--` | Up | PLEASE HELP ME |
| 14 | `1101` | `BB-B` | Up | HOW ARE YOU |
| 15 | `1110` | `BBB-` | Up | HI I AM FINE |
| 16 | `1111` | `BBBB` | Up | PLEASE STOP |
| 17 | `0000` | `----` | Down | SHOW ME DIRECTION |
| 18 | `0001` | `---B` | Down | GOOD EVENING |
| 19 | `0010` | `--B-` | Down | GOOD AFTERNOON |
| 20 | `0011` | `--BB` | Down | PLEASE REPEAT |
| 21 | `0100` | `-B--` | Down | WAIT HERE |
| 22 | `0101` | `-B-B` | Down | CALL AN AMBULANCE |
| 23 | `0110` | `-BB-` | Down | GOOD NIGHT |
| 24 | `0111` | `-BBB` | Down | I AM DUMB |
| 25 | `1000` | `B---` | Down | I AM THIRSTY |
| 26 | `1001` | `B--B` | Down | I AM FINE |
| 27 | `1010` | `B-B-` | Down | GOOD MORNING |
| 28 | `1011` | `B-BB` | Down | NO PROBLEM |
| 29 | `1100` | `BB--` | Down | NOT AT ALL |
| 30 | `1101` | `BB-B` | Down | I AM BUSY |
| 31 | `1110` | `BBB-` | Down | SEE YOU |
| 32 | `1111` | `BBBB` | Down | I DID NOT UNDERSTAND |

Example: with the sensor face up, bend the index and middle fingers (`1100`) and hold for 0.7 s to send **PLEASE HELP ME**. Turn the hand over and make the same finger pose to send **NOT AT ALL**.

## Hardware

| Part | Qty | Role |
| --- | :---: | --- |
| ESP32 DevKit | 1 | Reads sensors, decodes gestures, hosts the Wi-Fi access point |
| Flex sensor | 4 | One per finger (index, middle, ring, little) |
| MPU6050 (GY-521) | 1 | Hand orientation from Z-axis acceleration (I²C) |
| 10 kΩ resistor | 4 | Upper resistor of each voltage divider |
| Fabric glove, breadboard, jumper wires | 1 set | Mounting and wiring |
| USB power bank | 1 | Power for the demonstration |
| 3.7 V cell, TP4056 charger, MT3608 boost converter | 1 set | Optional battery power path |
| Android phone (7.0+) | 1 | Display, speech, history |

**Pin map** (everything runs at 3.3 V, so never put 5 V on a GPIO pin):

| Signal | ESP32 pin |
| --- | --- |
| Index flex divider junction | GPIO33 |
| Middle flex divider junction | GPIO32 |
| Ring flex divider junction | GPIO35 |
| Little flex divider junction | GPIO34 |
| MPU6050 SDA / SCL | GPIO21 / GPIO22 |
| MPU6050 VCC / GND | 3V3 / GND |

Each flex divider is `3V3 → 10 kΩ → junction → flex sensor → GND`. All four flex pins are ADC1 pins, which keep working while Wi-Fi is on.

![Wiring diagram](docs/images/circuit-diagram.jpg)

<p align="center">
<img src="docs/images/glove-top.jpg" alt="Glove top view" width="48%"> <img src="docs/images/glove-phone.jpg" alt="Glove next to the phone" width="30%">
</p>

## Firmware

Source: [`firmware/GestureGlove/GestureGlove.ino`](firmware/GestureGlove/GestureGlove.ino). Built with Arduino IDE 2.x and the ESP32 board package (board: *ESP32 Dev Module*, 115200 baud). It uses only the core `WiFi`, `WebServer`, `ESPmDNS` and `Wire` libraries.

**Settings at the top of the sketch**

| Setting | Meaning |
| --- | --- |
| `CALIBRATE` | `1` prints live readings and sends nothing; `0` runs normally |
| `DEBUG` | `1` prints each sent phrase on the Serial Monitor |
| `HOLD_MS` | How long a pose must stay stable (700 ms) |
| `TILT_DEADZONE` | Z-axis dead zone (raw units, about 16384 = 1 g) that keeps the last orientation while the hand is sideways |
| `USE_ACCESS_POINT` | `1` = the ESP32 creates its own network; `0` = it joins your router or phone hotspot |
| `AP_SSID` / `AP_PASS` | Name and password of the glove's network. **Change the password** before sharing your build |
| `threshold[4]` | Per-finger bend thresholds (a finger is bent when its reading is *above* its threshold) |

**Calibrate for each wearer**

1. Set `CALIBRATE` to `1`, upload, and open the Serial Monitor at 115200 baud.
2. Open and close your hand repeatedly, with the glove on the power source you will use. Every 500 ms the sketch prints each finger's current reading, minimum, maximum and a proposed midpoint threshold.

   ![Calibration output in the Serial Monitor](docs/images/calibration-output.jpg)

3. Check that each finger's straight and bent ranges are clearly separated. If a channel sits at 4095 in both poses, fix the wiring before trusting any threshold; a threshold of 4094 on a 0–4095 ADC flips state on a single count.
4. Copy the thresholds into `threshold[4]` (order: index, middle, ring, little), set `CALIBRATE` to `0` and upload again.

When running, the Serial Monitor logs every accepted phrase:

![Serial Monitor log of sent phrases](docs/images/firmware-serial-log.jpg)

**HTTP interface** (default address `192.168.4.1`, also reachable as `glove.local` where mDNS works)

| Route | Response |
| --- | --- |
| `GET /` | A small test page that shows and speaks phrases in a phone browser |
| `GET /latest` | Plain text `counter|phrase`; the counter increases for every accepted pose |

## Android app

[**Glove Voice**](GloveVoice/) polls `/latest`, translates the phrase into the chosen language, speaks it, and stores a replayable history. See the [app README](GloveVoice/README.md) for installation, voice setup and build instructions.

<p align="center">
<img src="docs/images/app-live.jpg" alt="Live screen" width="22%"> <img src="docs/images/app-history.jpg" alt="History screen" width="22%"> <img src="docs/images/app-settings.jpg" alt="Settings screen" width="22%"> <img src="docs/images/app-languages.jpg" alt="Language picker" width="22%">
</p>

## Quick start

1. Wire the glove as in the pin map and upload the firmware (calibrate first).
2. Power the ESP32 from a USB power bank or a 5 V source (a 3.7 V cell through a boost converter also works).
3. Install the Glove Voice APK, install offline voices for your languages, then join the **GestureGlove** Wi-Fi network. Stay connected if Android says there is no internet.
4. Open Glove Voice and wait for **Connected**. With the sensor face up and all fingers straight, bend only the little finger and hold for 0.7 s. The phone should show and speak **YES**.

## Results and status

- Works end to end (gesture → Wi-Fi → phone text → speech) on laptop USB, a USB power bank and a 3.7 V cell with a boost converter.
- Text output in all five languages. Offline speech was verified for English and Kannada on the test phone; Tamil and Telugu voice data were missing on that phone, so each language needs its own voice check.
- An early battery-power problem (short hold times and a frozen phrase) was found by comparing power supplies with identical firmware and gestures, and has since been fixed.

**Scope and limits**

- This is an educational prototype with a fixed 31-phrase vocabulary. It does **not** interpret continuous Indian Sign Language.
- Thresholds are per wearer and need recalibrating when the fit changes.
- The firmware keeps only the latest phrase, so gestures made while the app is closed are lost.
- The link is plain HTTP on a local access point, which suits a nearby phone but is not encrypted.
- Recognition accuracy and end-to-end latency across several wearers have not yet been measured.

## Roadmap

- [ ] Labelled accuracy trials across wearers, and pose-to-speech latency measurement
- [ ] Thumb sensor for a larger gesture set
- [ ] Queue several events on the glove so none are lost
- [ ] BLE for iPhone support
- [ ] Native-speaker review of the translations, and Tamil and Telugu voice checks

## Repository layout

```
.
├── firmware/GestureGlove/GestureGlove.ino   ESP32 sketch
├── GloveVoice/                              Android app (Android Studio project)
└── docs/                                    Poster, demo video, images
```

## Documentation

- [Project report (PDF)](docs/Smart_Hand_Gesture_Glove_Report.pdf)
- [Project poster](docs/poster.pdf)
- [Demo video](docs/demo.mp4)
- [Glove Voice app README](GloveVoice/README.md)

## Team

**Team NXT:** Aditya Dangre, Paavani Yaduvanshi, Ankita Khatri, Anwitha R and Gautam Shah.

Guided by **Dr Prapul Chandra AC**, Assistant Professor, Department of Mechanical Engineering, RV College of Engineering, Bengaluru.

## References

1. L. Dipietro, A. M. Sabatini and P. Dario, "A Survey of Glove-Based Systems and Their Applications," *IEEE Trans. Systems, Man, and Cybernetics, Part C*, vol. 38, no. 4, 2008.
2. Z. Zhou et al., "Sign-to-speech translation using machine-learning-assisted stretchable sensor arrays," *Nature Electronics*, vol. 3, 2020.
3. World Health Organization, *World report on hearing*, 2021.
