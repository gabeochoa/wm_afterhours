#pragma once

#include "rl.h"
#include "testing/test_input.h"

namespace game_input {
inline bool IsKeyPressed(int key) {
  if (test_input::test_mode && !test_input::input_queue.empty() &&
      !test_input::key_consumed_this_frame) {
    if (!test_input::input_queue.front().is_char &&
        test_input::input_queue.front().key == key) {
      test_input::input_queue.pop();
      test_input::key_consumed_this_frame = true;
      return true;
    }
  }
  return afterhours::input::is_key_pressed(key);
}

inline bool IsKeyDown(int key) { return afterhours::input::is_key_down(key); }

inline int GetCharPressed() {
  if (test_input::test_mode && !test_input::input_queue.empty() &&
      !test_input::char_consumed_this_frame) {
    if (test_input::input_queue.front().is_char) {
      char c = test_input::input_queue.front().char_value;
      test_input::input_queue.pop();
      test_input::char_consumed_this_frame = true;
      return static_cast<int>(c);
    }
  }
  return afterhours::input::get_char_pressed();
}
} // namespace game_input
