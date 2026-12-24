#pragma once

#include "../../plugins/screen_kit/lab_chrome.h"
#include <afterhours/src/image.h>
#include <afterhours/src/plugins/files.h>
#include <array>
#include <format>
#include <fstream>
#include <memory>
#include <string>
#include <vector>

using namespace afterhours::ui;
using namespace afterhours::ui::imm;

// An asset preview pane. Three containers stb cannot read share one
// decoded-byte budget, so a fourth decode is refused until one is evicted.
struct ImagePreviewLab : ScreenSystem<UIContext<InputAction>> {
  struct Preview {
    std::string title;
    std::string file;
    std::vector<std::uint8_t> encoded;
    afterhours::DecodedImage decoded;
    afterhours::TextureType texture{};
    afterhours::ImageDecodeStatus status =
        afterhours::ImageDecodeStatus::Invalid;
    int width = 0;
    int height = 0;
    bool evicted = false;
  };

  std::vector<Preview> previews;
  std::shared_ptr<afterhours::DecodedByteBudget> budget;
  bool loaded = false;
  std::string status = "Three previews hold the whole budget";

  static std::filesystem::path fixture(const std::string &name) {
    const std::filesystem::path tail =
        std::filesystem::path("vendor/afterhours/tests/fixtures") / name;
    for (const auto &base :
         {std::filesystem::current_path(),
          afterhours::files::get_executable_dir().parent_path(),
          afterhours::files::get_executable_dir()}) {
      if (!base.empty() && std::filesystem::exists(base / tail))
        return base / tail;
    }
    return tail;
  }

  void decode(Preview &preview) {
    auto result = afterhours::decode_image(
        preview.encoded, afterhours::ImageDecodeOptions{.budget = budget});
    preview.status = result.status;
    preview.evicted = false;
    if (!result.ok())
      return;
    preview.decoded = std::move(*result.decoded);
    preview.width = preview.decoded.image.width;
    preview.height = preview.decoded.image.height;
    preview.texture = afterhours::load_texture_from_rgba(
        preview.decoded.image.rgba.data(), preview.width, preview.height);
  }

  void load_once() {
    if (loaded)
      return;
    loaded = true;
    const std::array<std::array<const char *, 2>, 4> files{{
        {"WebP", "quadrants.webp"},
        {"AVIF", "quadrants.avif"},
        {"ICO", "quadrants.ico"},
        {"WebP again", "quadrants.webp"},
    }};
    size_t limit = 0;
    for (const auto &file : files) {
      Preview preview;
      preview.title = file[0];
      preview.file = file[1];
      std::ifstream in(fixture(preview.file), std::ios::binary);
      preview.encoded = {std::istreambuf_iterator<char>(in), {}};
      if (previews.size() < 3) {
        if (const auto size = afterhours::image_size(preview.encoded))
          limit += static_cast<size_t>(size->width) *
                   static_cast<size_t>(size->height) * 4;
      }
      previews.push_back(std::move(preview));
    }
    // Exactly the first three. Guessing a round number would put the
    // refusal somewhere the screen could not explain.
    budget = std::make_shared<afterhours::DecodedByteBudget>(
        std::max<size_t>(limit, 1));
    for (auto &preview : previews)
      decode(preview);
    if (previews[0].status != afterhours::ImageDecodeStatus::Ok)
      status = "Platform formats did not decode here";
  }

  static std::string status_of(const Preview &preview) {
    if (preview.evicted)
      return "Evicted";
    switch (preview.status) {
    case afterhours::ImageDecodeStatus::Ok:
      return "Decoded";
    case afterhours::ImageDecodeStatus::BudgetExhausted:
      return "Budget exhausted";
    case afterhours::ImageDecodeStatus::TooLarge:
      return "Too large";
    case afterhours::ImageDecodeStatus::Cancelled:
      return "Cancelled";
    case afterhours::ImageDecodeStatus::Invalid:
    default:
      return "Could not decode";
    }
  }

  void for_each_with(afterhours::Entity &entity,
                     UIContext<InputAction> &context, float) override {
    load_once();
    auto frame = begin_screen(context, entity, theme_presets::sage_natural(),
                              ScreenOptions{.bg_name = "image_preview_bg",
                                            .centered_stage = true,
                                            .stage_width = 1144,
                                            .lab_defaults = true});
    const float s = frame.s;
    const auto &theme = frame.theme;
    lab::header(frame, "Image preview",
                "The vendor fixtures, decoded by the platform and uploaded.",
                {.title_name = "image_preview_title"});

    for (size_t i = 0; i < previews.size(); ++i) {
      const auto &preview = previews[i];
      const float x = static_cast<float>(i) * 291;
      const std::string slug = std::format("image_preview_{}", i);
      frame.panel(x, 140, 272, 376, slug);
      frame.text(preview.title, x + 18, 158, 180, 30, 24,
                 {.bold = true, .key = 100 + static_cast<int>(i)});
      frame.text(
          status_of(preview), x + 18, 192, 236, 26, 17,
          {.name = slug + "_status",
           .color = preview.status == afterhours::ImageDecodeStatus::Ok &&
                            !preview.evicted
                        ? theme.primary
                        : theme.error,
           .key = 200 + static_cast<int>(i)});
      div(context, mk(frame.root.ent(), 300 + static_cast<int>(i)),
          frame.layout(x + 16, 228, 240, 176)
              .with_custom_background(afterhours::colors::mix(
                  theme.surface, theme.background, 0.35f))
              .with_corner_radius(8 * s)
              .with_ignore_pointer_events());
      if (preview.texture.id != 0 && !preview.evicted) {
        const float w = preview.width == preview.height ? 160.f : 224.f;
        const float h = w * static_cast<float>(preview.height) /
                        static_cast<float>(std::max(preview.width, 1));
        sprite(context, mk(frame.root.ent(), 400 + static_cast<int>(i)),
               preview.texture,
               {0, 0, static_cast<float>(preview.width),
                static_cast<float>(preview.height)},
               frame.layout(x + 16 + (240 - w) / 2, 228 + (176 - h) / 2, w, h)
                   .with_ignore_pointer_events()
                   .with_debug_name(slug + "_image"));
      } else {
        frame.text(preview.evicted ? "Preview freed" : "No preview", x + 16,
                   300, 240, 28, 18,
                   {.muted = true,
                    .alignment = TextAlignment::Center,
                    .key = 450 + static_cast<int>(i)});
      }
      frame.text(preview.file, x + 18, 422, 236, 26, 18,
                 {.key = 500 + static_cast<int>(i)});
      frame.text(preview.width > 0
                     ? std::format("{} x {} · {} encoded bytes", preview.width,
                                   preview.height, preview.encoded.size())
                     : std::format("{} encoded bytes", preview.encoded.size()),
                 x + 18, 454, 240, 24, 15,
                 {.muted = true, .key = 600 + static_cast<int>(i)});
      if (preview.decoded.reserved_bytes > 0)
        frame.text(
            std::format("{} bytes reserved", preview.decoded.reserved_bytes),
            x + 18, 480, 240, 24, 15,
            {.muted = true, .key = 700 + static_cast<int>(i)});
    }

    frame.panel(0, 536, 1144, 144, "image_preview_budget_panel");
    frame.text("Shared decoded-byte budget", 20, 554, 420, 30, 22,
               {.bold = true});
    const size_t reserved = budget ? budget->reserved_bytes() : 0;
    const size_t limit = budget ? budget->limit_bytes() : 1;
    frame.text(std::format("{} of {} bytes reserved", reserved, limit), 20, 590,
               520, 26, 18, {.name = "image_preview_budget", .muted = true});
    div(context, mk(frame.root.ent(), 800),
        frame.layout(20, 628, 700, 18)
            .with_custom_background(
                afterhours::colors::mix(theme.surface, theme.background, 0.35f))
            .with_corner_radius(6 * s)
            .with_ignore_pointer_events());
    div(context, mk(frame.root.ent(), 801),
        frame
            .layout(20, 628,
                    700 * static_cast<float>(reserved) /
                        static_cast<float>(limit),
                    18)
            .with_custom_background(reserved >= limit ? theme.error
                                                      : theme.primary)
            .with_corner_radius(6 * s)
            .with_ignore_pointer_events()
            .with_debug_name("image_preview_budget_fill"));

    if (button(context, mk(frame.root.ent(), 810),
               frame.layout(756, 562, 170, 44)
                   .with_label("Evict AVIF")
                   .with_font(frame.font, pixels(18 * s))
                   .with_background(Theme::Usage::Secondary)
                   .with_corner_radius(8 * s)
                   .with_disabled(previews[1].evicted ||
                                  previews[1].decoded.reserved_bytes == 0)
                   .with_debug_name("image_preview_evict"))) {
      previews[1].decoded.reset();
      if (previews[1].texture.id != 0)
        afterhours::unload_texture(previews[1].texture);
      previews[1].evicted = true;
      status = "AVIF evicted. The fourth decode has room now.";
    }
    if (button(context, mk(frame.root.ent(), 811),
               frame.layout(942, 562, 182, 44)
                   .with_label("Retry WebP")
                   .with_font(frame.font, pixels(18 * s))
                   .with_background(Theme::Usage::Primary)
                   .with_corner_radius(8 * s)
                   .with_disabled(previews[3].status ==
                                  afterhours::ImageDecodeStatus::Ok)
                   .with_debug_name("image_preview_retry"))) {
      decode(previews[3]);
      status = previews[3].status == afterhours::ImageDecodeStatus::Ok
                   ? "Fourth preview decoded"
                   : "Fourth preview still has no room";
    }
    frame.text(status, 756, 626, 368, 44, 17,
               {.name = "image_preview_status", .muted = true});
  }
};

REGISTER_EXAMPLE_SCREEN(image_preview_lab, "System Demos",
                        "WebP, AVIF and ICO inside a shared decode budget",
                        ImagePreviewLab)
