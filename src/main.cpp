#include <Arduino.h>
#include <M5Unified.h>

namespace {

// AtomS3 Port A: SCL/yellow=GPIO1, SDA/white=GPIO2.
// HbridgeS_UNIT: SCL=MF, SDA=MR.
constexpr uint8_t kMotorForwardPin = 1;
constexpr uint8_t kMotorReversePin = 2;
constexpr uint8_t kPwmChannel = 0;
constexpr uint32_t kPwmFrequencyHz = 20000;
constexpr uint8_t kPwmResolutionBits = 8;
constexpr uint16_t kStartupKickMs = 150;

enum class MotorLevel : uint8_t {
  Off,
  Low,
  Medium,
  High,
  Count,
};

struct LevelSetting {
  const char* label;
  uint8_t duty;
  uint32_t color;
};

constexpr LevelSetting kLevelSettings[] = {
    {"OFF", 0, TFT_DARKGREY},
    {"LOW", 153, TFT_CYAN},
    {"MED", 204, TFT_YELLOW},
    {"HIGH", 255, TFT_RED},
};

MotorLevel currentLevel = MotorLevel::Off;

const LevelSetting& settingFor(MotorLevel level) {
  return kLevelSettings[static_cast<uint8_t>(level)];
}

void writeMotorDuty(uint8_t duty) {
  digitalWrite(kMotorReversePin, LOW);
  ledcWrite(kPwmChannel, duty);
}

void drawStatus() {
  const auto& setting = settingFor(currentLevel);
  M5.Display.fillScreen(TFT_BLACK);
  M5.Display.setTextDatum(middle_center);
  M5.Display.setTextColor(setting.color, TFT_BLACK);
  M5.Display.setTextSize(2);
  M5.Display.drawString(setting.label,
                        M5.Display.width() / 2,
                        M5.Display.height() / 2 - 10);

  M5.Display.setTextColor(TFT_WHITE, TFT_BLACK);
  M5.Display.setTextSize(1);
  M5.Display.drawString(String(setting.duty * 100 / 255) + "%",
                        M5.Display.width() / 2,
                        M5.Display.height() / 2 + 18);
}

void applyMotorLevel(MotorLevel nextLevel) {
  const bool startsFromStop = currentLevel == MotorLevel::Off &&
                              nextLevel != MotorLevel::Off;
  const uint8_t targetDuty = settingFor(nextLevel).duty;

  if (startsFromStop && targetDuty < 255) {
    writeMotorDuty(255);
    delay(kStartupKickMs);
  }

  writeMotorDuty(targetDuty);
  currentLevel = nextLevel;
  drawStatus();
}

MotorLevel nextMotorLevel(MotorLevel level) {
  const uint8_t next =
      (static_cast<uint8_t>(level) + 1) %
      static_cast<uint8_t>(MotorLevel::Count);
  return static_cast<MotorLevel>(next);
}

}  // namespace

void setup() {
  auto config = M5.config();
  M5.begin(config);

  pinMode(kMotorReversePin, OUTPUT);
  digitalWrite(kMotorReversePin, LOW);

  ledcSetup(kPwmChannel, kPwmFrequencyHz, kPwmResolutionBits);
  ledcAttachPin(kMotorForwardPin, kPwmChannel);
  writeMotorDuty(0);

  M5.Display.setRotation(0);
  drawStatus();
}

void loop() {
  M5.update();
  if (M5.BtnA.wasClicked()) {
    applyMotorLevel(nextMotorLevel(currentLevel));
  }
  delay(5);
}
