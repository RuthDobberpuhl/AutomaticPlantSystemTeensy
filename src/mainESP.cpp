#include <Arduino.h>
#include <LiquidCrystal_I2C.h>
#include <time.h>
#include <Wire.h>
#include <SPI.h>
#include <Adafruit_Sensor.h>
#include <Adafruit_BME280.h>
#include <SparkFun_Qwiic_OLED.h>

Adafruit_BME280 bme; // I2C
// Most common I2C addresses: 0x27 or 0x3F
LiquidCrystal_I2C lcd(0x27, 16, 2);  // (address, columns, rows)
unsigned long delayTime;

// Pin definitions
int lightLED = 13; // Pin for LED indicator
int tempLED = 11; // Pin for temperature indicator
int humidityLED = 10; // Pin for humidity indicator 
int waterLevelLED = 24; // Pin for water level indicator
int moistureSensorPin = 14; //A0; // Pin for moisture sensor
int moisturePowerPin = 5; // Pin to power moisture sensor
int lightSensorPin = 17;//A3; // Pin for light sensor
int waterLevelSensorPin = 6; // Pin for water level sensor
int waterPumpPin = 40; // Pin for water pump control


//threshold values
int moistureThreshold = 35; 
int tempThresholdLow = 17; // degrees Celsius  
int tempThresholdHigh = 25; // degrees Celsius
int humidityThresholdLow = 40; // percentage
int humidityThresholdHigh = 60; // percentage
int lightThresholdDay = 700; // arbitrary light level

//sensor readings
int moistureLevel = 0;
int waterLevelReading = 1; // 1 = OK, 0 = Low
int mositureMax = 0; //4095; // ESP32 ADC max value dry
int mositureMin = 700;    // ESP32 ADC min value wet


//set up OLED display
#if defined(TRANSPARENT)
QwiicTransparentOLED myOLED;
const char * deviceName = "Transparent OLED";

#elif defined(NARROW)
QwiicNarrowOLED myOLED;
const char * deviceName = "Narrow OLED";

#else
QwiicMicroOLED myOLED;
const char * deviceName = "Micro OLED";

#endif

enum SystemState {
    IDLE,
    SENSORS,
    LCDDISPLAY
};

SystemState currentState = IDLE;

void setup() {
  delay(5000);
  Serial.begin(9600);
  delay(1000); // Give time for serial monitor to open

    // mositure sensor set up
    //pinMode(moisturePowerPin, OUTPUT);
    //digitalWrite(moisturePowerPin, LOW); //moisture sensor initially off
    pinMode(moistureSensorPin, INPUT);

    // water pump set up
    pinMode(waterPumpPin, OUTPUT);
    digitalWrite(waterPumpPin, LOW); // water pump initially off  

    // water level sensor set up
    pinMode(waterLevelSensorPin, INPUT);

    // LED pins set up
    pinMode(lightLED, OUTPUT);
    pinMode(tempLED, OUTPUT);
    pinMode(humidityLED, OUTPUT);
    pinMode(waterLevelLED, OUTPUT);
    digitalWrite(lightLED, LOW);
    digitalWrite(tempLED, LOW);
    digitalWrite(humidityLED, LOW);
    digitalWrite(waterLevelLED, LOW);

    // BME280 set up 
    Serial.println(F("BME280 test"));

    while(! bme.begin(0x77, &Wire)) {
        Serial.println("Could not find a valid BME280 sensor, check wiring!");
        delay(100);
    }

    Serial.println("-- Default Test --");
    Serial.println("normal mode, 16x oversampling for all, filter off,");
    Serial.println("0.5ms standby period");
    delayTime = 5000;

    // indoor navigation
    Serial.println("-- Indoor Navigation Scenario --");
    Serial.println("normal mode, 16x pressure / 2x temperature / 1x humidity oversampling,");
    Serial.println("0.5ms standby period, filter 16x");
    bme.setSampling(Adafruit_BME280::MODE_NORMAL,
                    Adafruit_BME280::SAMPLING_X2,  // temperature
                    Adafruit_BME280::SAMPLING_X16, // pressure
                    Adafruit_BME280::SAMPLING_X1,  // humidity
                    Adafruit_BME280::FILTER_X16,
                    Adafruit_BME280::STANDBY_MS_0_5 );

    if(!myOLED.begin()){

        Serial.println("- Device Begin Failed");
        while(1);
    }
    delay(1000);
}

void MositureReading() {
    // read moisture sensor
    //digitalWrite(moisturePowerPin, HIGH); //power on moisture sensor
    delay(100); //wait for sensor to stabilize 
    moistureLevel = analogRead(moistureSensorPin);
    //digitalWrite(moisturePowerPin, LOW); //power off moisture sensor
    moistureLevel = map(moistureLevel, mositureMin, mositureMax, 100, 0); // Map to percentage

    // Logic to activate water pump based on moisture level
    if (moistureLevel < moistureThreshold) {
      myOLED.erase();
      myOLED.setCursor(0, 0);
      myOLED.print("Watering...");
      myOLED.display();
      digitalWrite(waterPumpPin, HIGH); // Turn on water pump
      delay(6000); // Run pump Change to 60000 for 1 minute in real use
      digitalWrite(waterPumpPin, LOW); // Turn off water pump
      myOLED.erase();
      myOLED.setCursor(0, 0);
      myOLED.print("Pump Off");
      myOLED.display();
    }
}

void TemperatureReading() {
    // read temperature sensor
    int tempReading = bme.readTemperature();

    //if temp is not in threshold, turn on led
    if (tempReading < tempThresholdLow || tempReading > tempThresholdHigh) {
      digitalWrite(tempLED, HIGH);
    } else {
      digitalWrite(tempLED, LOW);
    }
}

void HumidityReading() {
    // read humidity sensor
    int humidityReading = bme.readHumidity();

    //if humidity is not in threshold, turn on led
    if (humidityReading < humidityThresholdLow || humidityReading > humidityThresholdHigh) {
      digitalWrite(humidityLED, HIGH);
    } else {
      digitalWrite(humidityLED, LOW);
    }
}

void LightSensor() {

  int lightLevel = analogRead(lightSensorPin);
  if (lightLevel < lightThresholdDay) {
    digitalWrite(lightLED, HIGH);
  } else {
    digitalWrite(lightLED, LOW);
  }
}

void WaterLevelSensor() {
    waterLevelReading = !digitalRead(waterLevelSensorPin);
    //if water level is below threshold, turn on led
    if (waterLevelReading == LOW) { // example threshold 
       digitalWrite(waterLevelLED, HIGH);
    } else {
       digitalWrite(waterLevelLED, LOW);
    }
    }

void loop() {
    switch (currentState) {
        case IDLE:
            delay(1000); // wait for 1 second before checking sensors
            currentState = SENSORS;
            break;

        case SENSORS:
            // Read all sensors
            TemperatureReading();
            HumidityReading();
            LightSensor();
            WaterLevelSensor();
            MositureReading();
            currentState = LCDDISPLAY;
            break;

        case LCDDISPLAY:
              //display readings on lcd
              myOLED.erase();
              myOLED.setCursor(0, 0);
              myOLED.print("Moist:");
              myOLED.print(moistureLevel);
              myOLED.print("%");
              myOLED.setCursor(0, 9);
              myOLED.print("Tmp:");
              myOLED.print(bme.readTemperature());
              myOLED.print("C");
              myOLED.display();
              myOLED.setCursor(0, 18);
              myOLED.print("Hmd:");
              myOLED.print(bme.readHumidity());
              myOLED.print("%");
              myOLED.setCursor(0, 27);
              myOLED.print("Light:");
              myOLED.print(analogRead(lightSensorPin));
              myOLED.display();
            currentState = IDLE;
            break;
    }
} 