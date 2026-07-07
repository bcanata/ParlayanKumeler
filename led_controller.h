#pragma once
#include <Arduino.h>

// Region index → GPIO pin
static const uint8_t LED_PINS[7] = {25, 26, 27, 32, 33, 13, 14};

// Truth values for each region: {A, B, C}
static const bool REGION_ABC[7][3] = {
  {1,0,0}, // 0: only A
  {0,1,0}, // 1: only B
  {0,0,1}, // 2: only C
  {1,1,0}, // 3: A∩B
  {1,0,1}, // 4: A∩C
  {0,1,1}, // 5: B∩C
  {1,1,1}, // 6: A∩B∩C
};

enum AnimState { ANIM_IDLE, ANIM_BOOT, ANIM_REWARD, ANIM_WRONG };

class LedController {
public:
  uint8_t regions = 0; // bitmask of lit regions (bit 0 = region 0)

  void begin() {
    for (int i = 0; i < 7; i++) {
      pinMode(LED_PINS[i], OUTPUT);
      digitalWrite(LED_PINS[i], LOW);
    }
    startAnim(ANIM_BOOT);
  }

  void setRegions(uint8_t mask) {
    regions = mask;
    if (_anim == ANIM_IDLE) _applyRegions();
  }

  void startAnim(AnimState a) {
    _anim = a;
    _step = 0;
    _lastMs = millis();
  }

  void update() {
    if (_anim == ANIM_IDLE) return;
    uint32_t now = millis();
    uint32_t dt = now - _lastMs;

    if (_anim == ANIM_BOOT)   _tickBoot(dt);
    if (_anim == ANIM_REWARD) _tickReward(dt);
    if (_anim == ANIM_WRONG)  _tickWrong(dt);
  }

private:
  AnimState _anim = ANIM_IDLE;
  int _step = 0;
  uint32_t _lastMs = 0;

  void _allOff() { for(int i=0;i<7;i++) digitalWrite(LED_PINS[i],LOW); }
  void _allOn()  { for(int i=0;i<7;i++) digitalWrite(LED_PINS[i],HIGH); }
  void _applyRegions() {
    for(int i=0;i<7;i++) digitalWrite(LED_PINS[i], (regions>>i)&1 ? HIGH : LOW);
  }

  void _tickBoot(uint32_t dt) {
    // sequential light-up 7 LEDs then stop
    if (dt < 120) return;
    _lastMs = millis();
    _allOff();
    if (_step < 7) {
      digitalWrite(LED_PINS[_step], HIGH);
      _step++;
    } else {
      _allOff();
      _anim = ANIM_IDLE;
      _applyRegions();
    }
  }

  void _tickReward(uint32_t dt) {
    // 14 steps: chase fwd + back, then 3 full flashes
    if (dt < 80) return;
    _lastMs = millis();
    _allOff();
    if (_step < 7) {
      digitalWrite(LED_PINS[_step], HIGH);
    } else if (_step < 14) {
      digitalWrite(LED_PINS[13 - _step], HIGH);
    } else if (_step < 20) {
      if (_step % 2 == 0) _allOn();
    } else {
      _anim = ANIM_IDLE;
      _applyRegions();
      return;
    }
    _step++;
  }

  void _tickWrong(uint32_t dt) {
    // 6 steps: 3 short flashes all LEDs
    if (dt < 100) return;
    _lastMs = millis();
    if (_step < 6) {
      if (_step % 2 == 0) _allOn(); else _allOff();
      _step++;
    } else {
      _anim = ANIM_IDLE;
      _applyRegions();
    }
  }
};
