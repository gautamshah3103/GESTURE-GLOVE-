<div align="center">

# 🗣️ Glove Voice

**The Android companion app for the [Smart Hand Gesture Glove](../README.md).**
Receives a gesture phrase over local Wi-Fi, shows it in your language and speaks it aloud.

![Android](https://img.shields.io/badge/Android-7.0%2B-green) ![Java](https://img.shields.io/badge/Java-WebView%20UI-blue) ![Offline](https://img.shields.io/badge/Works-offline-orange) ![Version](https://img.shields.io/badge/version-1.0-lightgrey)

<img src="../docs/images/app-screens.jpg" alt="Glove Voice screens: language picker, Live, History and Settings" width="100%">

</div>

Glove Voice turns the glove's Wi-Fi messages into something a listener can read and hear. The glove sends only a short English phrase; the app does the rest on the phone: translation from a bundled table, speech with Android text-to-speech, and a local history. Nothing leaves the device and no internet connection is needed.

![The glove and the phone showing I AM DEAF in Kannada](../docs/images/glove-laptop-demo.jpg)

## Features

- **Live** screen with the original phrase, its translation, automatic speech, a manual **Replay** button and a **Test voice** button
- **Five languages**: English, Hindi, Kannada, Tamil, Telugu (31 phrases each)
- **History** of every received phrase with its translation, language and time. Tap an entry to hear it again, in the language it was received in
- **Settings**: light, dark or follow-the-phone theme; speech speed; Hindi speaker wording (masculine or feminine)
- **Offline by design**: translations are bundled, speech uses the phone's installed offline voices
- **Connection status** in the header (*Waiting for glove* / *Connected*) and a shortcut to Wi-Fi settings
- Polling pauses when the app is in the background

## Install

1. Download the **Glove Voice APK** from the repository's *Releases* page (or build it yourself, see below) and open it on an Android phone running **Android 7.0 or later**. Follow the installer prompts.
2. While the phone still has internet access, install offline voices for the languages you want (see [Voices](#offline-voices)).
3. Power the glove and join its **GestureGlove** Wi-Fi network (the password is set in the firmware as `AP_PASS`). If Android says the network has no internet, choose to stay connected.
4. Open Glove Voice and wait for **Connected**. Pick a language and tap **Test voice**.
5. With the glove calibrated and the sensor face up, start with all fingers straight, then bend **only the little finger** for at least 0.7 s. The expected phrase is **YES**, and it should appear in **History**.

## Offline voices

Translation and speech are separate steps. The app always shows the translation, but speaking needs a compatible offline voice on the phone.

1. Connect the phone to the internet.
2. Open **Settings → Text-to-speech output**, choose an engine and open its voice data. Download an offline voice for each language you want.
3. Close and reopen Glove Voice, choose the language on **Live** and tap **Test voice**. Repeat on the glove's Wi-Fi.

The app prefers the Indian locale and falls back to another installed offline voice for the same language.

| Language | Locale | Status on the project phone |
| --- | --- | --- |
| English | `en-IN` | Playback observed |
| Hindi | `hi-IN` | Verify on your phone |
| Kannada | `kn-IN` | Playback observed |
| Tamil | `ta-IN` | Offline voice missing on the test phone |
| Telugu | `te-IN` | Offline voice missing on the test phone |

If no compatible voice is installed, the app still shows the translation and stores it in History.

## How it works

```mermaid
flowchart LR
    S["Flex sensors + MPU6050"] --> E["ESP32 gesture recognition"]
    E --> H["HTTP GET /latest"]
    H --> A["Glove Voice: live display"]
    A --> T["Android text-to-speech"]
    A --> D["SQLite history"]
```

- **Polling.** A Java activity requests `http://192.168.4.1/latest` over the phone's Wi-Fi connection every 300 ms (retrying every 1.3 s while the glove is unreachable). The reply looks like `19|HELLO`: a message counter, then the English phrase.
- **New-event detection.** The first reply after launch sets a baseline. After that, a changed counter *or* phrase counts as a new event, so the same phrase made twice in a row is still announced.
- **Translation.** The bundled `phrases.js` maps each English phrase to its text in the selected language.
- **Speech.** Manual replay and automatic speech share one playback path through Android `TextToSpeech`.
- **History.** Each entry stores the receipt time, English phrase, language code and translated text in a local SQLite table, newest first.
- **UI.** The Live, History and Settings screens are HTML, CSS and JavaScript bundled as app assets and shown in a WebView; the Java activity exposes the native operations to them.

More detail: [Architecture](docs/architecture.md) · [Voice and calibration setup](docs/model_setup.md)

## Build from source

Requirements: Android Studio, Android SDK Platform 35 and JDK 17.

1. Open this folder (the one containing `settings.gradle`) in Android Studio and let Gradle sync.
2. Select a connected device and press **Run**, or build from a terminal:

   ```sh
   ./gradlew assembleDebug
   ```

   The APK is written to `app/build/outputs/apk/debug/app-debug.apk`.

A locally signed build can update an installed copy only if both were signed with the same certificate. Use a different application ID for development if you want to keep both installed and preserve the original history.

| | |
| --- | --- |
| Application ID | `in.rvproject.glovevoice` |
| Version | 1.0 (code 1) |
| Min / target / compile SDK | 24 / 35 / 35 |
| Permissions | `INTERNET`, `ACCESS_NETWORK_STATE` (local Wi-Fi only) |
| Cleartext HTTP | Enabled, because the glove serves plain HTTP on a local network |

## Project layout

```
GloveVoice/
├── app/src/main/java/in/rvproject/glovevoice/MainActivity.java   polling, TTS, SQLite, WebView bridge
├── app/src/main/assets/                                          Live / History / Settings UI and phrases.js
├── docs/                                                         architecture and voice setup notes
└── README.md
```

## Phrase table

The glove sends the English phrase; the app shows the matching text below. These translations have not yet been reviewed by native speakers.

<details>
<summary>Show all 31 phrases in five languages</summary>

| English | Kannada | Hindi | Tamil | Telugu |
| --- | --- | --- | --- | --- |
| YES | ಹೌದು | हाँ | ஆம் | అవును |
| NO | ಇಲ್ಲ | नहीं | இல்லை | లేదు |
| THANK YOU | ಧನ್ಯವಾದಗಳು | धन्यवाद | நன்றி | ధన్యవాదాలు |
| SO SORRY | ತುಂಬಾ ಕ್ಷಮಿಸಿ | बहुत माफ़ कीजिए | மிகவும் மன்னிக்கவும் | చాలా క్షమించండి |
| GOOD BYE | ಹೋಗಿ ಬರುತ್ತೇನೆ | अलविदा | போய் வருகிறேன் | వెళ్ళి వస్తాను |
| EXCUSE ME | ಕ್ಷಮಿಸಿ | माफ़ कीजिए | மன்னிக்கவும் | క్షమించండి |
| I NEED MEDICINE | ನನಗೆ ಔಷಧಿ ಬೇಕು | मुझे दवा चाहिए | எனக்கு மருந்து வேண்டும் | నాకు మందు కావాలి |
| I AM DEAF | ನನಗೆ ಕಿವಿ ಕೇಳಿಸುವುದಿಲ್ಲ | मुझे सुनाई नहीं देता | எனக்குக் காது கேட்காது | నాకు వినిపించదు |
| TAKE ME HOME | ನನ್ನನ್ನು ಮನೆಗೆ ಕರೆದುಕೊಂಡು ಹೋಗಿ | मुझे घर ले चलिए | என்னை வீட்டுக்கு அழைத்துச் செல்லுங்கள் | నన్ను ఇంటికి తీసుకెళ్ళండి |
| GIVE ME FOOD | ನನಗೆ ಊಟ ಕೊಡಿ | मुझे खाना दीजिए | எனக்கு உணவு கொடுங்கள் | నాకు భోజనం పెట్టండి |
| HELLO | ನಮಸ್ಕಾರ | नमस्ते | வணக்கம் | నమస్కారం |
| PLEASE HELP ME | ದಯವಿಟ್ಟು ನನಗೆ ಸಹಾಯ ಮಾಡಿ | कृपया मेरी मदद कीजिए | தயவுசெய்து எனக்கு உதவுங்கள் | దయచేసి నాకు సహాయం చేయండి |
| HOW ARE YOU | ನೀವು ಹೇಗಿದ್ದೀರಿ | आप कैसे हैं | நீங்கள் எப்படி இருக்கிறீர்கள் | మీరు ఎలా ఉన్నారు |
| HI I AM FINE | ನಮಸ್ಕಾರ, ನಾನು ಚೆನ್ನಾಗಿದ್ದೇನೆ | नमस्ते, मैं ठीक हूँ | வணக்கம், நான் நலமாக இருக்கிறேன் | నమస్కారం, నేను బాగున్నాను |
| PLEASE STOP | ದಯವಿಟ್ಟು ನಿಲ್ಲಿಸಿ | कृपया रुकिए | தயவுசெய்து நிறுத்துங்கள் | దయచేసి ఆపండి |
| SHOW ME DIRECTION | ನನಗೆ ದಾರಿ ತೋರಿಸಿ | मुझे रास्ता दिखाइए | எனக்கு வழி காட்டுங்கள் | నాకు దారి చూపించండి |
| GOOD EVENING | ಶುಭ ಸಂಜೆ | शुभ संध्या | மாலை வணக்கம் | శుభ సాయంత్రం |
| GOOD AFTERNOON | ಶುಭ ಮಧ್ಯಾಹ್ನ | शुभ दोपहर | மதிய வணக்கம் | శుభ మధ్యాహ్నం |
| PLEASE REPEAT | ದಯವಿಟ್ಟು ಮತ್ತೊಮ್ಮೆ ಹೇಳಿ | कृपया दोहराइए | தயவுசெய்து மீண்டும் சொல்லுங்கள் | దయచేసి మళ్ళీ చెప్పండి |
| WAIT HERE | ಇಲ್ಲಿ ಕಾಯಿರಿ | यहाँ रुकिए | இங்கே காத்திருங்கள் | ఇక్కడ ఆగండి |
| CALL AN AMBULANCE | ಆಂಬ್ಯುಲೆನ್ಸ್ ಕರೆಯಿರಿ | एम्बुलेंस बुलाइए | ஆம்புலன்ஸை அழையுங்கள் | అంబులెన్స్‌ను పిలవండి |
| GOOD NIGHT | ಶುಭ ರಾತ್ರಿ | शुभ रात्रि | இனிய இரவு | శుభ రాత్రి |
| I AM DUMB | ನನಗೆ ಮಾತನಾಡಲು ಆಗುವುದಿಲ್ಲ | मैं बोल नहीं सकता / मैं बोल नहीं सकती | என்னால் பேச முடியாது | నేను మాట్లాడలేను |
| I AM THIRSTY | ನನಗೆ ಬಾಯಾರಿಕೆಯಾಗಿದೆ | मुझे प्यास लगी है | எனக்கு தாகமாக இருக்கிறது | నాకు దాహంగా ఉంది |
| I AM FINE | ನಾನು ಚೆನ್ನಾಗಿದ್ದೇನೆ | मैं ठीक हूँ | நான் நலமாக இருக்கிறேன் | నేను బాగున్నాను |
| GOOD MORNING | ಶುಭೋದಯ | सुप्रभात | காலை வணக்கம் | శుభోదయం |
| NO PROBLEM | ಯಾವುದೇ ತೊಂದರೆ ಇಲ್ಲ | कोई बात नहीं | பரவாயில்லை | ఏమీ పర్వాలేదు |
| NOT AT ALL | ಸ್ವಲ್ಪವೂ ಇಲ್ಲ | बिल्कुल नहीं | சிறிதும் இல்லை | అస్సలు కాదు |
| I AM BUSY | ನಾನು ಬ್ಯುಸಿ ಇದ್ದೇನೆ | मैं व्यस्त हूँ | நான் பிஸியாக இருக்கிறேன் | నేను బిజీగా ఉన్నాను |
| SEE YOU | ಮತ್ತೆ ಸಿಗೋಣ | फिर मिलेंगे | மீண்டும் சந்திப்போம் | మళ్ళీ కలుద్దాం |
| I DID NOT UNDERSTAND | ನನಗೆ ಅರ್ಥವಾಗಲಿಲ್ಲ | मुझे समझ नहीं आया | எனக்குப் புரியவில்லை | నాకు అర్థం కాలేదు |

</details>

## Troubleshooting

| Symptom | What to check |
| --- | --- |
| **Waiting for glove** | Confirm the phone is on the GestureGlove Wi-Fi, then open `http://192.168.4.1/latest` in the phone's browser. A reply such as `19|HELLO` means the glove is reachable |
| **Connected, but the phrase never changes** | Check whether the counter in `/latest` increases when you make a gesture. If not, the pose is probably not staying stable for 0.7 s: recalibrate the thresholds |
| **Text appears, but no speech** | Check the media volume, tap **Test voice**, and make sure an offline voice is installed for that language |
| **Missed a gesture** | The glove keeps only its latest phrase, so keep the app open while gesturing |

## Limitations

- Needs the phone to join the glove's Wi-Fi network, so it cannot use other Wi-Fi at the same time.
- Speech language support depends on the voices installed on the phone.
- Plain HTTP on a local access point: suitable for a nearby phone, not encrypted.

## Credits

Part of the Smart Hand Gesture Glove project by **Team NXT**, RV College of Engineering, Bengaluru. See the [project README](../README.md) for the team and the hardware.
