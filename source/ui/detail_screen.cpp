#include "detail_screen.h"

#include "ui/pokemon_labels.h"
#include "ui/screen_bars.h"
#include "ui/theme.h"

namespace ui {

namespace {

constexpr float kGap = 16;
constexpr float kContentTop = kHeaderHeight + kGap;

constexpr int kPanelLeft = (int)kContentLeft + DetailCard::kWidth + (int)kGap;
constexpr int kPanelWidth = (int)(kContentLeft + kContentWidth) - kPanelLeft;
constexpr float kPanelRadius = 10;
constexpr int kStatsHeight = 290;
constexpr int kAbilitiesHeight = 92;
constexpr int kEntryHeight = 166;
constexpr SDL_FRect kStatsArea = {kPanelLeft, kContentTop, kPanelWidth, kStatsHeight};
constexpr SDL_FRect kAbilitiesArea = {kPanelLeft, kStatsArea.y + kStatsHeight + kGap, kPanelWidth,
                                      kAbilitiesHeight};
constexpr SDL_FRect kEntryArea = {kPanelLeft, kAbilitiesArea.y + kAbilitiesHeight + kGap,
                                  kPanelWidth, kEntryHeight};
static_assert(kEntryArea.y + kEntryHeight == kContentTop + DetailCard::kHeight);
static_assert(kContentTop + DetailCard::kHeight + kGap == kFooterTop);

constexpr float kPanelPadding = 20;
constexpr float kPanelLabelTop = 12;
constexpr float kPanelLabelHeight = 26;
constexpr float kAbilityWidth = 242;
constexpr float kAbilityNameTop = 40;
constexpr float kAbilityNameHeight = 36;
constexpr float kEntryTextTop = 46;
constexpr float kEntryTextHeight = kEntryHeight - kEntryTextTop - kPanelLabelTop;

constexpr float kGenusGap = 20;
// Puts the genus on the same baseline as the name, which has a bigger font.
constexpr float kGenusDrop = 4;
constexpr float kMessageLineHeight = 40;
// The next one first, because it is the most likely to be opened.
constexpr int kPreloadedNeighbors[] = {1, -1};
// Saved details take a few milliseconds: the spinner would only be a flash.
constexpr uint64_t kSpinnerDelayMilliseconds = 200;

std::string abilityLabel(const api::PokemonAbility &ability)
{
   return ability.isHidden ? "Hidden ability" : "Ability " + std::to_string(ability.slot);
}

} // namespace

DetailScreen::DetailScreen(gfx::Renderer &targetRenderer, gfx::TextureLoader &imageLoader,
                           api::DetailLoader &pokemonDetailLoader,
                           PokemonSelection &pokemonSelection)
   : renderer(targetRenderer),
     textureLoader(imageLoader),
     detailLoader(pokemonDetailLoader),
     selection(pokemonSelection),
     detailCard(targetRenderer, imageLoader),
     statsTable(targetRenderer),
     loadingSpinner(targetRenderer),
     statsBackground(targetRenderer.createRoundedRect(kPanelWidth, kStatsHeight, kPanelRadius)),
     abilitiesBackground(
        targetRenderer.createRoundedRect(kPanelWidth, kAbilitiesHeight, kPanelRadius)),
     entryBackground(targetRenderer.createRoundedRect(kPanelWidth, kEntryHeight, kPanelRadius))
{
}

void DetailScreen::open()
{
   isShiny = false;
   requestDetails();
}

void DetailScreen::update(const input::Gamepad &gamepad)
{
   using input::Action;
   int distance = 0;
   if (gamepad.isPressedOrRepeated(Action::PreviousPokemon)) --distance;
   if (gamepad.isPressedOrRepeated(Action::NextPokemon)) ++distance;
   selection.select(selection.index() + distance);
   if (selection.selected().number != requestedNumber) open();

   if (gamepad.isPressed(Action::ToggleShiny)) isShiny = !isShiny;
   const bool canRetry = !detailLoader.errorMessage(requestedNumber).empty();
   if (canRetry && gamepad.isPressed(Action::Retry)) {
      requestMilliseconds = SDL_GetTicks64();
      detailLoader.retry();
   }
}

void DetailScreen::requestDetails()
{
   requestedNumber = selection.selected().number;
   requestMilliseconds = SDL_GetTicks64();

   std::vector<int> numbers = {requestedNumber};
   for (int distance : kPreloadedNeighbors) {
      const api::PokemonSummary *neighbor = selection.neighbor(distance);
      if (neighbor) numbers.push_back(neighbor->number);
   }
   detailLoader.request(std::move(numbers));
}

// They wait for the model on screen, so that they do not slow down its download.
void DetailScreen::preloadNeighborModels()
{
   if (!textureLoader.find(selection.selected().homeUrl)) return;
   for (int distance : kPreloadedNeighbors) {
      const api::PokemonSummary *neighbor = selection.neighbor(distance);
      if (neighbor) textureLoader.find(neighbor->homeUrl);
   }
}

void DetailScreen::draw()
{
   const api::PokemonDetail *detail = detailLoader.find(selection.selected().number);
   drawHeader(detail);
   drawFooterBar(renderer, "ZL / ZR: Previous / Next     X: Shiny     B: Back     HOME: Exit");
   detailCard.draw(selection.selected(), detail, isShiny, kContentLeft, kContentTop);
   preloadNeighborModels();
   drawPanels();
   if (!detail) {
      drawPendingState();
      return;
   }
   statsTable.draw(detail->stats, kStatsArea);
   drawAbilities(detail->abilities);
   drawEntry(*detail);
}

void DetailScreen::drawHeader(const api::PokemonDetail *detail)
{
   drawHeaderBar(renderer, selection);
   const std::string name = detail ? detail->name.english : formatName(selection.selected().name);
   const float nameWidth =
      renderer.drawText(name, kHeaderContentArea, gfx::FontSize::Large, kTextColor);
   if (!detail) return;

   SDL_FRect genusArea = kHeaderContentArea;
   genusArea.x += nameWidth + kGenusGap;
   genusArea.y += kGenusDrop;
   genusArea.w -= nameWidth + kGenusGap;
   renderer.drawText(detail->genus.english, genusArea, gfx::FontSize::Medium, kSecondaryTextColor);
}

void DetailScreen::drawPanels()
{
   renderer.drawTexture(statsBackground.get(), kStatsArea, kPanelColor);
   renderer.drawTexture(abilitiesBackground.get(), kAbilitiesArea, kPanelColor);
   renderer.drawTexture(entryBackground.get(), kEntryArea, kPanelColor);
}

void DetailScreen::drawPendingState()
{
   const float centerTop = kStatsArea.y + kStatsArea.h / 2;
   const std::string errorMessage = detailLoader.errorMessage(requestedNumber);
   if (errorMessage.empty()) {
      if (SDL_GetTicks64() - requestMilliseconds < kSpinnerDelayMilliseconds) return;
      loadingSpinner.draw(kStatsArea.x + (kStatsArea.w - LoadingSpinner::kSize) / 2,
                          centerTop - LoadingSpinner::kSize / 2);
      return;
   }

   SDL_FRect line = {kStatsArea.x, centerTop - kMessageLineHeight, kStatsArea.w,
                     kMessageLineHeight};
   renderer.drawText(errorMessage, line, gfx::FontSize::Medium, kWarningColor,
                     gfx::TextAlignment::Center);
   line.y += kMessageLineHeight;
   renderer.drawText("Press Y to try again", line, gfx::FontSize::Medium, kTextColor,
                     gfx::TextAlignment::Center);
}

void DetailScreen::drawAbilities(const std::vector<api::PokemonAbility> &abilities)
{
   float left = kAbilitiesArea.x + kPanelPadding;
   for (const api::PokemonAbility &ability : abilities) {
      renderer.drawText(abilityLabel(ability),
                        {left, kAbilitiesArea.y + kPanelLabelTop, kAbilityWidth, kPanelLabelHeight},
                        gfx::FontSize::Small, kSecondaryTextColor);
      renderer.drawText(ability.name.english,
                        {left, kAbilitiesArea.y + kAbilityNameTop, kAbilityWidth,
                         kAbilityNameHeight},
                        gfx::FontSize::Medium, kTextColor);
      left += kAbilityWidth;
   }
}

void DetailScreen::drawEntry(const api::PokemonDetail &detail)
{
   const float left = kEntryArea.x + kPanelPadding;
   const float width = kEntryArea.w - kPanelPadding * 2;
   renderer.drawText("Pok\u00e9dex entry  -  " + formatName(detail.entryGame.english),
                     {left, kEntryArea.y + kPanelLabelTop, width, kPanelLabelHeight},
                     gfx::FontSize::Small, kSecondaryTextColor);
   renderer.drawParagraph(detail.entryText.english,
                          {left, kEntryArea.y + kEntryTextTop, width, kEntryTextHeight},
                          gfx::FontSize::Medium, kTextColor);
}

} // namespace ui
