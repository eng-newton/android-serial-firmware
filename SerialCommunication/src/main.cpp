
/*
 * ============================================================
 * SERIAL2ANDROID ESP32 FIRMWARE
 * Board: ESP32 DevKit V1 (ESP32-WROOM-32)
 *
 * USB Serial: 115200 baud
 * Bluetooth: Classic Bluetooth SPP
 * Device: Serial2Android-ESP32
 *
 * COMMANDS:
 * PING
 * HELP
 * STATUS
 * LED_ON
 * LED_OFF
 * TOGGLE
 * BLINK
 * BLINK_STOP
 * INFO
 * RESET_STATE
 * ============================================================
 */

#include <Arduino.h>
#include <BluetoothSerial.h>
#include <esp_system.h>

// ---------------- CONFIGURATION ----------------

#define LED_PIN 2

#define LED_ON_LEVEL HIGH
#define LED_OFF_LEVEL LOW

#define BLINK_INTERVAL 500

BluetoothSerial SerialBT;

const char* DEVICE_NAME = "Serial2Android-ESP32";

// ---------------- DEVICE STATE ----------------

bool ledState = false;
bool blinkEnabled = false;

unsigned long previousBlink = 0;

String usbBuffer = "";
String bluetoothBuffer = "";

// ---------------- LED CONTROL ----------------

void setLed(bool state) {

    ledState = state;

    digitalWrite(
        LED_PIN,
        ledState ? LED_ON_LEVEL : LED_OFF_LEVEL
    );
}

// ---------------- RESPONSE ----------------

void sendResponse(Stream& output, String message) {

    output.println(message);
}

// ---------------- COMMAND PROCESSOR ----------------

void processCommand(String command, Stream& output) {

    command.trim();
    command.toUpperCase();

    if (command.length() == 0) return;

    if (command == "PING") {

        sendResponse(output, "PONG");

    }

    else if (command == "HELP") {

        output.println("COMMANDS:");
        output.println("PING");
        output.println("HELP");
        output.println("STATUS");
        output.println("LED_ON");
        output.println("LED_OFF");
        output.println("TOGGLE");
        output.println("BLINK");
        output.println("BLINK_STOP");
        output.println("INFO");
        output.println("RESET_STATE");

    }

    else if (command == "LED_ON") {

        blinkEnabled = false;
        setLed(true);

        sendResponse(output, "OK:LED_ON");

    }

    else if (command == "LED_OFF") {

        blinkEnabled = false;
        setLed(false);

        sendResponse(output, "OK:LED_OFF");

    }

    else if (command == "TOGGLE") {

        blinkEnabled = false;
        setLed(!ledState);

        sendResponse(
            output,
            ledState ? "OK:LED_ON" : "OK:LED_OFF"
        );

    }

    else if (command == "BLINK") {

        blinkEnabled = true;
        previousBlink = millis();

        sendResponse(output, "OK:BLINK_STARTED");

    }

    else if (command == "BLINK_STOP") {

        blinkEnabled = false;
        setLed(false);

        sendResponse(output, "OK:BLINK_STOPPED");

    }

    else if (command == "STATUS") {

        output.print("STATE:LED=");
        output.print(ledState ? "ON" : "OFF");

        output.print(",BLINK=");
        output.println(blinkEnabled ? "ON" : "OFF");

    }

    else if (command == "INFO") {

        output.println("DEVICE:SERIAL2ANDROID_ESP32");
        output.println("BOARD:ESP32_DEVKIT_V1");
        output.println("CHIP:ESP32-WROOM-32");
        output.println("VERSION:1.1.0");
        output.println("INTERFACE:USB,Bluetooth");
        output.println("LED_PIN:2");

    }

    else if (command == "RESET_STATE") {

        blinkEnabled = false;
        setLed(false);

        sendResponse(output, "OK:STATE_RESET");

    }

    else {

        sendResponse(output, "ERROR:UNKNOWN_COMMAND");

    }
}

// ---------------- INPUT HANDLER ----------------

void readSerialInput(
    Stream& input,
    Stream& output,
    String& buffer
) {

    while (input.available()) {

        char incoming = input.read();

        if (incoming == '\n') {

            processCommand(buffer, output);
            buffer = "";

        }

        else if (incoming != '\r') {

            if (buffer.length() < 100) {

                buffer += incoming;

            } else {

                buffer = "";

                output.println("ERROR:COMMAND_TOO_LONG");
            }
        }
    }
}

// ---------------- BLINK ENGINE ----------------

void handleBlink() {

    if (!blinkEnabled) return;

    unsigned long currentTime = millis();

    if (currentTime - previousBlink >= BLINK_INTERVAL) {

        previousBlink = currentTime;

        setLed(!ledState);
    }
}

// ---------------- SETUP ----------------

void setup() {

    pinMode(LED_PIN, OUTPUT);

    setLed(false);

    Serial.begin(115200);

    delay(500);

    Serial.println();
    Serial.println("==============================");
    Serial.println("SERIAL2ANDROID ESP32");
    Serial.println("==============================");

    if (SerialBT.begin(DEVICE_NAME)) {

        Serial.println("BLUETOOTH:STARTED");

    } else {

        Serial.println("BLUETOOTH:FAILED");
    }

    Serial.println("DEVICE:SERIAL2ANDROID_ESP32");
    Serial.println("VERSION:1.1.0");
    Serial.println("READY");

    SerialBT.println("DEVICE:SERIAL2ANDROID_ESP32");
    SerialBT.println("VERSION:1.1.0");
    SerialBT.println("READY");
}

// ---------------- MAIN LOOP ----------------

void loop() {

    // USB Serial communication
    readSerialInput(
        Serial,
        Serial,
        usbBuffer
    );

    // Bluetooth communication
    if (SerialBT.hasClient()) {

        readSerialInput(
            SerialBT,
            SerialBT,
            bluetoothBuffer
        );
    }

    handleBlink();

    delay(2);
}
