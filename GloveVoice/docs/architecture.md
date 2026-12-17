# Glove Voice architecture

## System flow

```mermaid
flowchart LR
    S["Flex sensors and MPU6050"] --> E["ESP32 gesture recognition"]
    E --> H["Local HTTP /latest"]
    H --> A["Android live display"]
    A --> T["Android text-to-speech"]
    A --> D["SQLite history"]
```

## ESP32 firmware

| Signal | Connection |
| --- | --- |
| Index flex input | GPIO33 |
| Middle flex input | GPIO32 |
| Ring flex input | GPIO35 |
| Little flex input | GPIO34 |
| MPU6050 SDA / SCL | GPIO21 / GPIO22 |

Each flex channel uses a voltage divider arranged as 3.3 V → 10 kΩ resistor → ADC junction → flex sensor → ground. The firmware averages eight ADC samples for each finger and compares the result with a per-finger threshold. Index, middle, ring and little form the four-bit pattern from most significant to least significant bit.

The firmware uses the sign and magnitude of the MPU6050’s Z-axis acceleration to determine orientation. The dead zone retains the last orientation when the reading is near zero. Four finger states and two orientations provide 32 possible combinations, with the face-up open hand reserved as a silent rest pose. A change in the combination restarts the 700 ms hold timer. A phrase is emitted once per stable hold.

## Local HTTP interface

| Route | Response and purpose |
| --- | --- |
| `GET /` | Browser interface for gesture display and speech. |
| `GET /latest` | Plain text formatted as `counter\|phrase`. Returns `0\|` before the first event. |
| `GET /debug` | In the diagnostic firmware, reports uptime, MPU6050 status, finger readings and states, pose hold time and the latest event. |

The ESP32 runs the **GestureGlove** access point at `192.168.4.1`. The counter advances when a pose is accepted, including when a later pose produces the same phrase. The endpoint holds a single latest event. When multiple events arrive between reads, only the most recent is available.

## Android application

- **Java activity** polls the ESP32 on the phone’s Wi-Fi connection and exposes native operations to the bundled WebView interface. On launch, the first response establishes a baseline. A changed counter or phrase is treated as a new event. Polling pauses when the app leaves the foreground.
- **HTML, CSS and JavaScript assets** render the Live, History and Settings screens. The bundled phrase table maps each recognized English phrase to display text in the selected language.
- **Android TextToSpeech** plays the translated string using a compatible installed offline voice. Manual replay and automatic speech use the same playback path.
- **SQLite** stores the receipt time, English phrase, language code and translated string. Entries are displayed newest first. History replay uses the stored translation and language. Interface preferences are stored locally.

## Prototype scope

Recognition is rule-based and covers a fixed vocabulary of 31 predefined phrases. The local Wi-Fi connection carries plain HTTP traffic and the prototype is designed for a nearby phone connected to the glove. Gesture translation and history stay on the phone. Device voice availability determines which languages can be spoken offline.

The demonstration used a USB power bank. Diagnostic tests with the 3.7 V cell and boost converter showed unstable pose holds, so equivalent operation with that power path remains unverified. The 700 ms hold is a firmware setting. Total speech latency also includes polling and voice startup.
