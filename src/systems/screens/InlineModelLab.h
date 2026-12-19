#pragma once

#include "../../external.h"
#include "../../input_mapping.h"
#include "../../plugins/screen_kit/screen_scaffold.h"
#include "../../theme_presets.h"
#include "../ExampleScreenRegistry.h"
#include "../shapes.h"
#include <afterhours/ah.h>
#include <afterhours/src/drawing_helpers_3d.h>
#include <afterhours/src/image.h>
#include <afterhours/src/plugins/inline_model.h>
#include <cmath>
#include <string>

using namespace afterhours::ui;
using namespace afterhours::ui::imm;

// Inline models and icons. The token stays in the sentence, so a translation
// can move it; layout reserves a box and the model renders once a frame into
// a texture every mention shares. There's no watermelon on disk, so the lab
// builds one: a squashed sphere with stripes painted down its UVs.
struct InlineModelLab : ScreenSystem<UIContext<InputAction>> {
  static void ensure_registered() {
    static bool done = false;
    if (done)
      return;
    done = true;
    auto mesh = afterhours::mesh_sphere(1.f, 24, 36);
    for (auto &v : mesh.vertices) {
      v.x *= 1.35f;
      v.y *= 0.85f;
    }
    static afterhours::ModelType watermelon =
        afterhours::load_model_from_mesh(afterhours::upload_mesh(mesh));
    if (auto skin = afterhours::gen_image_color(256, 128, {46, 120, 62, 255})) {
      for (int x = 0; x < 256; x++)
        for (int y = 0; y < 128; y++) {
          // Wavy dark stripes running pole to pole.
          const float wobble = std::sin(y * 0.14f) * 3.f;
          if (std::fmod(x + wobble + 256.f, 32.f) < 11.f)
            afterhours::draw_pixel(*skin, x, y, {18, 64, 36, 255});
        }
      static afterhours::OwnedTexture texture =
          afterhours::texture_from_image(*skin, 0);
      watermelon.materials[0]
          .maps[raylib::MATERIAL_MAP_DIFFUSE]
          .texture = texture.handle;
    }
    afterhours::InlineModelOptions opts;
    opts.alt = "watermelon";
    afterhours::register_inline_model("watermelon", watermelon, opts);

    if (auto coin = afterhours::gen_image_color(64, 64, {0, 0, 0, 0})) {
      for (int x = 0; x < 64; x++)
        for (int y = 0; y < 64; y++) {
          const float d = std::hypot(x - 32.f, y - 32.f);
          if (d < 29.f)
            afterhours::draw_pixel(
                *coin, x, y,
                d > 24.f ? afterhours::ColorType{176, 124, 28, 255}
                         : afterhours::ColorType{240, 190, 70, 255});
        }
      static afterhours::OwnedTexture texture =
          afterhours::texture_from_image(*coin, 0);
      register_inline_texture("icon:coin", texture.handle, 1.f, "coin");
    }
  }

  void for_each_with(afterhours::Entity &entity,
                     UIContext<InputAction> &context, float) override {
    ensure_registered();
    auto theme = Theme{};
    apply_wm_defaults(theme);
    auto frame = begin_screen(context, entity, theme,
                              ScreenOptions{.bg_name = "inline_model_bg"});
    const float s = frame.s;
    UIStylingDefaults::get().set_grid_snapping(false);
    UIStylingDefaults::get().set_default_font("AtkinsonMock", pixels(20 * s));

    auto text = [&](int id, const std::string &label, float x, float y,
                    float w, float h, float size, const std::string &name = "",
                    bool bold = false) {
      auto config = frame.layout(x, y, w, h)
                        .with_label(label)
                        .with_font("AtkinsonMock", pixels(size * s))
                        .with_custom_text_color(theme.font)
                        .with_ignore_pointer_events()
                        .with_debug_name(name);
      if (bold)
        config.with_font_weight(afterhours::colors::FontWeight::Bold);
      return div(context, mk(frame.root.ent(), id), config);
    };
    auto card = [&](int id, float x, float y, float w, float h,
                    const std::string &name) {
      return div(context, mk(frame.root.ent(), id),
                 shapes::card(theme)
                     .with_size({pixels(w * s), pixels(h * s)})
                     .with_absolute_position(x * s, y * s)
                     .with_corner_radius(12 * s)
                     .with_ignore_pointer_events()
                     .with_debug_name(name));
    };
    auto rich = [&](int id, const std::string &label, float x, float y, float w,
                    float h, float size, const std::string &name,
                    TextOverflow overflow = TextOverflow::Wrap,
                    const std::string &font = "AtkinsonMock") {
      return div(context, mk(frame.root.ent(), id),
                 frame.layout(x, y, w, h)
                     .with_custom_text_color(theme.font)
                     .with_rich_label(label)
                     .with_font(font, pixels(size * s))
                     .with_text_overflow(overflow)
                     .with_ignore_pointer_events()
                     .with_debug_name(name));
    };

    text(0, "Inline models", 48, 24, 700, 42, 32, "inline_title", true);

    card(2, 48, 96, 1184, 132, "inline_main_panel");
    rich(10, "Click on the [model:watermelon] to go home", 80, 132, 1100, 64,
         44, "inline_sentence");

    text(20, "Translations", 48, 252, 400, 30, 20, "", true);
    card(21, 48, 288, 578, 196, "inline_locale_panel");
    // The same sentence in four grammars. Japanese needs no spaces around
    // the token, Thai none at all, and Arabic runs right to left with the
    // letters joined -- the translator doesn't do anything special for any
    // of it.
    rich(22, "คลิกที่ [model:watermelon] เพื่อกลับบ้าน", 80, 304, 514, 48, 36,
         "inline_thai", TextOverflow::Wrap, "NotoSansThai");
    rich(23, "[model:watermelon]をクリックして家に帰る", 80, 356, 514, 44, 26,
         "inline_japanese", TextOverflow::Wrap, "NotoSansJPLab");
    rich(24, "انقر على [model:watermelon] للعودة إلى المنزل", 80, 404, 514,
         60, 46, "inline_arabic", TextOverflow::Wrap, "NotoSansArabic");

    text(30, "Wrap", 654, 252, 400, 30, 20, "", true);
    card(31, 654, 288, 578, 196, "inline_wrap_panel");
    rich(32,
         "The market sells one [model:watermelon] for two [icon:coin], and "
         "the stall by the gate will trade a [model:watermelon] for a story "
         "about the road home.",
         686, 312, 514, 140, 26, "inline_paragraph");

    text(40, "Sizes", 48, 508, 400, 30, 20, "", true);
    card(41, 48, 544, 1184, 140, "inline_sizes_panel");
    rich(42, "small [model:watermelon]", 80, 600, 260, 32, 20, "inline_small",
         TextOverflow::Clip);
    rich(43, "medium [model:watermelon]", 360, 588, 380, 52, 34,
         "inline_medium", TextOverflow::Clip);
    rich(44, "big [model:watermelon]", 780, 566, 420, 96, 64, "inline_big",
         TextOverflow::Clip);
  }
};

REGISTER_EXAMPLE_SCREEN(inline_model_lab, "System Demos",
                        "inline models and icons in translated text",
                        InlineModelLab)
