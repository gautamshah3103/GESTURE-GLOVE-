// =====================================================================
//  Smart Hand Gesture Glove  -  ESP32 Wi-Fi version
//  4 flex sensors + MPU6050 -> gesture code -> word -> Wi-Fi -> phone app
//
//  WIRING (ESP32 DevKit, everything at 3.3 V - NEVER 5 V on a GPIO pin)
//    Flex sensors : 3V3 -> 10k resistor -> junction -> flex sensor -> GND
//                   junction to  GPIO33 (index), GPIO32 (middle),
//                                GPIO35 (ring),  GPIO34 (little)
//                   (all four are ADC1 pins, which keep working with Wi-Fi on)
//    MPU6050      : VCC -> 3V3, GND -> GND, SDA -> GPIO21, SCL -> GPIO22
//    Power        : USB while testing; battery -> 5 V boost -> VIN pin later
//
//  HOW THE PHONE GETS THE WORD
//    The ESP32 runs a tiny web server. The phone asks for
//        http://<esp32-ip>/latest      and receives text like   12|GOOD MORNING
//    (number = message counter, word = text to speak). The app speaks the
//    word whenever the counter changes. Opening  http://<esp32-ip>/  in the
//    phone's Chrome shows a test page that also speaks the words.
// =====================================================================

#include <WiFi.h>
#include <WebServer.h>
#include <ESPmDNS.h>
#include <Wire.h>

// ---------- Wi-Fi settings ----------
#define USE_ACCESS_POINT 1                  // 1 = ESP32 makes its own network (no router needed)
                                            // 0 = ESP32 joins your phone hotspot / router
const char* AP_SSID  = "GestureGlove";      // network name the phone will join (mode 1)
const char* AP_PASS  = "glove1234";         // at least 8 characters
const char* STA_SSID = "YOUR_HOTSPOT_NAME"; // used only when USE_ACCESS_POINT = 0
const char* STA_PASS = "YOUR_HOTSPOT_PASSWORD";

// ---------- Settings you may change ----------
#define CALIBRATE 1                        // 1 = print raw readings for calibration, send nothing
#define DEBUG 1                             // 1 = print codes on the Serial Monitor
const unsigned long HOLD_MS = 700;          // gesture must stay stable this long (0.7 s)
const int TILT_DEADZONE = 4000;             // MPU6050 raw Z units (about 16384 = 1 g)

// ---------- Hardware ----------
const int FLEX_PINS[4] = {33, 32, 35, 34};  // index, middle, ring, little (ADC1)
const int SDA_PIN = 21;
const int SCL_PIN = 22;
const int MPU_ADDR = 0x68;                  // MPU6050 I2C address (AD0 pin low)

// ---------- Calibration: replace with the values from CALIBRATE mode ----------
// ESP32 ADC is 12-bit (0-4095). A finger is "bent" when its reading is ABOVE
// its threshold (flex sensor is the lower resistor, so voltage rises when bent).
int threshold[4] = {4094, 3300, 3800, 3550};

// ---------- Gesture table: finger code + tilt -> word ----------
// fingerCode : first finger = leftmost bit, 1 = bent, 0 = straight
// tilt       : FACE_UP or FACE_DOWN = direction the MPU6050 face points.
// Do NOT give the open hand (0b0000) a word: it is the natural resting position.
enum Tilt { FACE_DOWN = 0, FACE_UP = 1 };

struct Gesture {
  uint8_t fingerCode;
  Tilt tilt;
  const char* word;
};

const Gesture gestures[] = {
  {0b0000, FACE_UP,   ""},  // #01  ----  // REST POSITION - leave blank
  {0b0001, FACE_UP,   "YES"},  // #02  ---B
  {0b0010, FACE_UP,   "NO"},  // #03  --B-
  {0b0011, FACE_UP,   "THANK YOU"},  // #04  --BB
  {0b0100, FACE_UP,   "SO SORRY"},  // #05  -B--
  {0b0101, FACE_UP,   "GOOD BYE"},  // #06  -B-B
  {0b0110, FACE_UP,   "EXCUSE ME"},  // #07  -BB-
  {0b0111, FACE_UP,   "I NEED MEDICINE"},  // #08  -BBB
  {0b1000, FACE_UP,   "I AM DEAF "},  // #09  B---
  {0b1001, FACE_UP,   "TAKE ME HOME "},  // #10  B--B
  {0b1010, FACE_UP,   "GIVE ME FOOD"},  // #11  B-B-
  {0b1011, FACE_UP,   "HELLO "},  // #12  B-BB
  {0b1100, FACE_UP,   "PLEASE HELP ME "},  // #13  BB--
  {0b1101, FACE_UP,   "HOW ARE YOU "},  // #14  BB-B
  {0b1110, FACE_UP,   "HI I AM FINE "},  // #15  BBB-
  {0b1111, FACE_UP,   "PLEASE STOP"},  // #16  BBBB
  {0b0000, FACE_DOWN, "SHOW ME DIRECTION"},  // #17  ----  // REST POSITION - leave blank
  {0b0001, FACE_DOWN, "GOOD EVENING"},  // #18  ---B
  {0b0010, FACE_DOWN, "GOOD AFTERNOON"},  // #19  --B-
  {0b0011, FACE_DOWN, "PLEASE REPEAT"},  // #20  --BB
  {0b0100, FACE_DOWN, "WAIT HERE"},  // #21  -B--
  {0b0101, FACE_DOWN, "CALL AN AMBULANCE"},  // #22  -B-B
  {0b0110, FACE_DOWN, "GOOD NIGHT"},  // #23  -BB-
  {0b0111, FACE_DOWN, "I AM DUMB "},  // #24  -BBB
  {0b1000, FACE_DOWN, "I AM THIRSTY"},  // #25  B---
  {0b1001, FACE_DOWN, "I AM FINE"},  // #26  B--B
  {0b1010, FACE_DOWN, "GOOD MORNING"},  // #27  B-B-
  {0b1011, FACE_DOWN, "NO PROBLEM"},  // #28  B-BB
  {0b1100, FACE_DOWN, "NOT AT ALL"},  // #29  BB--
  {0b1101, FACE_DOWN, "I AM BUSY"},  // #30  BB-B
  {0b1110, FACE_DOWN, "SEE YOU"},  // #31  BBB-
  {0b1111, FACE_DOWN, "I DID NOT UNDERSTAND"},  // #32  BBBB
};
const int NUM_GESTURES = sizeof(gestures) / sizeof(gestures[0]);

// ---------- Phone page served at http://<ip>/ : shows, translates and speaks the words ----------
// Translations (Kannada, Hindi, Tamil, Telugu) are stored in this page, so no internet is needed.
const char PAGE[] PROGMEM = R"rawliteral(
<!DOCTYPE html><html lang="en"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>Gesture Glove</title>
<style>
body{font-family:sans-serif;margin:0;padding:20px;text-align:center;background:#f4f6fb;color:#0b2a66}
h2{margin:6px 0 14px}
select,button{font-size:18px;padding:10px 16px;border-radius:10px;border:1px solid #0b2a66;background:#fff;color:#0b2a66}
button{background:#0b2a66;color:#fff}
#en{font-size:20px;color:#555;margin-top:22px;min-height:28px}
#tr{font-size:34px;font-weight:bold;margin:8px 0 18px;min-height:46px}
#st{font-size:14px;color:#777;margin-top:16px}
</style></head><body>
<h2>Smart Hand Gesture Glove</h2>
<div><select id="lang">
<option value="en">English</option>
<option value="kn">ಕನ್ನಡ (Kannada)</option>
<option value="hi">हिन्दी (Hindi)</option>
<option value="ta">தமிழ் (Tamil)</option>
<option value="te">తెలుగు (Telugu)</option>
</select>
<select id="gender" style="display:none"><option value="m">Hindi: male speaker</option><option value="f">Hindi: female speaker</option></select></div>
<p><button id="go">Tap to start</button> <button id="test">Test voice</button></p>
<div id="en">-</div><div id="tr">-</div>
<div id="st">Not started</div>
<script>
var T={
"YES":{kn:"ಹೌದು",hi:"हाँ",ta:"ஆம்",te:"అవును"},
"NO":{kn:"ಇಲ್ಲ",hi:"नहीं",ta:"இல்லை",te:"లేదు"},
"THANK YOU":{kn:"ಧನ್ಯವಾದಗಳು",hi:"धन्यवाद",ta:"நன்றி",te:"ధన్యవాదాలు"},
"SO SORRY":{kn:"ತುಂಬಾ ಕ್ಷಮಿಸಿ",hi:"बहुत माफ़ कीजिए",ta:"மிகவும் மன்னிக்கவும்",te:"చాలా క్షమించండి"},
"GOOD BYE":{kn:"ಹೋಗಿ ಬರುತ್ತೇನೆ",hi:"अलविदा",ta:"போய் வருகிறேன்",te:"వెళ్ళి వస్తాను"},
"EXCUSE ME":{kn:"ಕ್ಷಮಿಸಿ",hi:"माफ़ कीजिए",ta:"மன்னிக்கவும்",te:"క్షమించండి"},
"I NEED MEDICINE":{kn:"ನನಗೆ ಔಷಧಿ ಬೇಕು",hi:"मुझे दवा चाहिए",ta:"எனக்கு மருந்து வேண்டும்",te:"నాకు మందు కావాలి"},
"I AM DEAF":{kn:"ನನಗೆ ಕಿವಿ ಕೇಳಿಸುವುದಿಲ್ಲ",hi:"मुझे सुनाई नहीं देता",ta:"எனக்குக் காது கேட்காது",te:"నాకు వినిపించదు"},
"TAKE ME HOME":{kn:"ನನ್ನನ್ನು ಮನೆಗೆ ಕರೆದುಕೊಂಡು ಹೋಗಿ",hi:"मुझे घर ले चलिए",ta:"என்னை வீட்டுக்கு அழைத்துச் செல்லுங்கள்",te:"నన్ను ఇంటికి తీసుకెళ్ళండి"},
"GIVE ME FOOD":{kn:"ನನಗೆ ಊಟ ಕೊಡಿ",hi:"मुझे खाना दीजिए",ta:"எனக்கு உணவு கொடுங்கள்",te:"నాకు భోజనం పెట్టండి"},
"HELLO":{kn:"ನಮಸ್ಕಾರ",hi:"नमस्ते",ta:"வணக்கம்",te:"నమస్కారం"},
"PLEASE HELP ME":{kn:"ದಯವಿಟ್ಟು ನನಗೆ ಸಹಾಯ ಮಾಡಿ",hi:"कृपया मेरी मदद कीजिए",ta:"தயவுசெய்து எனக்கு உதவுங்கள்",te:"దయచేసి నాకు సహాయం చేయండి"},
"HOW ARE YOU":{kn:"ನೀವು ಹೇಗಿದ್ದೀರಿ",hi:"आप कैसे हैं",ta:"நீங்கள் எப்படி இருக்கிறீர்கள்",te:"మీరు ఎలా ఉన్నారు"},
"HI I AM FINE":{kn:"ನಮಸ್ಕಾರ, ನಾನು ಚೆನ್ನಾಗಿದ್ದೇನೆ",hi:"नमस्ते, मैं ठीक हूँ",ta:"வணக்கம், நான் நலமாக இருக்கிறேன்",te:"నమస్కారం, నేను బాగున్నాను"},
"PLEASE STOP":{kn:"ದಯವಿಟ್ಟು ನಿಲ್ಲಿಸಿ",hi:"कृपया रुकिए",ta:"தயவுசெய்து நிறுத்துங்கள்",te:"దయచేసి ఆపండి"},
"SHOW ME DIRECTION":{kn:"ನನಗೆ ದಾರಿ ತೋರಿಸಿ",hi:"मुझे रास्ता दिखाइए",ta:"எனக்கு வழி காட்டுங்கள்",te:"నాకు దారి చూపించండి"},
"GOOD EVENING":{kn:"ಶುಭ ಸಂಜೆ",hi:"शुभ संध्या",ta:"மாலை வணக்கம்",te:"శుభ సాయంత్రం"},
"GOOD AFTERNOON":{kn:"ಶುಭ ಮಧ್ಯಾಹ್ನ",hi:"शुभ दोपहर",ta:"மதிய வணக்கம்",te:"శుభ మధ్యాహ్నం"},
"PLEASE REPEAT":{kn:"ದಯವಿಟ್ಟು ಮತ್ತೊಮ್ಮೆ ಹೇಳಿ",hi:"कृपया दोहराइए",ta:"தயவுசெய்து மீண்டும் சொல்லுங்கள்",te:"దయచేసి మళ్ళీ చెప్పండి"},
"WAIT HERE":{kn:"ಇಲ್ಲಿ ಕಾಯಿರಿ",hi:"यहाँ रुकिए",ta:"இங்கே காத்திருங்கள்",te:"ఇక్కడ ఆగండి"},
"CALL AN AMBULANCE":{kn:"ಆಂಬ್ಯುಲೆನ್ಸ್ ಕರೆಯಿರಿ",hi:"एम्बुलेंस बुलाइए",ta:"ஆம்புலன்ஸை அழையுங்கள்",te:"అంబులెన్స్‌ను పిలవండి"},
"GOOD NIGHT":{kn:"ಶುಭ ರಾತ್ರಿ",hi:"शुभ रात्रि",ta:"இனிய இரவு",te:"శుభ రాత్రి"},
"I AM DUMB":{kn:"ನನಗೆ ಮಾತನಾಡಲು ಆಗುವುದಿಲ್ಲ",hi:{m:"मैं बोल नहीं सकता",f:"मैं बोल नहीं सकती"},ta:"என்னால் பேச முடியாது",te:"నేను మాట్లాడలేను"},
"I AM THIRSTY":{kn:"ನನಗೆ ಬಾಯಾರಿಕೆಯಾಗಿದೆ",hi:"मुझे प्यास लगी है",ta:"எனக்கு தாகமாக இருக்கிறது",te:"నాకు దాహంగా ఉంది"},
"I AM FINE":{kn:"ನಾನು ಚೆನ್ನಾಗಿದ್ದೇನೆ",hi:"मैं ठीक हूँ",ta:"நான் நலமாக இருக்கிறேன்",te:"నేను బాగున్నాను"},
"GOOD MORNING":{kn:"ಶುಭೋದಯ",hi:"सुप्रभात",ta:"காலை வணக்கம்",te:"శుభోదయం"},
"NO PROBLEM":{kn:"ಯಾವುದೇ ತೊಂದರೆ ಇಲ್ಲ",hi:"कोई बात नहीं",ta:"பரவாயில்லை",te:"ఏమీ పర్వాలేదు"},
"NOT AT ALL":{kn:"ಸ್ವಲ್ಪವೂ ಇಲ್ಲ",hi:"बिल्कुल नहीं",ta:"சிறிதும் இல்லை",te:"అస్సలు కాదు"},
"I AM BUSY":{kn:"ನಾನು ಬ್ಯುಸಿ ಇದ್ದೇನೆ",hi:"मैं व्यस्त हूँ",ta:"நான் பிஸியாக இருக்கிறேன்",te:"నేను బిజీగా ఉన్నాను"},
"SEE YOU":{kn:"ಮತ್ತೆ ಸಿಗೋಣ",hi:"फिर मिलेंगे",ta:"மீண்டும் சந்திப்போம்",te:"మళ్ళీ కలుద్దాం"},
"I DID NOT UNDERSTAND":{kn:"ನನಗೆ ಅರ್ಥವಾಗಲಿಲ್ಲ",hi:"मुझे समझ नहीं आया",ta:"எனக்குப் புரியவில்லை",te:"నాకు అర్థం కాలేదు"}
};
function norm(s){return String(s).toUpperCase().replace(/[^A-Z0-9 ]/g,' ').replace(/\s+/g,' ').trim();}
var N={};for(var k in T){N[norm(k)]=T[k];}
var CODE={en:"en-IN",kn:"kn-IN",hi:"hi-IN",ta:"ta-IN",te:"te-IN"};
var last=-1,on=false,voices=[];
function load(){voices=window.speechSynthesis?speechSynthesis.getVoices():[];}
if(window.speechSynthesis){load();speechSynthesis.onvoiceschanged=load;}
function voiceFor(l){var c=CODE[l].toLowerCase();
  for(var i=0;i<voices.length;i++){if(voices[i].lang.replace('_','-').toLowerCase()===c)return voices[i];}
  for(var j=0;j<voices.length;j++){if(voices[j].lang.toLowerCase().indexOf(l)===0)return voices[j];}
  return null;}
function say(text,l){
  if(!window.speechSynthesis){document.getElementById('st').textContent='This browser cannot speak. Use Chrome.';return;}
  speechSynthesis.cancel();
  var u=new SpeechSynthesisUtterance(text);u.lang=CODE[l];
  var v=voiceFor(l);if(v)u.voice=v;
  document.getElementById('st').textContent=v?('Speaking ('+v.lang+')'):('No '+l.toUpperCase()+' voice found: install it in Android Settings > Text-to-speech');
  speechSynthesis.speak(u);}
function tx(word,l){
  if(l==='en')return word;
  var e=N[norm(word)];if(!e||!e[l])return null;
  var v=e[l];if(typeof v==='object')v=v[document.getElementById('gender').value];
  return v;}
function show(word){
  var l=document.getElementById('lang').value,t=tx(word,l),missing=(l!=='en'&&!t);
  if(missing)t=word;
  document.getElementById('en').textContent=word;
  document.getElementById('tr').textContent=t;
  if(missing){if(on)say(t,'en');
    document.getElementById('st').textContent='No '+l.toUpperCase()+' translation stored for "'+word+'" - speaking English. Add it to the table in the sketch.';return;}
  if(on)say(t,l);}
document.getElementById('lang').onchange=function(){document.getElementById('gender').style.display=(this.value==='hi')?'inline-block':'none';};
document.getElementById('go').onclick=function(){on=true;this.style.display='none';
  document.getElementById('st').textContent='Listening for the glove...';
  say(document.getElementById('lang').value==='en'?'Ready':T["HELLO"][document.getElementById('lang').value],document.getElementById('lang').value);};
document.getElementById('test').onclick=function(){var l=document.getElementById('lang').value;
  say(l==='en'?'Hello':T["HELLO"][l],l);};
setInterval(function(){
  fetch('/latest',{cache:'no-store'}).then(function(r){return r.text();}).then(function(t){
    var k=t.indexOf('|'),id=parseInt(t.substring(0,k)),word=t.substring(k+1).trim().toUpperCase();
    if(id!==last){var first=(last===-1);last=id;if(!first&&word)show(word);}
  }).catch(function(){document.getElementById('st').textContent='Cannot reach the glove. Check Wi-Fi.';});
},300);
</script></body></html>
)rawliteral";

// ---------- State ----------
WebServer server(80);
unsigned long messageId = 0;                // increases by 1 for every word sent
String latestWord = "";

uint8_t lastKey = 255;
unsigned long startTime = 0;
bool alreadySent = false;
Tilt currentTilt = FACE_UP;                 // remembered between readings (dead zone)

// Average a few ADC reads to reduce the ESP32's ADC noise.
int readFlex(int pin) {
  long sum = 0;
  for (int i = 0; i < 8; i++) sum += analogRead(pin);
  return sum / 8;
}

// Read the 4 flex sensors and build a 4-bit code (1 = bent).
uint8_t readFingerCode() {
  uint8_t code = 0;
  for (int i = 0; i < 4; i++) {
    code = (code << 1) | (readFlex(FLEX_PINS[i]) > threshold[i] ? 1 : 0);
  }
  return code;
}

// Read Z acceleration from the MPU6050 (raw, about +-16384 = 1 g).
int readAccelZ() {
  Wire.beginTransmission(MPU_ADDR);
  Wire.write(0x3B);                         // first accelerometer register
  Wire.endTransmission(false);
  Wire.requestFrom(MPU_ADDR, 6);            // AX, AY, AZ (2 bytes each)
  Wire.read(); Wire.read();                 // skip X
  Wire.read(); Wire.read();                 // skip Y
  int hi = Wire.read();
  int lo = Wire.read();
  return (int16_t)((hi << 8) | lo);         // Z axis
}

// Tilt with a dead zone so it does not flicker when the hand is sideways.
Tilt readTilt() {
  int az = readAccelZ();
  if (az > TILT_DEADZONE)       currentTilt = FACE_UP;
  else if (az < -TILT_DEADZONE) currentTilt = FACE_DOWN;
  return currentTilt;
}

// Look up the word for a code (NULL if there is no match or the word is blank).
const char* findWord(uint8_t code, Tilt tilt) {
  for (int i = 0; i < NUM_GESTURES; i++) {
    if (gestures[i].fingerCode == code && gestures[i].tilt == tilt) {
      return gestures[i].word[0] != '\0' ? gestures[i].word : NULL;
    }
  }
  return NULL;
}

void handlePage()   { server.send_P(200, "text/html; charset=utf-8", PAGE); }
void handleLatest() {
  server.sendHeader("Access-Control-Allow-Origin", "*");
  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "text/plain", String(messageId) + "|" + latestWord);
}

void setup() {
  Serial.begin(115200);
  analogReadResolution(12);                 // 0 - 4095
  analogSetAttenuation(ADC_11db);           // measure the full 0 - 3.3 V range
  Wire.begin(SDA_PIN, SCL_PIN);
  Wire.beginTransmission(MPU_ADDR);         // wake the MPU6050
  Wire.write(0x6B);
  Wire.write(0);
  Wire.endTransmission(true);

#if CALIBRATE
  Serial.println(F("CALIBRATE mode: open and close your hand repeatedly"));
#else
#if USE_ACCESS_POINT
  WiFi.mode(WIFI_AP);
  WiFi.softAP(AP_SSID, AP_PASS);
  Serial.print(F("Join Wi-Fi '")); Serial.print(AP_SSID);
  Serial.print(F("'  then open http://")); Serial.println(WiFi.softAPIP());
#else
  WiFi.mode(WIFI_STA);
  WiFi.begin(STA_SSID, STA_PASS);
  Serial.print(F("Connecting to Wi-Fi"));
  while (WiFi.status() != WL_CONNECTED) { delay(400); Serial.print('.'); }
  Serial.print(F("\nConnected. Open http://")); Serial.println(WiFi.localIP());
#endif
  MDNS.begin("glove");                      // optional name: http://glove.local
  server.on("/", handlePage);
  server.on("/latest", handleLatest);
  server.begin();
  Serial.println(F("Gesture glove ready"));
#endif
}

#if CALIBRATE
int minVal[4] = {4095, 4095, 4095, 4095};
int maxVal[4] = {0, 0, 0, 0};
unsigned long lastPrint = 0;
void loop() {
  for (int i = 0; i < 4; i++) {
    int v = readFlex(FLEX_PINS[i]);
    if (v < minVal[i]) minVal[i] = v;
    if (v > maxVal[i]) maxVal[i] = v;
  }
  if (millis() - lastPrint >= 500) {
    lastPrint = millis();
    for (int i = 0; i < 4; i++) {
      Serial.print(F("F")); Serial.print(i + 1);
      Serial.print(F(": now ")); Serial.print(readFlex(FLEX_PINS[i]));
      Serial.print(F(" min ")); Serial.print(minVal[i]);
      Serial.print(F(" max ")); Serial.print(maxVal[i]);
      Serial.print(F(" -> threshold ")); Serial.print((minVal[i] + maxVal[i]) / 2);
      Serial.print(F("   "));
    }
    Serial.print(F("| AccelZ ")); Serial.println(readAccelZ());
  }
  delay(10);
}
#else
void loop() {
  server.handleClient();                    // answer the phone's requests

  uint8_t code = readFingerCode();
  Tilt tilt = readTilt();
  uint8_t key = (tilt << 4) | code;         // one number for the whole gesture

  if (key != lastKey) {                     // gesture changed: restart the timer
    lastKey = key;
    startTime = millis();
    alreadySent = false;
  } else if (!alreadySent && (millis() - startTime >= HOLD_MS)) {
    const char* w = findWord(code, tilt);   // look the word up in the table
    if (w != NULL) {
      latestWord = w;                       // the phone will pick this up
      messageId++;
#if DEBUG
      Serial.print(F("Sent #")); Serial.print(messageId);
      Serial.print(F(": ")); Serial.println(w);
#endif
    }
#if DEBUG
    else {
      Serial.print(F("Stable but no word. code="));
      Serial.print(code, BIN);
      Serial.print(F(" tilt=")); Serial.println(tilt);
    }
#endif
    alreadySent = true;                     // do not repeat while it is held
  }

  delay(10);
}
#endif
