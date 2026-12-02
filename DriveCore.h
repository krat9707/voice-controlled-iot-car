#pragma once
#include <stdint.h>

// Portable motor logic. Positive means the configured forward direction.
struct CoreSettings {
  bool aIsLeft = true;
  bool invertA = false;
  bool invertB = false;
  uint8_t leftPercent = 100;
  uint8_t rightPercent = 100;
};

struct MotorState {
  int current = 0;
  int target = 0;
  int lastSign = 0;
  uint32_t offAt = 0;
};

class DriveCore {
 public:
  static const uint32_t WATCHDOG_MS = 650;
  static const uint32_t TEST_LIMIT_MS = 1200;
  static const uint32_t REVERSAL_PAUSE_MS = 30;
  CoreSettings settings;
  MotorState a, b;
  uint32_t session = 0, lastSequence = 0, lastCommandAt = 0;
  const char* reason = "Stopped";

  bool active() const {
    return a.current || b.current || a.target || b.target;
  }

  void halt(const char* why, uint32_t now, bool revoke = false) {
    stopMotor(a, now);
    stopMotor(b, now);
    testing = false;
    reason = why;
    if (revoke) session = 0;
  }

  void connect(uint32_t id, uint32_t now) {
    halt("Ready", now, true);
    session = id;
    lastSequence = 0;
    lastCommandAt = now;
    lastTickAt = now;
  }

  bool accepts(uint32_t id, uint32_t sequence) const {
    return session && id == session && sequence > lastSequence;
  }

  bool drive(uint32_t id, uint32_t sequence, int x, int y,
             bool rawChannels, uint32_t now) {
    // Expire BEFORE accepting a late heartbeat, even if loop() was delayed.
    checkLimits(now);
    if (!accepts(id, sequence) || x < -255 || x > 255 ||
        y < -255 || y > 255 || (rawChannels && x && y)) return false;
    lastSequence = sequence;
    lastCommandAt = now;
    if (!x && !y) {
      halt("Stopped", now);
      return true;
    }
    if (rawChannels) {
      if (!testing) testStartedAt = now;
      testing = true;
      a.target = limitTest(x);
      b.target = limitTest(y);
      reason = "Channel test";
    } else {
      testing = false;
      const int left = scale(x, settings.leftPercent);
      const int right = scale(y, settings.rightPercent);
      a.target = settings.aIsLeft ? left : right;
      b.target = settings.aIsLeft ? right : left;
      reason = "Driving";
    }
    return true;
  }

  void tick(uint32_t now) {
    checkLimits(now);
    const uint32_t elapsed = now - lastTickAt;
    if (elapsed < 10) return;
    // A delayed main loop must not cause a sudden jump in PWM.
    const int steps = elapsed / 10 > 3 ? 3 : int(elapsed / 10);
    lastTickAt = now;
    tickMotor(a, now, steps * 10);
    tickMotor(b, now, steps * 10);
  }

 private:
  bool testing = false;
  uint32_t testStartedAt = 0, lastTickAt = 0;

  static int sign(int value) { return (value > 0) - (value < 0); }
  static int limitTest(int value) {
    return value < -160 ? -160 : value > 160 ? 160 : value;
  }
  static int scale(int value, uint8_t percent) {
    const int magnitude = value < 0 ? -value : value;
    return sign(value) * ((magnitude * percent + 50) / 100);
  }
  static void stopMotor(MotorState& motor, uint32_t now) {
    if (motor.current) {
      motor.lastSign = sign(motor.current);
      motor.offAt = now;
    }
    motor.current = 0;
    motor.target = 0;
  }
  static void tickMotor(MotorState& motor, uint32_t now, int amount) {
    int goal = motor.target;
    if (motor.current && sign(motor.current) != sign(goal)) goal = 0;
    if (!motor.current && goal && motor.lastSign &&
        sign(goal) != motor.lastSign &&
        uint32_t(now - motor.offAt) < REVERSAL_PAUSE_MS) return;
    const int before = motor.current;
    if (before < goal) motor.current = before + amount > goal ? goal : before + amount;
    if (before > goal) motor.current = before - amount < goal ? goal : before - amount;
    if (motor.current) motor.lastSign = sign(motor.current);
    if (before && !motor.current) motor.offAt = now;
  }
  void checkLimits(uint32_t now) {
    if (active() && uint32_t(now - lastCommandAt) >= WATCHDOG_MS)
      halt("Link timeout - reconnect", now, true);
    else if (testing && uint32_t(now - testStartedAt) >= TEST_LIMIT_MS)
      halt("Test time limit - reconnect", now, true);
  }
};
