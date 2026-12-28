#include <Arduino.h>

#include "ui_controls.h"

namespace {
  // auto-repeat: first some slow events, then fast ones (ms)
  const int kRepeatSlow = 500;
  const int kRepeatSlowCount = 4;
  const int kRepeatFast = 100;
}

void ButtonGroup::addControls(const std::vector<Button *> &buttons) {
  controls_.insert(controls_.end(), buttons.begin(), buttons.end());
}

void ButtonGroup::process() {
  if (!callback_)
    return;

  if (active_) {
    if (active_->isValueChanged() && active_->getValue() == 0) {
      callback_(active_->id(), UP);
      active_ = nullptr;
    }
    else if (millis() >= repeatTime_) {
      callback_(active_->id(), REPEAT);
      repeatCount_++;
      repeatTime_ = millis() + (repeatCount_ < kRepeatSlowCount ? kRepeatSlow : kRepeatFast);
    }
    return;
  }

  for (auto control : controls_) {
    if (control->isValueChanged() && control->getValue() == 1) {
      // only 1 button can be pressed at the same time within the same group
      active_ = control;
      repeatTime_ = millis() + kRepeatSlow;
      repeatCount_ = 0;
      callback_(control->id(), DOWN);
      return;
    }
  }
}

void ButtonGroup::update() {
  for (auto control : controls_) {
    if (control->isValueChanged())
      control->pressed_ = control->getValue() == 1;
  }
}

void ButtonGroup::reset() {
  for (auto control : controls_)
    control->pressed_ = false;
  active_ = nullptr;
}

void DisabledControls::setDisabled(bool disabled) {
  if (disabled == disabled_)
    return;
  disabled_ = disabled;

  uint32_t mask = 0;
  if (disabled) {
    for (auto control : controls_)
      mask |= (uint32_t)1 << control->m_controlIndex;
  }
  updateText("#off:" + String(mask, HEX));
}

void LRemote_addControls(const std::vector<LRemoteUIControl *> &controls) {
  for (auto control : controls)
    LRemote.addControl(*control);
}
