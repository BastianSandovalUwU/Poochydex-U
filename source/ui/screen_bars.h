#pragma once

#include "gfx/renderer.h"
#include "ui/pokemon_selection.h"

// The bars at the top and at the bottom that all the screens have.
namespace ui {

constexpr int kHeaderHeight = 64;
constexpr int kFooterHeight = 44;
constexpr int kFooterTop = gfx::kScreenHeight - kFooterHeight;

constexpr float kContentLeft = 52;
constexpr float kContentWidth = gfx::kScreenWidth - kContentLeft * 2;
constexpr SDL_FRect kHeaderContentArea = {kContentLeft, 0, kContentWidth, kHeaderHeight};
constexpr SDL_FRect kFooterContentArea = {kContentLeft, kFooterTop, kContentWidth, kFooterHeight};

// With the position of the selected Pokemon on the right.
void drawHeaderBar(gfx::Renderer &renderer, const PokemonSelection &selection);

// With the available buttons on the right.
void drawFooterBar(gfx::Renderer &renderer, const char *controls);

} // namespace ui
