#include <Arduino.h>
#include <FastLED.h>
#include <WiFi.h>
#include "WebServer.h"
#include "secrets.h"
#include <LittleFS.h>

#define LED_PIN 18
#define NUM_LEDS 80

// Function declarations
void initChristmas();
bool christmas();
void solid();
bool white();
CRGB dimColor(CRGB color, float dim);
void setupServer();
void handleWiFi();
bool readByteArg(const char *name, int &value);
void updateBrightness();

// Server
WebServer server(80);
bool serverStarted = false;

// Lighting variables
int mode = 0;
int previousMode = -1;

int brightness = 32;
bool power = true;

bool ledsNeedUpdate = true;

// Button variables
int button = 27;
int lastButtonReading = HIGH;
int buttonState = HIGH;

unsigned long lastDebounceTime = 0;
const unsigned long debounceDelay = 50;

// LED colors
CRGB leds[NUM_LEDS];
CRGB solidColor = CRGB(255, 0, 0);
CRGB originalColors[NUM_LEDS];

const CRGB christmasColors[] = {
    CRGB::Red,
    CRGB::Green
};

void setup() {
    Serial.begin(9600);


    Serial.print("FastLED: ");
    Serial.println(FASTLED_VERSION);

    Serial.print("ESP-IDF: ");
    Serial.println(ESP.getSdkVersion());

    pinMode(button, INPUT_PULLUP);

    if (!LittleFS.begin(true)) {
        Serial.println("LittleFS mount failed");
    } else {
        Serial.println("LittleFS mounted successfully");
        Serial.printf("Total bytes: %u\n", LittleFS.totalBytes());
        Serial.printf("Used bytes: %u\n", LittleFS.usedBytes());

        Serial.println(
            LittleFS.exists("/index.html")
            ? "index.html found"
            : "index.html missing"
        );
    }

    server.serveStatic("/", LittleFS, "/index.html");
    server.serveStatic("/style.css", LittleFS, "/style.css");
    server.serveStatic("/script.js", LittleFS, "/script.js");

    server.on("/api/mode", HTTP_GET, []() {
        String requestedMode = server.arg("mode");

        if (requestedMode == "solid") {
            mode = 0;
        }
        else if (requestedMode == "christmas") {
            mode = 1;
        }
        else if (requestedMode == "white") {
            mode = 2;
        }
        else {
            server.send(400, "text/plain", "Invalid mode");
            return;
        }

        server.send(200, "text/plain", "Mode updated");
    });

    server.on("/api/power", HTTP_GET, []() {
        int requestedPower;
        if (!readByteArg("power", requestedPower) || 
        (requestedPower > 1)) {

            server.send(400, "text/plain", "Missing or invalid power argument");
            return;
        }

        power = requestedPower == 1;
       
        updateBrightness();

        server.send(200, "text/plain", "Power updated");
    });


    // Initialize LED strip
    //FastLED.enableAllDrivers();
    //FastLED.setExclusiveDriver(fl::Bus::FLEX_IO);

    FastLED.addLeds<WS2813, LED_PIN, RGB>(leds, NUM_LEDS)
        .setRgbw(fl::Rgbw(
            4000,
            fl::RGBW_MODE::kRGBWExactColors,
            W0
        ));

    FastLED.setBrightness(brightness);

    // Start connecting without blocking the program
    WiFi.mode(WIFI_STA);
    WiFi.setSleep(false);
    WiFi.setAutoReconnect(true);
    WiFi.begin(ssid, password);

    Serial.println("Connecting to WiFi...");

    // Register endpoints once
    setupServer();

}

void loop() {
    static unsigned long lastDebugTime = 0;

    if (millis() - lastDebugTime >= 1000) {
        lastDebugTime = millis();
        Serial.println("Loop running");
    
    }

    handleWiFi();

    if (serverStarted) {
        server.handleClient();
    }

    // Button debounce
    int buttonReading = digitalRead(button);

    if (buttonReading != lastButtonReading) {
        lastDebounceTime = millis();
    }

    if (millis() - lastDebounceTime > debounceDelay &&
        buttonReading != buttonState) {

        buttonState = buttonReading;

        if (buttonState == LOW) {
            mode = mode == 0 ? 1 : 0;
        }
    }

    lastButtonReading = buttonReading;

    // Initialize patterns when the mode changes
    if (mode != previousMode) {
        switch (mode) {
            case 1:
                initChristmas();
                break;
        }

        previousMode = mode;
        ledsNeedUpdate = true;
    }

    // Execute current pattern
    switch (mode) {
        case 0:
            if (ledsNeedUpdate) {
                solid();
            }
            break;

        case 1:
            if (christmas()) {
                ledsNeedUpdate = true;
            }
            break;
        case 2:
            if (white()) {
                ledsNeedUpdate = true;
            }
            break;
    }

    // Only transmit when necessary
    if (ledsNeedUpdate) {
        Serial.printf("First LED: %d, %d, %d\n",
            leds[0].r,
            leds[0].g,
            leds[0].b
        );

        FastLED.show();
        ledsNeedUpdate = false;
}
}

// ============================
// WIFI
// ============================

void handleWiFi() {
    if (WiFi.status() == WL_CONNECTED) {

        if (!serverStarted) {
            server.begin();
            serverStarted = true;

            Serial.println("WiFi connected!");
            Serial.println(WiFi.localIP());
        }

    } else if (serverStarted) {

        server.stop();
        serverStarted = false;

        Serial.println("WiFi disconnected");
    }
}

// ============================
// INPUT VALIDATION
// ============================

bool readByteArg(const char *name, int &value) {
    if (!server.hasArg(name)) {
        return false;
    }

    String input = server.arg(name);

    if (input.length() == 0) {
        return false;
    }

    int result = 0;

    for (unsigned int i = 0; i < input.length(); i++) {
        char character = input[i];

        if (character < '0' || character > '9') {
            return false;
        }

        result = result * 10 + (character - '0');

        if (result > 255) {
            return false;
        }
    }

    value = result;
    return true;
}

// ============================
// SERVER ENDPOINTS
// ============================

void setupServer() {

    server.on("/solid", HTTP_GET, []() {
        mode = 0;

        server.send(
            200, "text/plain", "Mode set to solid"
        );
    });

    server.on("/christmas", HTTP_GET, []() {
        mode = 1;

        server.send(
            200, "text/plain", "Mode set to Christmas"
        );
    });

    server.on("/color", HTTP_GET, []() {

        int r, g, b;

        if (!readByteArg("r", r) ||
            !readByteArg("g", g) ||
            !readByteArg("b", b)) {

            server.send(
                400,
                "text/plain",
                "RGB parameters must be integers from 0 to 255"
            );
            return;
        }

        solidColor = CRGB(r, g, b);
        Serial.printf("Color received: %d, %d, %d\n", r, g, b);


        if (mode == 0) {
            ledsNeedUpdate = true;
        }

        server.send(
            200, "text/plain", "Color set"
        );
    });

    server.on("/brightness", HTTP_GET, []() {

        int newBrightness;

        if (!readByteArg("b", newBrightness)) {

            server.send(
                400,
                "text/plain",
                "Brightness must be an integer from 0 to 255"
            );

            return;
        }

        brightness = newBrightness;

        FastLED.setBrightness(brightness);
        ledsNeedUpdate = true;

        server.send(
            200, "text/plain", "Brightness set"
        );
    });
}

// ============================
// COLOR FUNCTIONS
// ============================

CRGB dimColor(CRGB color, float dim) {
    return CRGB(
        color.r * dim,
        color.g * dim,
        color.b * dim
    );
}

// ============================
// SOLID PATTERN
// ============================

void solid() {
    fill_solid(leds, NUM_LEDS, solidColor);
}

// ============================
// CHRISTMAS PATTERN
// ============================

void initChristmas() {

    fill_solid(
        leds, NUM_LEDS, CRGB(58, 23, 11)
    );

    for (int i = 0; i < NUM_LEDS; i += 5) {
        originalColors[i] = christmasColors[
            rand() % 2
        ];
    }
}

bool christmas() {
    static unsigned long previousTime = 0;
    static float dim = 0.0;
    static int direction = 1;

    if (millis() - previousTime >= 20) {

        previousTime = millis();

        dim += 0.01 * direction;

        if (dim >= 1.0) {
            dim = 1.0;
            direction = -1;
        }
        else if (dim <= 0.0) {
            dim = 0.0;
            direction = 1;
        }

        for (int i = 0; i < NUM_LEDS; i += 5) {
            leds[i] = dimColor(
                originalColors[i], dim
            );
        }

        return true;
    }

    return false;
}


bool white() {
    fill_solid(leds, NUM_LEDS, CRGB::White);
    return true;
}

void updateBrightness() {
    FastLED.setBrightness(power ? brightness : 0);
    ledsNeedUpdate = true;
}

