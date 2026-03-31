/*
 * ================================================================
 * PROJECT: ESP32 Smart Spotify Display & Productivity Timer
 * Vanshika Jain, March 2026
 * 
 * * DESCRIPTION:
 * An ESP32-based smart system that integrates the Spotify Web API
 * to display real-time music playback information on a 16x2 I2C LCD.
 * The system also includes a Pomodoro timer with buzzer alerts and
 * a settings interface controlled via a rotary encoder.
 *
 * Designed with a non-blocking architecture and fault-tolerant
 * networking to ensure smooth performance and real-time interaction.
 *
 * ================================================================
 * FEATURES:
 * - Real-time Spotify track display (Track name + playback progress)
 * - Scrolling text for long track names (Marquee effect)
 * - Visual progress bar for playback tracking
 * - Pomodoro timer with buzzer alert on completion
 * - Customizable timer duration via settings menu
 * - Rotary encoder-based UI navigation (mode switching + control)
 * - WiFi auto-reconnect for reliable operation
 * - Offline mode displaying last fetched track
 *
 * ================================================================
 * HARDWARE USED:
 * - ESP32
 * - 16x2 I2C LCD Display
 * - Rotary Encoder (CLK, DT, SW)
 * - Buzzer (for timer alert)
 *
 * ================================================================
 * PIN CONFIGURATION:
 * Encoder CLK  -> GPIO 25
 * Encoder DT   -> GPIO 26
 * Encoder SW   -> GPIO 27
 * Buzzer       -> GPIO 14
 *
 * LCD SDA -> GPIO 21
 * LCD SCL -> GPIO 22
 *
 * ================================================================
 * LIBRARIES REQUIRED:
 * - WiFi.h
 * - WiFiClientSecure.h
 * - SpotifyArduino (by witnessmenow)
 * - ArduinoJson
 * - LiquidCrystal_I2C
 * - ESP32Encoder
 * ================================================================
 * WORKING:
 * - Connects to WiFi and fetches current Spotify track
 * - Displays track name with scrolling for long titles
 * - Shows playback progress using a visual bar
 * - Rotary encoder controls system modes:
 *      0 → Spotify Mode
 *      1 → Pomodoro Timer
 *      2 → Settings Mode
 *
 * - Button actions:
 *      - Start/Stop timer
 *      - Enter/Exit settings
 *
 * - Timer completion triggers buzzer alert
 *
 * ================================================================
 * NOTES:
 * - Requires active Spotify playback on linked account
 * - Internet connection required for API functionality
 *
 * ================================================================
 */
 
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <SpotifyArduino.h>
#include <ArduinoJson.h>
#include <LiquidCrystal_I2C.h>
#include <ESP32Encoder.h>

// ---- WIFI ----
const char* ssid     = "YOUR_WIFI";
const char* password = "YOUR_PASS";

// ---- SPOTIFY ----
char clientId[]     = "YOUR_CLIENT_ID";
char clientSecret[] = "YOUR_CLIENT_SECRET";
#define SPOTIFY_REFRESH_TOKEN "YOUR_REFRESH_TOKEN"

// ---- BUZZER ----
#define BUZZER_PIN 14   // change if you used a different GPIO

// ---- LCD ----
LiquidCrystal_I2C lcd(0x27, 16, 2);  // change 0x27 to 0x3F if needed

// ---- ENCODER ----
ESP32Encoder encoder;
#define ENC_CLK 25
#define ENC_DT  26
#define ENC_SW  27

// ---- CLIENT ----
WiFiClientSecure client;
SpotifyArduino spotify(client, clientId, clientSecret, SPOTIFY_REFRESH_TOKEN);

// ---- STATE ----
String trackName = "", scrollText = "", lastTrack = "";
int  progress_ms = 0, duration_ms = 1;
unsigned long lastFetch = 0, lastScroll = 0, lastWiFiCheck = 0, lastTimerTick = 0;
int  scrollIndex = 0;
long lastEncoderValue = 0;
int  mode = 0, lastMode = -1;
bool inSettings = false;
int  pomoDuration = 25, minutes = 25, seconds = 0;
bool timerRunning = false;
bool wifiConnected = false;

// ---- BUZZER HELPER ----
void beep(int times = 3, int onMs = 150, int offMs = 100) {
  for (int i = 0; i < times; i++) {
    digitalWrite(BUZZER_PIN, HIGH);
    delay(onMs);
    digitalWrite(BUZZER_PIN, LOW);
    if (i < times - 1) delay(offMs);
  }
}

void setup() {
  Serial.begin(115200);
  pinMode(BUZZER_PIN, OUTPUT);
  digitalWrite(BUZZER_PIN, LOW);  // ensure buzzer off at boot
  lcd.init();
  lcd.backlight();
  encoder.attachHalfQuad(ENC_DT, ENC_CLK);
  encoder.setCount(0);
  pinMode(ENC_SW, INPUT_PULLUP);
  lcd.print("Connecting...");
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) delay(500);
  wifiConnected = true;
  lcd.clear(); lcd.print("Connected!");
  delay(1000); lcd.clear();
  client.setInsecure();
}

String getProgressBar(int prog, int total) {
  int bars = map(prog, 0, total, 0, 16);
  String bar = "";
  for (int i = 0;    i < bars; i++) bar += "#";
  for (int i = bars; i < 16;   i++) bar += "-";
  return bar;
}

String getScrollingText(String text) {
  if (text.length() <= 16) return text;
  if (millis() - lastScroll > 300) {
    scrollIndex++;
    if (scrollIndex >= (int)text.length()) scrollIndex = 0;
    lastScroll = millis();
  }
  String d = text.substring(scrollIndex);
  if (d.length() < 16)
    d += text.substring(0, 16 - d.length());
  return d.substring(0, 16);
}

void loop() {
  // -- WiFi watchdog --
  if (millis() - lastWiFiCheck > 5000) {
    wifiConnected = (WiFi.status() == WL_CONNECTED);
    if (!wifiConnected) { WiFi.disconnect(); WiFi.begin(ssid, password); }
    lastWiFiCheck = millis();
  }

  // -- Encoder --
  long newVal = encoder.getCount() / 2;
  if (mode == 2 && inSettings) {
    if (newVal != lastEncoderValue) {
      pomoDuration += (newVal > lastEncoderValue) ? 1 : -1;
      pomoDuration = constrain(pomoDuration, 1, 60);
      lastEncoderValue = newVal;
    }
  } else if (newVal != lastEncoderValue) {
    mode += (newVal > lastEncoderValue) ? 1 : -1;
    if (mode > 2) mode = 0;
    if (mode < 0) mode = 2;
    lastEncoderValue = newVal;
  }

  // -- Button --
  if (digitalRead(ENC_SW) == LOW) {
    delay(200);
    if (mode == 2) {
      if (inSettings) { seconds = 0; minutes = pomoDuration; }
      inSettings = !inSettings;
    } else if (mode == 1) {
      timerRunning = !timerRunning;
    }
    while (digitalRead(ENC_SW) == LOW);
  }

  // -- Spotify fetch --
  if (wifiConnected && mode == 0 && millis() - lastFetch > 3000) {
    if (spotify.getCurrentlyPlaying() == 200) {
      trackName   = spotify.currentTrack.name;
      progress_ms = spotify.currentTrack.progress_ms;
      duration_ms = spotify.currentTrack.duration_ms;
      if (trackName != lastTrack) {
        scrollText  = trackName + "   ";
        scrollIndex = 0;
        lastTrack   = trackName;
      }
    } else { trackName = "No Music"; }
    lastFetch = millis();
  }

  // -- Timer tick (non-blocking) --
  if (timerRunning && millis() - lastTimerTick >= 1000) {
    lastTimerTick = millis();
    if (seconds == 0) {
      if (minutes > 0) {
        minutes--; seconds = 59;
      } else {
        // Timer finished — beep 3 times then stop
        timerRunning = false;
        beep(3, 150, 100);
      }
    } else { seconds--; }
  }

  // -- Display --
  if (mode != lastMode) { lcd.clear(); lastMode = mode; }

  if (!wifiConnected) {
    lcd.setCursor(0,0); lcd.print("No Internet     ");
    lcd.setCursor(0,1); lcd.print(lastTrack.substring(0,16));
  } else if (mode == 0) {
    lcd.setCursor(0,0); lcd.print(getScrollingText(scrollText));
    lcd.setCursor(0,1); lcd.print(getProgressBar(progress_ms, duration_ms));
  } else if (mode == 1) {
    lcd.setCursor(0,0); lcd.print("Pomodoro        ");
    String t = String(minutes)+":" + (seconds<10?"0":"") + String(seconds)+"   ";
    lcd.setCursor(0,1); lcd.print(t);
  } else if (mode == 2) {
    lcd.setCursor(0,0); lcd.print("Settings        ");
    lcd.setCursor(0,1);
    if (inSettings) lcd.print("Time: "+String(pomoDuration)+"m   ");
    else            lcd.print("Press to Edit   ");
  }
  delay(50);
}
