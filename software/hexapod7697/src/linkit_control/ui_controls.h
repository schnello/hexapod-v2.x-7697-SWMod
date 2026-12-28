#pragma once

#include <functional>
#include <vector>

// The include guard of LRemote.h does not work (it never defines the macro).
// Include LRemote only through this file.
#ifndef __LREMOTE_H__
#include <LRemote.h>
#define __LREMOTE_H__
#endif

class Label : public LRemoteLabel {
public:
  Label(const String &text, uint8_t x, uint8_t y, uint8_t w, uint8_t h, RCColorType color = RC_GREY) {
    setText(text);
    setPos(x, y);
    setSize(w, h);
    setColor(color);
  }
};

class Button : public LRemoteButton {
public:
  Button(int id, const String &text, uint8_t x, uint8_t y, uint8_t w, uint8_t h, RCColorType color = RC_GREY) : id_(id) {
    setText(text);
    setPos(x, y);
    setSize(w, h);
    setColor(color);
  }

  int id() const { return id_; }

  // state tracked from received events (see ButtonGroup::update),
  // can be cleared on disconnect unlike LRemote's own last value
  bool pressed() const { return pressed_; }

private:
  friend class ButtonGroup;

  int id_;
  bool pressed_ = false;
};

//
// Tells the web remote which controls are disabled (greyed out, no input).
// LRemote has no function for this, so it is sent as the text of a label that
// the web remote does not show: "#off:" and a hex number, bit n = control n in
// the order of LRemote.addControl(). As a label text it is also correct after
// reconnecting. Not more than 32 controls.
//
class DisabledControls : public Label {
public:
  explicit DisabledControls(const std::vector<LRemoteUIControl *> &controls)
    : Label("#off:0", 0, 0, 0, 0), controls_(controls) {}

  // after LRemote.begin(), sends only changes
  void setDisabled(bool disabled);

private:
  std::vector<LRemoteUIControl *> controls_;
  bool disabled_ = false;
};

//
// Reads the events of several buttons. Use either
//   update()  and Button::pressed(): any number of buttons at the same time
//   process() and a callback:        one button at a time, with auto-repeat
//
class ButtonGroup {
public:
  enum Event {
    DOWN,
    UP,
    REPEAT
  };

  void addControls(const std::vector<Button *> &buttons);

  // called by process() with the id of the button
  void setCallback(std::function<void(int, Event)> callback) { callback_ = callback; }
  void process();

  // take over new button events into Button::pressed()
  void update();

  // forget all pressed states, e.g. after the remote has disconnected
  void reset();

private:
  std::vector<Button *> controls_;
  std::function<void(int, Event)> callback_ = nullptr;
  Button *active_ = nullptr;
  uint32_t repeatTime_ = 0;
  int repeatCount_ = 0;
};

void LRemote_addControls(const std::vector<LRemoteUIControl *> &controls);
