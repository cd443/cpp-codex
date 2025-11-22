#include <Arduino.h>
#include <Bluepad32.h>
#include <ESP32Servo.h>

// Pin assignments
constexpr int ESC_PIN = 18;
constexpr int STEERING_PIN = 19;

// RC pulse limits
constexpr int SERVO_MIN_US = 1000;
constexpr int SERVO_MAX_US = 2000;
constexpr int SERVO_CENTER_US = 1500;

constexpr int ESC_NEUTRAL_US = 1500;
constexpr int ESC_FORWARD_MAX_US = 2000;
constexpr int ESC_BRAKE_MIN_US = 1400;
constexpr int ESC_REVERSE_MIN_US = 1300;

// Deadzones
constexpr int TRIGGER_DEADZONE = 20;
constexpr int STEERING_DEADZONE = 16;

enum class DriveMode {
  Drive,
  Reverse,
};

Servo esc;
Servo steering;
GamepadPtr gamepads[BP32_MAX_GAMEPADS];
DriveMode driveMode = DriveMode::Drive;

int applyDeadzone(int value, int deadzone) {
  if (abs(value) < deadzone) {
    return 0;
  }
  return value;
}

int clampMicroseconds(int value) {
  if (value < SERVO_MIN_US) {
    return SERVO_MIN_US;
  }
  if (value > SERVO_MAX_US) {
    return SERVO_MAX_US;
  }
  return value;
}

void onConnectedGamepad(GamepadPtr gp) {
  for (int i = 0; i < BP32_MAX_GAMEPADS; ++i) {
    if (!gamepads[i]) {
      gamepads[i] = gp;
      break;
    }
  }
  String gamepadName = gp->getModelName();
  Serial.printf("Gamepad connected: %s\n", gamepadName.c_str());
}

void onDisconnectedGamepad(GamepadPtr gp) {
  for (int i = 0; i < BP32_MAX_GAMEPADS; ++i) {
    if (gamepads[i] == gp) {
      gamepads[i] = nullptr;
    }
  }
  Serial.println("Gamepad disconnected");
}

int steeringPulseFor(GamepadPtr gamepad) {
  int rawSteering = applyDeadzone(gamepad->axisX(), STEERING_DEADZONE);
  long pulse = map(rawSteering, -512, 512, SERVO_MIN_US, SERVO_MAX_US);
  return clampMicroseconds(static_cast<int>(pulse));
}

int escPulseDriveMode(int throttle, int brake) {
  if (throttle > TRIGGER_DEADZONE) {
    long pulse = map(throttle, 0, 1023, ESC_NEUTRAL_US, ESC_FORWARD_MAX_US);
    return static_cast<int>(pulse);
  }

  if (brake > TRIGGER_DEADZONE) {
    long pulse = map(brake, 0, 1023, ESC_NEUTRAL_US, ESC_BRAKE_MIN_US);
    return static_cast<int>(pulse);
  }

  return ESC_NEUTRAL_US;
}

int escPulseReverseMode(int throttle, int brake) {
  if (throttle > TRIGGER_DEADZONE) {
    long pulse = map(throttle, 0, 1023, ESC_NEUTRAL_US, ESC_REVERSE_MIN_US);
    return static_cast<int>(pulse);
  }

  if (brake > TRIGGER_DEADZONE) {
    long pulse = map(brake, 0, 1023, ESC_NEUTRAL_US, ESC_FORWARD_MAX_US - 50);
    return static_cast<int>(pulse);
  }

  return ESC_NEUTRAL_US;
}

void processGamepad(GamepadPtr gamepad) {
  if (!gamepad || !gamepad->isConnected()) {
    return;
  }

  if (gamepad->a()) {
    driveMode = DriveMode::Drive;
  }
  if (gamepad->b()) {
    driveMode = DriveMode::Reverse;
  }

  int steeringPulse = steeringPulseFor(gamepad);
  steering.writeMicroseconds(steeringPulse);

  int throttle = gamepad->throttle();
  int brake = gamepad->brake();

  int escPulse = ESC_NEUTRAL_US;
  if (driveMode == DriveMode::Drive) {
    escPulse = escPulseDriveMode(throttle, brake);
  } else {
    escPulse = escPulseReverseMode(throttle, brake);
  }

  esc.writeMicroseconds(clampMicroseconds(escPulse));
}

void setup() {
  Serial.begin(115200);
  while (!Serial) {
    ;
  }

  esc.setPeriodHertz(50);
  steering.setPeriodHertz(50);
  esc.attach(ESC_PIN, SERVO_MIN_US, SERVO_MAX_US);
  steering.attach(STEERING_PIN, SERVO_MIN_US, SERVO_MAX_US);
  esc.writeMicroseconds(ESC_NEUTRAL_US);
  steering.writeMicroseconds(SERVO_CENTER_US);

  BP32.setup(onConnectedGamepad, onDisconnectedGamepad);
  BP32.forgetBluetoothKeys();
  BP32.enableNewBluetoothConnections(true);
}

void loop() {
  BP32.update();

  for (int i = 0; i < BP32_MAX_GAMEPADS; ++i) {
    processGamepad(gamepads[i]);
  }
}
