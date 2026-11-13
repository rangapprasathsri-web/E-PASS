#include <Wire.h>
#include <Adafruit_INA219.h>

Adafruit_INA219 ina219;

#define LED_MAIN     D10
#define LED_WARNING  D8
#define LED_FAILSAFE D9

#define MOSFET_MAIN   D11
#define MOSFET_BACKUP D12

const float V_WARN = 11.8;
const float V_FAIL = 11.2;
const float T_FAIL = 55.0;

const float R_BASE = 0.05;
const float ALPHA  = 0.6;

const float I_RATED = 5.0;
const float BETA    = 30.0;
const float K_P     = 1.3;

unsigned long lastPrintTime = 0;
const unsigned long PRINT_INTERVAL = 2000;

float previousRi = 0.05;

float getRiFactor(float Ri) {
  if (Ri <= 0.05) return 1.0;
  else if (Ri <= 0.08) return 0.85;
  else if (Ri <= 0.12) return 0.65;
  else if (Ri <= 0.18) return 0.40;
  else return 0.20;
}

float getPeukertFactor(float pk) {
  if (pk > 95) return 1.0;
  else if (pk > 90) return 0.9;
  else if (pk > 80) return 0.7;
  else if (pk > 70) return 0.5;
  else return 0.3;
}

float getTempFactor(float temp) {
  if (temp < 35) return 1.0;
  else if (temp < 45) return 0.9;
  else if (temp < 55) return 0.7;
  else return 0.5;
}

void setup() {

  Serial.begin(115200);

  delay(2000);

  Wire.setSDA(PB9);
  Wire.setSCL(PB8);
  Wire.begin();

  if (!ina219.begin()) {
    Serial.println("INA219 NOT FOUND!");
    while (1);
  }

  pinMode(LED_MAIN, OUTPUT);
  pinMode(LED_WARNING, OUTPUT);
  pinMode(LED_FAILSAFE, OUTPUT);

  pinMode(MOSFET_MAIN, OUTPUT);
  pinMode(MOSFET_BACKUP, OUTPUT);

  digitalWrite(MOSFET_MAIN, HIGH);
  digitalWrite(MOSFET_BACKUP, LOW);

  digitalWrite(LED_MAIN, HIGH);
  digitalWrite(LED_WARNING, LOW);
  digitalWrite(LED_FAILSAFE, LOW);

  Serial.println("BMS Started");
}

void loop() {

  float voltage = ina219.getBusVoltage_V();
  float current = ina219.getCurrent_mA() / 1000.0;
  float power   = voltage * current;

  // Mock temperature until DS18B20 is fixed
  float temperature = random(35, 46);

  static float Voc = voltage;

  if (abs(current) < 0.03) {
    Voc = voltage;
  }

  float Ri = previousRi;

  if (abs(current) > 0.05) {

    Ri = R_BASE + ALPHA * (Voc - voltage) / current;

    if (Ri < 0)
      Ri = 0;

    previousRi = Ri;
  }

  float Vth = voltage + (current * Ri);

  float peukert = 100.0 - BETA * pow(current / I_RATED, K_P);
  peukert = constrain(peukert, 60, 100);

  float Ri_factor = getRiFactor(Ri);
  float P_factor  = getPeukertFactor(peukert);
  float T_factor  = getTempFactor(temperature);

  float SOH = (0.5 * Ri_factor) +
              (0.3 * P_factor) +
              (0.2 * T_factor);

  String state = "NORMAL";

  if (voltage < V_FAIL || temperature > T_FAIL) {
    state = "FAILSAFE";
  }
  else if (voltage < V_WARN) {
    state = "WARNING";
  }

  if (state == "NORMAL") {

    digitalWrite(MOSFET_MAIN, HIGH);
    digitalWrite(MOSFET_BACKUP, LOW);

    digitalWrite(LED_MAIN, HIGH);
    digitalWrite(LED_WARNING, LOW);
    digitalWrite(LED_FAILSAFE, LOW);
  }
  else if (state == "WARNING") {

    digitalWrite(MOSFET_MAIN, HIGH);
    digitalWrite(MOSFET_BACKUP, LOW);

    digitalWrite(LED_MAIN, HIGH);
    digitalWrite(LED_WARNING, HIGH);
    digitalWrite(LED_FAILSAFE, LOW);
  }
  else {

    digitalWrite(MOSFET_MAIN, LOW);
    digitalWrite(MOSFET_BACKUP, HIGH);

    digitalWrite(LED_MAIN, LOW);
    digitalWrite(LED_WARNING, LOW);
    digitalWrite(LED_FAILSAFE, HIGH);
  }

  if (millis() - lastPrintTime > PRINT_INTERVAL) {

    lastPrintTime = millis();

    // Dashboard output format:
    // voltage,current,power,temp,health,ri,vth,peukert,state

    Serial.print(voltage, 2);
    Serial.print(",");

    Serial.print(current, 3);
    Serial.print(",");

    Serial.print(power, 2);
    Serial.print(",");

    Serial.print(temperature, 1);
    Serial.print(",");

    Serial.print(SOH * 100, 1);
    Serial.print(",");

    Serial.print(Ri, 4);
    Serial.print(",");

    Serial.print(Vth, 2);
    Serial.print(",");

    Serial.print(peukert, 1);
    Serial.print(",");

    Serial.println(state);
  }
}