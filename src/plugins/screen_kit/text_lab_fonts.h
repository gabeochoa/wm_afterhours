#pragma once

#include <afterhours/ah.h>
#include <afterhours/src/plugins/files.h>
#include <string>

// WM's Japanese atlas has no 。; the kana pack carries U+3000-303F.
namespace text_lab_fonts {

inline constexpr const char *JAPANESE = "TextLabJP";
inline constexpr const char *JAPANESE_ALIAS = "TextLabJapanese";
inline constexpr const char *THAI = "TextLabThai";
inline constexpr const char *KOREAN = "TextLabKR";

inline constexpr const char *KANJI =
    "設定画面文字大行間隔選閉句読点頭来開選字家帰港船市場朝";
inline constexpr const char *HANGUL = "설정화면에서글자크기를바꿉니다";

inline afterhours::ui::fonts::FontRegistry registry() {
  using namespace afterhours::ui::fonts;
  const auto path = [](const char *file) {
    return afterhours::files::get_resource_path("fonts", file).string();
  };
  return {.defs = {
      {.name = JAPANESE, .path = path("NotoSansMonoCJKjp-Bold.otf"),
       .packs = {packs::ascii(), packs::japanese_kana(),
                 packs::from_text(KANJI, "kanji")},
       .load_size = 64, .aliases = {JAPANESE_ALIAS}},
      {.name = THAI, .path = path("NotoSansThai-Regular.ttf"),
       .packs = {packs::ascii(), packs::thai(),
                 packs::from_text("\u200B", "zwsp")},
       .load_size = 64},
      {.name = KOREAN, .path = path("NotoSansMonoCJKkr-Bold.otf"),
       .packs = {packs::ascii(), packs::from_text(HANGUL, "hangul")},
       .load_size = 64}}};
}

// Once per process, under lab names so no other screen's metrics move.
inline afterhours::ui::fonts::RegistryReport ensure_loaded() {
  auto *fonts =
      afterhours::EntityHelper::get_singleton_cmp<afterhours::ui::FontManager>();
  afterhours::ui::fonts::RegistryReport report;
  if (!fonts)
    return report;
  const auto table = registry();
  if (fonts->fonts.contains(JAPANESE)) {
    for (const auto &def : table.defs)
      if (fonts->fonts.contains(def.name))
        report.loaded.push_back(def.name);
    return report;
  }
  return table.load(*fonts);
}

} // namespace text_lab_fonts
