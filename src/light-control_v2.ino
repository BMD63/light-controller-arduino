/*
 * Управление освещением V2
 * Порог задается подстроечным резистором
 * ATtiny85 / Digispark
 * 
 * PB0 - выход (лампа)
 * PB1 - датчик освещенности (A1)
 * PB2 - потенциометр настройки порога (A2)
 * PB3 - светодиод индикации
 */

#include <Arduino.h>

// Пины
const int OUTPUT_PIN = 0;      // PB0 - лампа
const int SENSOR_PIN = A1;     // PB1 - датчик освещенности
const int TRIM_PIN = A2;       // PB2 - подстроечник (порог)
const int LED_PIN = 3;         // PB3 - индикация

// Настройки
const int HYSTERESIS = 50;     // Запас при выключении (0-1023)
const int STABLE_DELAY = 500;  // Пауза после включения (мс)

// Состояния
bool lampState = false;        // true = включена
int turnOnThreshold = 0;       // Порог включения (с подстроечника)
int turnOffThreshold = 0;      // Порог выключения (запоминается)

// Для индикации
bool blinkActive = false;
unsigned long lastBlinkTime = 0;
int blinkCount = 0;

void setup() {
  pinMode(OUTPUT_PIN, OUTPUT);
  digitalWrite(OUTPUT_PIN, LOW);
  
  pinMode(LED_PIN, OUTPUT);
  digitalWrite(LED_PIN, LOW);
  
  // Короткое мигание при старте
  blinkConfirm();
}

void loop() {
  // Читаем датчик и потенциометр
  int sensorValue = analogRead(SENSOR_PIN);
  int trimValue = analogRead(TRIM_PIN);
  
  // Порог включения = положение подстроечника
  turnOnThreshold = trimValue;
  
  if (!lampState) {
    // ЛАМПА ВЫКЛЮЧЕНА
    // Ждем когда стемнеет (значение датчика РАСТЕТ)
    if (sensorValue >= turnOnThreshold) {
      // Включаем лампу
      lampState = true;
      digitalWrite(OUTPUT_PIN, HIGH);
      
      // Пауза для стабилизации света от лампы
      delay(STABLE_DELAY);
      
      // Запоминаем уровень освещенности с лампой + запас
      int newSensorValue = analogRead(SENSOR_PIN);
      turnOffThreshold = newSensorValue + HYSTERESIS;
      
      // Ограничиваем максимумом
      if (turnOffThreshold > 1023) turnOffThreshold = 1023;
      
      // Подтверждение включения (короткое мигание)
      blinkConfirm();
    }
  } 
  else {
    // ЛАМПА ВКЛЮЧЕНА
    // Ждем когда рассветет (значение датчика УМЕНЬШАЕТСЯ)
    if (sensorValue <= turnOffThreshold) {
      // Выключаем лампу
      lampState = false;
      digitalWrite(OUTPUT_PIN, LOW);
      
      // Подтверждение выключения (двойное мигание)
      blinkDouble();
    }
  }
  
  // Индикация состояния светодиодом
  updateLED(sensorValue);
  
  delay(50);
}

// Индикация состояния
void updateLED(int sensorValue) {
  if (blinkActive) {
    // Если идет подтверждающее мигание - не мешаем
    return;
  }
  
  if (!lampState) {
    // Лампа выключена - показываем уровень освещенности
    // Чем темнее, тем чаще мигает
    int darkness = 1023 - sensorValue;
    int blinkDelay = map(darkness, 0, 1023, 500, 50);
    
    static unsigned long lastBlink = 0;
    static bool ledState = false;
    
    if (millis() - lastBlink >= blinkDelay) {
      ledState = !ledState;
      digitalWrite(LED_PIN, ledState ? HIGH : LOW);
      lastBlink = millis();
    }
  } else {
    // Лампа включена - светодиод горит постоянно
    digitalWrite(LED_PIN, HIGH);
  }
}

// Короткое мигание (1 раз)
void blinkConfirm() {
  blinkActive = true;
  digitalWrite(LED_PIN, HIGH);
  delay(100);
  digitalWrite(LED_PIN, LOW);
  delay(100);
  blinkActive = false;
}

// Двойное мигание (2 раза)
void blinkDouble() {
  blinkActive = true;
  for (int i = 0; i < 2; i++) {
    digitalWrite(LED_PIN, HIGH);
    delay(100);
    digitalWrite(LED_PIN, LOW);
    delay(100);
  }
  blinkActive = false;
}