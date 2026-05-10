#include <Arduino.h>


constexpr uint8_t greenLed = 13;
constexpr uint8_t redLed = 14;
constexpr uint8_t buttonPin = 12;
static constexpr uint32_t BlinkInterval = 1000;

volatile bool buttonPressed = false;

enum class LedState
{
  On,
  Off
};
enum class OperationMode
{
  Blinking,
  AlwaysOn,
  AlwaysOff
};

class LED
{
private:
  const uint8_t LED_PIN;

public:
  LED(uint8_t pinNumber) : LED_PIN(pinNumber) {}
  void init()
  {
    pinMode(LED_PIN, OUTPUT);
    set(LedState::Off);
  }
  void set(LedState state)
  {
    digitalWrite(LED_PIN, state == LedState::On ? HIGH : LOW);
  }
};

class Button
{
public:
  static void handleButtonPress()
  {
    buttonPressed = true;
  }
};

LED green(greenLed);
LED red(redLed);

void setup()
{
  Serial.begin(115200);
  green.init();
  red.init();

  pinMode(buttonPin, INPUT_PULLUP);
  // Тепер використовуємо звичайну функцію без IRAM обмежень
  attachInterrupt(digitalPinToInterrupt(buttonPin), Button::handleButtonPress, FALLING);
}

void loop()
{
  unsigned long startMicros = micros();
  static OperationMode currentOperationMode = OperationMode::Blinking;
  static unsigned long previousTime = 0;
  static LedState blinkStatus = LedState::Off;
  static unsigned long lastInterruptTime = 0;

  unsigned long currentTime = millis();

  // 1. Обробка прапорця натискання
  if (buttonPressed)
  {
    buttonPressed = false;

    // Програмний антибрязок (Debounce)
    if (currentTime - lastInterruptTime > 200)
    {
      lastInterruptTime = currentTime;

      // Циклічне перемикання станів
      if (currentOperationMode == OperationMode::Blinking)
        currentOperationMode = OperationMode::AlwaysOn;
      else if (currentOperationMode == OperationMode::AlwaysOn)
        currentOperationMode = OperationMode::AlwaysOff;
      else
        currentOperationMode = OperationMode::Blinking;

      Serial.print("Mode changed to: ");
      switch (currentOperationMode)
      {
      case OperationMode::Blinking:
        Serial.println("Blinking");
        break;
      case OperationMode::AlwaysOn:
        Serial.println("Always On");
        break;
      case OperationMode::AlwaysOff:
        Serial.println("Always Off");
        break;
      }
    }
  }

  // 2. Виконання логіки режимів
  switch (currentOperationMode)
  {
  case OperationMode::Blinking:
    if (currentTime - previousTime >= BlinkInterval)
    {
      previousTime = currentTime;
      blinkStatus = (blinkStatus == LedState::Off) ? LedState::On : LedState::Off;
      green.set(blinkStatus);
      red.set(blinkStatus);
    }
    break;

  case OperationMode::AlwaysOn:
    green.set(LedState::On);
    red.set(LedState::On);
    break;

  case OperationMode::AlwaysOff:
    green.set(LedState::Off);
    red.set(LedState::Off);
    break;
  }
  unsigned long executionTime = micros() - startMicros;
  static uint32_t iteration_count = 0;
  iteration_count ++;
  if (iteration_count >= 1000)
{
  Serial.print("Execution time for 1000 iterations: ");
  Serial.print(executionTime);
  Serial.println(" microseconds");
  iteration_count = 0;
}
}