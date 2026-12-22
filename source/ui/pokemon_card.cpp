#include "pokemon_card.h"

#include "gfx/shapes.h"
#include "ui/pokemon_labels.h"
#include "ui/theme.h"

namespace ui {

namespace {

// Space around the card, inside its texture, for the shadow and the highlight.
constexpr int kMargin = 8;
constexpr int kTextureWidth = PokemonCard::kWidth + kMargin * 2;
constexpr int kTextureHeight = PokemonCard::kHeight + kMargin * 2;
constexpr SDL_FRect kCardArea = {kMargin, kMargin, PokemonCard::kWidth, PokemonCard::kHeight};
constexpr float kCornerRadius = 10;

constexpr SDL_Color kShadowColor = {0, 0, 0, 140};
constexpr float kShadowDrop = 2;
constexpr float kShadowSoftness = 10;
constexpr float kHighlightWidth = 5;

constexpr int kBandHeight = 8;
constexpr float kButtonOuterRadius = 14;
constexpr float kButtonInnerRadius = 10;

constexpr float kTextPadding = 6;
constexpr float kNumberTop = 5;
constexpr float kNumberHeight = 24;
constexpr float kIconCenterTop = 82;
constexpr float kIconSize = 96;
constexpr float kSelectedIconSize = 110;
constexpr float kNameTop = 131;
constexpr float kNameHeight = 26;
constexpr float kTypesTop = 161;
constexpr float kTypesGap = 4;

gfx::RoundedRect cardShape(SDL_Color color)
{
   return {kCardArea, kCornerRadius, color};
}

gfx::RoundedRect centeredCircle(float radius, SDL_Color color)
{
   const float centerLeft = kTextureWidth / 2.0f;
   const float centerTop = kTextureHeight / 2.0f;
   return {{centerLeft - radius, centerTop - radius, radius * 2, radius * 2}, radius, color};
}

gfx::RoundedRect shadowShape()
{
   gfx::RoundedRect shadow = cardShape(kShadowColor);
   shadow.area.y += kShadowDrop;
   shadow.softness = kShadowSoftness;
   return shadow;
}

gfx::RoundedRect highlightShape()
{
   gfx::RoundedRect highlight = cardShape(kHighlightColor);
   highlight.area.x -= kHighlightWidth;
   highlight.area.y -= kHighlightWidth;
   highlight.area.w += kHighlightWidth * 2;
   highlight.area.h += kHighlightWidth * 2;
   highlight.radius += kHighlightWidth;
   return highlight;
}

gfx::SurfacePointer paintBackground(const gfx::RoundedRect &surroundingShape)
{
   gfx::SurfacePointer canvas = gfx::createCanvas(kTextureWidth, kTextureHeight);
   const int middle = kTextureHeight / 2;
   const SDL_Rect topHalf = {0, 0, kTextureWidth, middle};
   const SDL_Rect bottomHalf = {0, middle, kTextureWidth, kTextureHeight - middle};
   const SDL_Rect band = {0, middle - kBandHeight / 2, kTextureWidth, kBandHeight};

   gfx::paintRoundedRect(canvas.get(), surroundingShape);
   gfx::paintRoundedRect(canvas.get(), cardShape(kPokeballRedColor), topHalf);
   gfx::paintRoundedRect(canvas.get(), cardShape(gfx::kWhite), bottomHalf);
   gfx::paintRoundedRect(canvas.get(), cardShape(gfx::kBlack), band);
   gfx::paintRoundedRect(canvas.get(), centeredCircle(kButtonOuterRadius, gfx::kBlack));
   gfx::paintRoundedRect(canvas.get(), centeredCircle(kButtonInnerRadius, gfx::kWhite));
   return canvas;
}

} // namespace

PokemonCard::PokemonCard(gfx::Renderer &targetRenderer, gfx::TextureLoader &iconLoader)
   : renderer(targetRenderer),
     textureLoader(iconLoader),
     typeBadge(targetRenderer),
     background(targetRenderer.createTexture(paintBackground(shadowShape()).get())),
     selectedBackground(targetRenderer.createTexture(paintBackground(highlightShape()).get()))
{
}

void PokemonCard::draw(const api::PokemonSummary &pokemon, float left, float top, bool isSelected)
{
   const SDL_FRect textureArea = {left - kMargin, top - kMargin, kTextureWidth, kTextureHeight};
   renderer.drawTexture(isSelected ? selectedBackground.get() : background.get(), textureArea);
   drawIcon(pokemon.iconUrl, left, top, isSelected);

   const float textLeft = left + kTextPadding;
   const float textWidth = kWidth - kTextPadding * 2;
   renderer.drawText("N\u00b0 " + formatNumber(pokemon.number),
                     {textLeft, top + kNumberTop, textWidth, kNumberHeight},
                     gfx::FontSize::Small, gfx::kWhite, gfx::TextAlignment::Center);
   renderer.drawText(formatName(pokemon.name),
                     {textLeft, top + kNameTop, textWidth, kNameHeight}, gfx::FontSize::Medium,
                     gfx::kBlack, gfx::TextAlignment::Center);
   drawTypes(pokemon, left, top + kTypesTop);
}

void PokemonCard::drawIcon(const std::string &iconUrl, float left, float top, bool isSelected)
{
   const float size = isSelected ? kSelectedIconSize : kIconSize;
   const SDL_FRect area = {left + (kWidth - size) / 2, top + kIconCenterTop - size / 2, size, size};
   renderer.drawTexture(textureLoader.find(iconUrl), area);
}

void PokemonCard::drawTypes(const api::PokemonSummary &pokemon, float left, float top)
{
   const bool hasTwoTypes = !pokemon.type2.empty();
   const float totalWidth = hasTwoTypes ? TypeBadge::kWidth * 2 + kTypesGap : TypeBadge::kWidth;
   const float firstLeft = left + (kWidth - totalWidth) / 2;
   typeBadge.draw(pokemon.type, firstLeft, top);
   if (hasTwoTypes) typeBadge.draw(pokemon.type2, firstLeft + TypeBadge::kWidth + kTypesGap, top);
}

} // namespace ui
