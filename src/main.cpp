#include <Arduino.h>

#include "led.h"
#include "debug.h"
#include "wifi-connection.hpp"
#include "ota-handler.hpp"
#include "mqtt-client.hpp"
#include "metronome.hpp"
#include "water-sensor.hpp"

const int LOOP_DURATION = 10000;

const int THRESHOLD_WATERSENSOR_1 = 50;
const int THRESHOLD_WATERSENSOR_2 = 20;

const int BUZZER = D5;

Metronome metronome(LOOP_DURATION);

MqttClient mqtt_client;

WaterSensor water_sensor_1(A0, D1);
WaterSensor water_sensor_2(A0, D2);

// cppcheck-suppress unusedFunction
void setup()
{
  initDebugging();

  // buzzer
  pinMode(BUZZER, OUTPUT);

  // WifiConnection keeps these pointers, so both dependents must live as long
  // as the program does: OtaHandler is a singleton, the MqttClient is global,
  // because loop() publishes the water levels through it.
  mqtt_client.init();

  WifiConnection::getInstance().init({&OtaHandler::getInstance(), &mqtt_client});
}

// cppcheck-suppress unusedFunction
void loop()
{
  char channel[80];
  char buffer[5];
  // D3
  int level1 = water_sensor_1.getLevel();
  strcpy(channel, "WaterLevel1");
  DEBUG_PRINT(channel);
  DEBUG_PRINT(": ");
  DEBUG_PRINT(level1);
  DEBUG_PRINT(" (");
  sprintf(buffer, "%d", level1);
  DEBUG_PRINT(buffer);
  DEBUG_PRINTLN(")");
  mqtt_client.publish(channel, buffer);

  int level2 = water_sensor_2.getLevel();
  strcpy(channel, "WaterLevel2");
  DEBUG_PRINT(channel);
  DEBUG_PRINT(": ");
  DEBUG_PRINT(level2);
  DEBUG_PRINT(" (");
  sprintf(buffer, "%d", level2);
  DEBUG_PRINT(buffer);
  DEBUG_PRINTLN(")");
  mqtt_client.publish(channel, buffer);

  // alert?
  if (level1 > THRESHOLD_WATERSENSOR_1 || level2 > THRESHOLD_WATERSENSOR_2)
  {
    digitalWrite(BUZZER, HIGH);
    delay(2000);
    digitalWrite(BUZZER, LOW);
  }

  metronome.waitForNextCycle();
  OtaHandler::getInstance().handleUpload();
}
