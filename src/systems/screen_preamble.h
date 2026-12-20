#pragma once

// What a screen header may assume has already been included.
//
// Screens used to be included by main.cpp, under exactly this list, so this
// is the contract they were written against whether or not they say so.
// main.cpp includes it too, and the makefile puts it at the top of every
// generated screen translation unit, so the two cannot drift apart. Trimming
// the list is worth doing, but it means giving the screens that lean on it
// their own includes first.

#include "../game.h"
#include "../headless_screenshots.h"
#include "../preload.h"
#include "../render_backend.h"
#include "../settings.h"
#include "ExampleScreenRegistry.h"
#include <afterhours/src/graphics.h>
#include <afterhours/src/plugins/files.h>
#include <afterhours/src/plugins/profiling.h>
#include <afterhours/src/shutdown.h>
#include <afterhours/src/plugins/ui/text_stroke.h>
