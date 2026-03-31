# ESP32 Smart Spotify Display \& Productivity Timer

## Overview

An ESP32-based smart system that integrates the Spotify Web API to display real-time music playback information on a 16x2 I2C LCD. The system also includes a Pomodoro timer with buzzer alerts and a settings interface controlled via a rotary encoder.

Designed with a non-blocking architecture and WiFi auto-reconnect to ensure smooth and reliable performance.

\---

## Features

* Real-time Spotify track display
* Scrolling text for long track names
* Playback progress bar
* Rotary encoder-based UI
* Pomodoro timer with buzzer alert
* Customizable timer duration
* WiFi auto-reconnect
* Offline mode with last track display

\---

## Hardware Used

* ESP32
* 16x2 I2C LCD Display
* Rotary Encoder
* Buzzer

\---

## Pin Configuration

|Component|GPIO|
|-|-|
|Encoder CLK|25|
|Encoder DT|26|
|Encoder SW|27|
|Buzzer|14|
|LCD SDA|21|
|LCD SCL|22|

\---

## Libraries Required

* WiFi
* WiFiClientSecure
* SpotifyArduino
* ArduinoJson
* LiquidCrystal\_I2C
* ESP32Encoder

\---

## Setup Instructions

1. Open the cloned repo in Arduino IDE
2. Add credentials:

   * WiFi SSID \& Password
   * Spotify Client ID, Secret, Refresh Token
4. Install required libraries
5. Upload to ESP32

\---

## Working

* Connects to WiFi and fetches current Spotify track
* Displays track name (scrolling if needed)
* Shows playback progress using bar
* Encoder controls modes:

  * Spotify Mode
  * Pomodoro Timer
  * Settings Mode
* Button:

  * Start/Stop timer
  * Enter/Exit settings
* Buzzer alerts when timer ends

\---

## Future Improvements

* OLED display
* Mobile app control
* Voice assistant integration

\---

## License

MIT License

