#include <WiFi.h>
#include <ThingerESP32.h>
#include "arduino_secrets.h"
#include <OneWire.h>
#include <DallasTemperature.h>

#define ONE_WIRE_BUS1 2  // Pin where the  DS18B20 is connected
#define RELAY_PIN 3      // Pin where the relay is connected
#define LED_PIN 4        // Pin where the LED is connected

// Initialize the OneWire instances for temperature sensors.
OneWire oneWire1(ONE_WIRE_BUS1);
DallasTemperature sensors1(&oneWire1);

// Setup the Thinger.io device connection using credentials from arduino_secrets.h.
ThingerESP32 thing(USERNAME, DEVICE_ID, DEVICE_CREDENTIAL);

// Define control parameters hysteresis and minimum relay on-time.
const float hysteresis = 1.0;
const unsigned long MIN_RELAY_ON_TIME = 30000; // Minimum relay on time in milliseconds

// Temperature stages and durations for carbon resin curing
const int carbonStages[3] = {30, 40, 60};
const int carbonDurations[3] = {1800, 1800, 3600}; // Durations in seconds

// Initialize pointers to the stages and durations arrays and a counter for the number of stages.
const int* stages = carbonStages;
const int* durations = carbonDurations;
int numStages = 3;
int currentStage = 0;
unsigned long stageStartTime = 0;
unsigned long relayOnStartTime = 0;
bool stageStarted = false;
unsigned long remainingTime = 0;

// Flags for managing the curing process and LED state.
bool carbonCuring = false;
bool ledState = false;

void setup() {
  Serial.begin(115200);           // Start serial communication at 115200 baud rate.
  pinMode(RELAY_PIN, OUTPUT);
  pinMode(LED_PIN, OUTPUT);
  digitalWrite(RELAY_PIN, HIGH); // Ensure the relay is off (reversed logic)
  digitalWrite(LED_PIN, LOW);    // Ensure the LED is off

  sensors1.begin();

  thing.add_wifi(SSID, SSID_PASSWORD);

  thing["temp"] >> [](pson & out) {
    sensors1.requestTemperatures(); // request temperature values
    float temp1 = sensors1.getTempCByIndex(0); //read the value 
    out["temp1"] = temp1; // output the current temperature 
  };

  // Define a Thinger.io resource for displaying the stage and remaining time of the curing process.
  thing["stage_and_time"] >> [](pson & out) {
    out["remaining_time"] = remainingTime; // Output the remaining time for the current stage
    out["stage"] = currentStage + 1; // Output the current stage number
  };

  thing["GPIO_4"] << [](pson & in) {
    if (in.is_empty()) {
      in = (bool)digitalRead(LED_PIN); // Get the current state of GPIO 4
    } else {
      carbonCuring = in; // Update carbonCuring state
      digitalWrite(LED_PIN, in ? HIGH : LOW); // Set GPIO 4 (LED)

      if (in) {
        // Turn on carbon curing when GPIO_4 is on
        Serial.println("Carbon Resin Curing Started by GPIO_4");
        digitalWrite(RELAY_PIN, LOW); // Turn on the heating element (reversed logic)
        // Reset curing process
        currentStage = 0; // reset to first stage
        stageStarted = false; // if false hasn't started 
        relayOnStartTime = millis(); // Record the relay on start time
      } else {
        // Turn off carbon curing when GPIO_4 is off
        Serial.println("Carbon Resin Curing Stopped by GPIO_4");
        digitalWrite(RELAY_PIN, HIGH); // Turn off the heating element (reversed logic)
      }
    }
  };
}

void loop() {
  thing.handle(); // handle Thinger.io connection
  thing.write_bucket("oven", "temp"); // write for bucket

  sensors1.requestTemperatures();
  float currentTemperature1 = sensors1.getTempCByIndex(0);

  // Output temperature to the serial console
  Serial.print("Temperature Sensor 1: ");
  Serial.println(currentTemperature1);

  // If carbon curing process is not active, ensure the relay is off and return
  if (!carbonCuring) {
    digitalWrite(RELAY_PIN, HIGH); // Ensure the relay is off when button not pressed
    delay(1000);
    return;
  }
  unsigned long currentTime = millis();
  if (currentTime - relayOnStartTime < MIN_RELAY_ON_TIME) {
    delay(1000);
    return;
  }

  if (currentStage < numStages) {
    // Target temperature for current stage.
    float targetTemperature = stages[currentStage];
    // Control the relay based on the current and target temperatures.
    if (currentTemperature1 >= targetTemperature) {
      digitalWrite(RELAY_PIN, HIGH); // Turn off the heating element (reversed logic)
      if (!stageStarted) {
        stageStartTime = millis(); // start timer for the current stage
        stageStarted = true;
      }
    } else if (currentTemperature1 <= (targetTemperature - hysteresis)) {
      digitalWrite(RELAY_PIN, LOW); // Turn on the heating element (reversed logic)
    }

    // Continue timing even if temperature drops below the threshold
    if (stageStarted) {
      unsigned long elapsedTime = (currentTime - stageStartTime) / 1000; // Calculate elapsed time in seconds.
      remainingTime = durations[currentStage] - elapsedTime;             // Calculate remaining time for the current stage.

      // Output the remaining time for the current stage to the serial console.
      Serial.print("Stage ");
      Serial.print(currentStage + 1);
      Serial.print(" - Time remaining: ");
      Serial.print(remainingTime / 3600);
      Serial.print("h ");
      Serial.print((remainingTime % 3600) / 60);
      Serial.print("m ");
      Serial.print(remainingTime % 60);
      Serial.println("s");

      if (elapsedTime >= durations[currentStage]) {
        currentStage++;
        stageStarted = false;
      }
    }
  } else {
    digitalWrite(RELAY_PIN, HIGH); // The relay turns off (REVERSED LOGIC)
    carbonCuring = false;
    digitalWrite(LED_PIN, LOW); // LED turns off
  }

  delay(1000); // Update every second
}

