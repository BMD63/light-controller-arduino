/*
 * Управление освещением с компенсацией света лампы и гистерезисом
 * ATtiny85 / Digispark
 * 
 * PB0 (pin 5) - выход управления освещением
 * PB1 (pin 6) - датчик освещенности (аналоговый вход A1)
 * PB2 (pin 7) - кнопка (запоминание текущего уровня)
 * PB3 (pin 2) - светодиод индикации
 */

#include <Arduino.h>

// Назначение пинов
const int OUTPUT_PIN = 0;      // PB0 - выход управления освещением
const int SENSOR_PIN = A1;     // PB1 - датчик освещенности
const int BUTTON_PIN = 2;      // PB2 - кнопка
const int LED_PIN = 3;         // PB3 - светодиод индикации

// Настройки гистерезиса
const int HYSTERESIS = 30;      // Запас в единицах АЦП (0-1023)
                                // Предотвращает дребезг при переключении

// Состояния системы
enum SystemState {
  STATE_WAITING_DARK,    // Ожидаем темноты (выход ВЫКЛ)
  STATE_WAITING_LIGHT    // Ожидаем рассвета (выход ВКЛ)
};

// Переменные состояния
SystemState currentState = STATE_WAITING_DARK;
bool referenceIsSet = false;     // Установлен ли порог
int referenceLevel = 0;          // Сохраненный уровень освещенности
int turnOnThreshold = 0;         // Порог включения (с гистерезисом)
int turnOffThreshold = 0;        // Порог выключения (с гистерезисом)

// Переменные для кнопки
bool buttonPressed = false;

// Переменные для светодиода
enum LEDMode {
  LED_OFF,
  LED_SOLID,
  LED_SLOW_BLINK,
  LED_CONFIRM_BLINK
};

LEDMode currentLEDMode = LED_SLOW_BLINK;
bool confirmBlinkActive = false;
int confirmBlinkStep = 0;
unsigned long lastConfirmBlinkTime = 0;
const int CONFIRM_BLINK_INTERVAL = 100;
const int CONFIRM_BLINK_CYCLES = 3;

unsigned long lastSlowBlinkTime = 0;
const int SLOW_BLINK_INTERVAL = 500;
bool slowBlinkState = false;

void setup() {
  pinMode(OUTPUT_PIN, OUTPUT);
  digitalWrite(OUTPUT_PIN, LOW);
  
  pinMode(LED_PIN, OUTPUT);
  digitalWrite(LED_PIN, LOW);
  
  pinMode(BUTTON_PIN, INPUT_PULLUP);
  
  currentLEDMode = LED_SLOW_BLINK;
  lastSlowBlinkTime = millis();
}

void loop() {
  int sensorValue = analogRead(SENSOR_PIN);
  bool buttonState = (digitalRead(BUTTON_PIN) == LOW);
  
  // Обработка кнопки
  if (buttonState && !buttonPressed) {
    // Запоминаем текущий уровень освещенности (с выключенной лампой)
    referenceLevel = sensorValue;
    referenceIsSet = true;
    buttonPressed = true;
    
    // Пересчитываем пороги с гистерезисом
    updateThresholds();
    
    // Принудительно устанавливаем состояние ожидания
    currentState = STATE_WAITING_DARK;
    digitalWrite(OUTPUT_PIN, LOW);
    
    startConfirmBlink();
    delay(50);
  } 
  else if (!buttonState && buttonPressed) {
    buttonPressed = false;
  }
  
  // Обработка мигания светодиода
  if (confirmBlinkActive) {
    updateConfirmBlink();
  } else {
    updateNormalLEDMode();
  }
  
  // Основная логика управления (только если есть референс)
  if (referenceIsSet && !confirmBlinkActive) {
    switch (currentState) {
      case STATE_WAITING_DARK:
        // Ждем, когда станет темно (значение датчика растет)
        // sensorValue растет при уменьшении освещенности
        if (sensorValue >= turnOnThreshold) {
          // Включаем лампу
          digitalWrite(OUTPUT_PIN, HIGH);
          
          // Ждем стабилизации датчика (лампа добавила света)
          delay(500);
          
          // Снова читаем значение (уже с включенной лампой)
          int newSensorValue = analogRead(SENSOR_PIN);
          
          // Сохраняем порог выключения = текущий уровень с лампой
          turnOffThreshold = newSensorValue;
          
          // Переходим в состояние ожидания рассвета
          currentState = STATE_WAITING_LIGHT;
        }
        break;
        
      case STATE_WAITING_LIGHT:
        // Ждем, когда станет светло (значение датчика уменьшается)
        // sensorValue уменьшается при увеличении освещенности
        if (sensorValue <= turnOffThreshold) {
          // Выключаем лампу
          digitalWrite(OUTPUT_PIN, LOW);
          
          // Ждем стабилизации датчика
          delay(500);
          
          // Снова читаем значение (уже с выключенной лампой)
          int newSensorValue = analogRead(SENSOR_PIN);
          
          // Сохраняем порог включения = текущий уровень без лампы
          turnOnThreshold = newSensorValue;
          
          // Переходим в состояние ожидания темноты
          currentState = STATE_WAITING_DARK;
        }
        break;
    }
  }
  
  delay(50);
}

// Функция обновления порогов на основе сохраненного уровня
void updateThresholds() {
  // Порог включения: сохраненный уровень (с выключенной лампой) 
  // минус гистерезис (чтобы не срабатывало сразу после выключения)
  turnOnThreshold = referenceLevel - HYSTERESIS;
  
  // Порог выключения: будет обновлен динамически после включения лампы
  // Пока устанавливаем временное значение
  turnOffThreshold = referenceLevel + HYSTERESIS;
  
  // Ограничиваем значения в диапазоне 0-1023
  turnOnThreshold = constrain(turnOnThreshold, 0, 1023);
  turnOffThreshold = constrain(turnOffThreshold, 0, 1023);
}

void startConfirmBlink() {
  confirmBlinkActive = true;
  confirmBlinkStep = 0;
  lastConfirmBlinkTime = millis();
  digitalWrite(LED_PIN, HIGH);
}

void updateConfirmBlink() {
  unsigned long currentTime = millis();
  
  if (currentTime - lastConfirmBlinkTime >= CONFIRM_BLINK_INTERVAL) {
    if (confirmBlinkStep % 2 == 0) {
      digitalWrite(LED_PIN, LOW);
    } else {
      digitalWrite(LED_PIN, HIGH);
    }
    
    confirmBlinkStep++;
    lastConfirmBlinkTime = currentTime;
    
    if (confirmBlinkStep >= CONFIRM_BLINK_CYCLES * 2) {
      confirmBlinkActive = false;
    }
  }
}

void updateNormalLEDMode() {
  LEDMode newMode;
  
  if (!referenceIsSet) {
    newMode = LED_SLOW_BLINK;
  } 
  else if (currentState == STATE_WAITING_LIGHT) {
    newMode = LED_SOLID;  // Лампа включена
  } 
  else {
    newMode = LED_OFF;     // Лампа выключена
  }
  
  if (currentLEDMode != newMode) {
    currentLEDMode = newMode;
    
    if (currentLEDMode == LED_SLOW_BLINK) {
      lastSlowBlinkTime = millis();
      slowBlinkState = false;
      digitalWrite(LED_PIN, LOW);
    } 
    else if (currentLEDMode == LED_SOLID) {
      digitalWrite(LED_PIN, HIGH);
    } 
    else if (currentLEDMode == LED_OFF) {
      digitalWrite(LED_PIN, LOW);
    }
  }
  
  switch (currentLEDMode) {
    case LED_SLOW_BLINK:
      {
        unsigned long currentTime = millis();
        if (currentTime - lastSlowBlinkTime >= SLOW_BLINK_INTERVAL) {
          slowBlinkState = !slowBlinkState;
          digitalWrite(LED_PIN, slowBlinkState ? HIGH : LOW);
          lastSlowBlinkTime = currentTime;
        }
      }
      break;
      
    case LED_SOLID:
    case LED_OFF:
      break;
      
    default:
      break;
  }
}