#pragma once

#include "rl.h"

enum class InputLayer { App, Terminal };

enum class InputAction {
  None,
  WidgetUp,
  WidgetDown,
  WidgetRight,
  WidgetLeft,
  WidgetNext,
  WidgetPress,
  WidgetMod,
  WidgetBack,
  MenuBack,
  PauseButton,
  ToggleUIDebug,
  ToggleUILayoutDebug,
  // Text editing actions
  TextBackspace,
  TextDelete,
  TextHome,
  TextEnd,
  TextSelectAll,
  TextSelectLeft,
  TextSelectRight,
  TextCopy,
  TextCut,
  TextPaste,
  TextWordLeft,
  TextWordRight,
  TextDeleteWordBack,
  TextDeleteWordForward,
  TextDeleteLineBack,
  TextDeleteLineForward,
  TextUndo,
  TextRedo,
  ToggleProfiler,
  ToggleTerminal,
  TerminalDemoJump,
  // At the end, so the actions before them keep their numbers.
  ValueUp,
  ValueDown,
};

inline int to_int(InputAction action) { return static_cast<int>(action); }

inline InputAction from_int(int value) {
  return static_cast<InputAction>(value);
}

inline bool action_matches(int action, InputAction expected) {
  return from_int(action) == expected;
}

using afterhours::input;

inline auto get_mapping() {
  std::map<int, input::ValidInputs> mapping;

  mapping[to_int(InputAction::WidgetUp)] = {
      raylib::KEY_UP,
      raylib::GAMEPAD_BUTTON_LEFT_FACE_UP,
  };

  mapping[to_int(InputAction::WidgetDown)] = {
      raylib::KEY_DOWN,
      raylib::GAMEPAD_BUTTON_LEFT_FACE_DOWN,
  };

  mapping[to_int(InputAction::WidgetLeft)] = {
      raylib::KEY_LEFT,
      raylib::GAMEPAD_BUTTON_LEFT_FACE_LEFT,
  };

  mapping[to_int(InputAction::WidgetRight)] = {
      raylib::KEY_RIGHT,
      raylib::GAMEPAD_BUTTON_LEFT_FACE_RIGHT,
  };

  mapping[to_int(InputAction::WidgetBack)] = {
      raylib::GAMEPAD_BUTTON_LEFT_FACE_UP,
  };

  mapping[to_int(InputAction::WidgetNext)] = {
      raylib::KEY_TAB,
      raylib::GAMEPAD_BUTTON_LEFT_FACE_DOWN,
  };

  mapping[to_int(InputAction::WidgetPress)] = {
      raylib::KEY_ENTER,
      raylib::GAMEPAD_BUTTON_RIGHT_FACE_DOWN,
  };

  mapping[to_int(InputAction::WidgetMod)] = {
      raylib::KEY_LEFT_SHIFT,
  };

  mapping[to_int(InputAction::MenuBack)] = {
      raylib::KEY_ESCAPE,
  };

  mapping[to_int(InputAction::PauseButton)] = {
      raylib::GAMEPAD_BUTTON_MIDDLE_RIGHT};

  mapping[to_int(InputAction::ToggleUIDebug)] = {
      raylib::KEY_GRAVE,
  };

  mapping[to_int(InputAction::ToggleUILayoutDebug)] = {
      raylib::KEY_EQUAL,
  };

  // Text editing
  mapping[to_int(InputAction::TextBackspace)] = {
      raylib::KEY_BACKSPACE,
  };

  mapping[to_int(InputAction::TextDelete)] = {
      raylib::KEY_DELETE,
  };

  // Full type, not the KC alias: the alias is declared below with the
  // chord-based mappings.
  using KeyChord = afterhours::input::KeyChord;
  mapping[to_int(InputAction::TextHome)] = {
      raylib::KEY_HOME,
      KeyChord{raylib::KEY_LEFT, KeyChord::MOD_SUPER},
  };

  mapping[to_int(InputAction::TextEnd)] = {
      raylib::KEY_END,
      KeyChord{raylib::KEY_RIGHT, KeyChord::MOD_SUPER},
  };

  using KC = afterhours::input::KeyChord;

  mapping[to_int(InputAction::TextSelectAll)] = {
      KC{raylib::KEY_A, KC::MOD_CTRL},
      KC{raylib::KEY_A, KC::MOD_SUPER},
  };

  mapping[to_int(InputAction::TextCopy)] = {
      KC{raylib::KEY_C, KC::MOD_CTRL},
      KC{raylib::KEY_C, KC::MOD_SUPER},
  };

  mapping[to_int(InputAction::TextCut)] = {
      KC{raylib::KEY_X, KC::MOD_CTRL},
      KC{raylib::KEY_X, KC::MOD_SUPER},
  };

  mapping[to_int(InputAction::TextPaste)] = {
      KC{raylib::KEY_V, KC::MOD_CTRL},
      KC{raylib::KEY_V, KC::MOD_SUPER},
  };

  // Word-level navigation (Ctrl on Win/Linux, Alt on Mac)
  mapping[to_int(InputAction::TextWordLeft)] = {
      KC{raylib::KEY_LEFT, KC::MOD_CTRL},
      KC{raylib::KEY_LEFT, KC::MOD_ALT},
  };

  mapping[to_int(InputAction::TextWordRight)] = {
      KC{raylib::KEY_RIGHT, KC::MOD_CTRL},
      KC{raylib::KEY_RIGHT, KC::MOD_ALT},
  };

  // Word-level deletion
  mapping[to_int(InputAction::TextDeleteWordBack)] = {
      KC{raylib::KEY_BACKSPACE, KC::MOD_CTRL},
      KC{raylib::KEY_BACKSPACE, KC::MOD_ALT},
  };

  mapping[to_int(InputAction::TextDeleteWordForward)] = {
      KC{raylib::KEY_DELETE, KC::MOD_CTRL},
      KC{raylib::KEY_DELETE, KC::MOD_ALT},
  };

  // Line-level deletion (macOS conventions: Cmd+Backspace, Ctrl+K)
  mapping[to_int(InputAction::TextDeleteLineBack)] = {
      KC{raylib::KEY_BACKSPACE, KC::MOD_SUPER},
  };

  mapping[to_int(InputAction::TextDeleteLineForward)] = {
      KC{raylib::KEY_K, KC::MOD_CTRL},
  };

  // Undo/Redo
  mapping[to_int(InputAction::TextUndo)] = {
      KC{raylib::KEY_Z, KC::MOD_CTRL},
      KC{raylib::KEY_Z, KC::MOD_SUPER},
  };

  mapping[to_int(InputAction::TextRedo)] = {
      KC{raylib::KEY_Z, KC::MOD_CTRL | KC::MOD_SHIFT},
      KC{raylib::KEY_Z, KC::MOD_SUPER | KC::MOD_SHIFT},
      KC{raylib::KEY_Y, KC::MOD_CTRL},
  };

  mapping[to_int(InputAction::ToggleProfiler)] = {raylib::KEY_F3};

  mapping[to_int(InputAction::ToggleTerminal)] = {raylib::KEY_F2};
  mapping[to_int(InputAction::TerminalDemoJump)] = {raylib::KEY_SPACE};

  // Brackets, not the library's Page Up / Page Down default: game.cpp
  // already spends those keys (and the comma and period beside them) on
  // moving between screens, and a value key that also changed the screen
  // would be the silent collision ValueUp/ValueDown exists to prevent.
  // Nothing in this mapping or game.cpp claims either bracket.
  mapping[to_int(InputAction::ValueUp)] = {raylib::KEY_RIGHT_BRACKET};
  mapping[to_int(InputAction::ValueDown)] = {raylib::KEY_LEFT_BRACKET};

  return mapping;
}

inline auto get_layered_mapping() {
  auto terminal = get_mapping();
  terminal.erase(to_int(InputAction::TerminalDemoJump));
  terminal.erase(to_int(InputAction::ToggleProfiler));
  // Brackets are text in the terminal.
  terminal.erase(to_int(InputAction::ValueUp));
  terminal.erase(to_int(InputAction::ValueDown));
  return std::map<InputLayer, std::map<int, input::ValidInputs>>{
      {InputLayer::App, get_mapping()}, {InputLayer::Terminal, std::move(terminal)}};
}

// The frame loop checks a plain ProvidesInputMapping for value-key
// collisions, but ours is layered and its type depends on InputLayer, so
// the loop cannot see it. A layered app has to ask about the active layer
// itself; a screen that takes value keys calls this each frame, which also
// means a runtime remap that fixes a collision clears the refusal.
inline void refresh_layered_value_actions(
    afterhours::ui::UIContext<InputAction> &context) {
  const auto *mapping = afterhours::EntityHelper::get_singleton_cmp<
      afterhours::ProvidesLayeredInputMapping<InputLayer>>();
  if (!mapping)
    return;
  const auto layer = mapping->layers.find(mapping->active_layer);
  if (layer != mapping->layers.end())
    context.refresh_value_actions(layer->second);
}
