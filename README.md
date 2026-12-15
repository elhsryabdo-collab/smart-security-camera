# Smart Security Camera (ESP32-CAM + PIR + Telegram)

A low-cost smart security camera. When the PIR sensor detects motion, the ESP32-CAM captures a photo and sends it instantly to a Telegram chat. A cooldown timer prevents repeated photos of the same movement.

## Why it is creative and useful

- **Instant alerts with proof:** you get the actual photo on your phone, not just a notification.
- **Very low cost:** no commercial camera, subscription, or cloud server needed.
- **Works anywhere with Wi-Fi:** Telegram delivers the alert wherever you are.
- **Battery-ready:** runs from two Li-ion cells through a 5 V step-down regulator.
- **Easy status feedback:** the flash LED blinks to show ready, connected, sent, or error.

## How it works

1. On boot the ESP32-CAM initializes the camera and connects to Wi-Fi.
2. It sends an "online" message to Telegram and waits 60 s for the PIR sensor to warm up.
3. When the PIR output (IO13) goes HIGH, the camera captures a JPEG photo.
4. The photo is uploaded to the Telegram Bot API (sendPhoto).
5. A 30 s cooldown prevents duplicate photos for the same motion.

## Hardware

| Part | Notes |
|------|-------|
| ESP32-CAM (AI-Thinker) | Camera + Wi-Fi |
| HC-SR501 PIR sensor | Output on IO13 |
| FTDI FT232RL USB-to-TTL programmer | Used only for uploading code |
| 2 x Li-ion 18650 + holder | Power source |
| LM2596 step-down module | Set to 5 V |
| Breadboard + jumper wires | Connections |

## Wiring

| PIR (HC-SR501) | ESP32-CAM |
|----------------|-----------|
| VCC | 5V |
| OUT | IO13 |
| GND | GND |

IO0 must be left disconnected during normal operation.

## Software setup

1. Install Arduino IDE 2.x and the esp32 board package (3.2.1 tested).
2. Install UniversalTelegramBot 1.3.0 and ArduinoJson 6.21.5 (not 7.x).
3. Create a bot with @BotFather and get your chat ID from @userinfobot. Send /start to the bot once.
4. Fill in the Wi-Fi name, password, bot token, and chat ID in the code (2.4 GHz network only).
5. Select Board: AI Thinker ESP32-CAM, Partition Scheme: Huge APP.

## Uploading with FTDI

1. FTDI 5V to 5V, GND to GND, TX to U0R, RX to U0T.
2. Wire IO0 to GND, then press RESET.
3. Press Upload in Arduino IDE.
4. After "Done uploading", remove the IO0-GND wire and press RESET.

## Flash LED signals

| Signal | Meaning |
|--------|---------|
| 2 fast blinks | Camera initialized |
| 3 blinks | Wi-Fi connected |
| 1 long blink | Photo sent |
| 5 fast blinks | Sending failed |

## Security note

Never commit your real Wi-Fi password, bot token, or chat ID. This repo contains placeholders only.

## Team

- Team members: add names and GitHub usernames
- Supervisors: add names
