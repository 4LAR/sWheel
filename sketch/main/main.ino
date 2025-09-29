#include <ESP32Encoder.h>
#include <driver/ledc.h>

// Пины энкодера
#define CLK 22
#define DT 23

// Пины драйвера мотора BTS7960B
#define RPWM 17  // PWM для правого вращения
#define LPWM 16  // PWM для левого вращения
#define EN 18    // Enable

// Настройки ШИМ
#define PWM_FREQ 20000      // 20 kHz - неслышимая частота
#define PWM_RESOLUTION LEDC_TIMER_8_BIT
#define PWM_CHANNEL_R LEDC_CHANNEL_0
#define PWM_CHANNEL_L LEDC_CHANNEL_1
#define PWM_TIMER LEDC_TIMER_0

ESP32Encoder encoder;

// Переменные для управления мотором
int motorSpeed = 0;  // -255 до +255
int currentPosition = 0;
unsigned long lastPositionTime = 0;

void setupPWM() {
  // Настройка таймера ШИМ
  ledc_timer_config_t timer_conf = {
    .speed_mode = LEDC_LOW_SPEED_MODE,
    .duty_resolution = PWM_RESOLUTION,
    .timer_num = PWM_TIMER,
    .freq_hz = PWM_FREQ,
    .clk_cfg = LEDC_AUTO_CLK
  };
  ledc_timer_config(&timer_conf);

  // Настройка канала для правого вращения (RPWM)
  ledc_channel_config_t channel_conf_r = {
    .gpio_num = RPWM,
    .speed_mode = LEDC_LOW_SPEED_MODE,
    .channel = PWM_CHANNEL_R,
    .intr_type = LEDC_INTR_DISABLE,
    .timer_sel = PWM_TIMER,
    .duty = 0
  };
  ledc_channel_config(&channel_conf_r);

  // Настройка канала для левого вращения (LPWM)
  ledc_channel_config_t channel_conf_l = {
    .gpio_num = LPWM,
    .speed_mode = LEDC_LOW_SPEED_MODE,
    .channel = PWM_CHANNEL_L,
    .intr_type = LEDC_INTR_DISABLE,
    .timer_sel = PWM_TIMER,
    .duty = 0
  };
  ledc_channel_config(&channel_conf_l);
}

void setMotorSpeed(int speed) {
  speed = constrain(speed, -255, 255);

  if (speed > 0) {
    // Вращение вправо
    ledc_set_duty(LEDC_LOW_SPEED_MODE, PWM_CHANNEL_R, speed);
    ledc_set_duty(LEDC_LOW_SPEED_MODE, PWM_CHANNEL_L, 0);
  }
  else if (speed < 0) {
    // Вращение влево
    ledc_set_duty(LEDC_LOW_SPEED_MODE, PWM_CHANNEL_R, 0);
    ledc_set_duty(LEDC_LOW_SPEED_MODE, PWM_CHANNEL_L, -speed);
  }
  else {
    // Остановка
    ledc_set_duty(LEDC_LOW_SPEED_MODE, PWM_CHANNEL_R, 0);
    ledc_set_duty(LEDC_LOW_SPEED_MODE, PWM_CHANNEL_L, 0);
  }

  // Применяем изменения
  ledc_update_duty(LEDC_LOW_SPEED_MODE, PWM_CHANNEL_R);
  ledc_update_duty(LEDC_LOW_SPEED_MODE, PWM_CHANNEL_L);
}

void setup() {
  // Настройка пина Enable
  pinMode(EN, OUTPUT);
  digitalWrite(EN, HIGH);  // Включить драйвер

  // Настройка ШИМ
  setupPWM();

  // Настройка энкодера
  encoder.attachHalfQuad(DT, CLK);
  encoder.setCount(0);

  Serial.begin(115200);
}

void loop() {
  currentPosition = encoder.getCount();

  // Постоянный вывод позиции энкодера
  if (millis() - lastPositionTime > 10) {  // 100 Hz
    Serial.println(currentPosition);
    lastPositionTime = millis();
  }

  // Обработка команд управления мотором
  if (Serial.available() > 0) {
    handleMotorCommand();
  }

  // Управление мотором через нашу функцию
  setMotorSpeed(motorSpeed);

  delay(1);
}

void handleMotorCommand() {
  String command = Serial.readStringUntil('\n');
  command.trim();

  if (command.length() > 0) {
    if (command == "S") {
      // Стоп
      motorSpeed = 0;
    }
    else if (command.startsWith("SPD:")) {
      // Установка скорости: SPD:100 или SPD:-100
      String speedStr = command.substring(4);
      motorSpeed = constrain(speedStr.toInt(), -255, 255);
    }
    else if (command == "C") {
      // Сброс энкодера
      encoder.setCount(0);
    }
    else if (command == "EN") {
      // Включение драйвера
      digitalWrite(EN, HIGH);
    }
    else if (command == "DIS") {
      // Выключение драйвера
      digitalWrite(EN, LOW);
      motorSpeed = 0;
    }
  }
}
