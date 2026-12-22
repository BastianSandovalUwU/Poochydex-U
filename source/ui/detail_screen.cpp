#include "detail_screen.h"

#include "localization/names.h"
#include "localization/texts.h"
#include "ui/failure_message.h"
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

constexpr SDL_FRect kCardArea = {kContentLeft, kContentTop, DetailCard::kWidth,
                                 DetailCard::kHeight};
constexpr SDL_FRect kSwipeArea = {0, kHeaderHeight, gfx::kScreenWidth, kFooterTop - kHeaderHeight};

const std::vector<Control> kControls = {
   {texts::controls::kPrevious, input::Action::PreviousPokemon},
   {texts::controls::kNext, input::Action::NextPokemon},
   {texts::controls::kShiny, input::Action::ToggleShiny},
   {texts::controls::kLanguage, input::Action::ToggleLanguage},
   {texts::controls::kBack, input::Action::Back},
   {texts::controls::kExit, std::nullopt},
};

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
// The next one first, because it is the most likely to be opened.
constexpr int kPreloadedNeighbors[] = {1, -1};
// Saved details take a few milliseconds: the spinner would only be a flash.
constexpr uint64_t kSpinnerDelayMilliseconds = 200;

std::string abilityLabel(const api::PokemonAbility &ability, localization::Language language)
{
   if (ability.isHidden) return texts::kHiddenAbility.in(language);
   return texts::kAbility.in(language) + (" " + std::to_string(ability.slot));
}

} // namespace

DetailScreen::DetailScreen(gfx::Renderer &targetRenderer, gfx::TextureLoader &imageLoader,
                           TouchButtons &screenButtons, const Settings &userSettings,
                           api::DetailLoader &pokemonDetailLoader,
                           PokemonSelection &pokemonSelection)
   : renderer(targetRenderer),
     textureLoader(imageLoader),
     touchButtons(screenButtons),
     settings(userSettings),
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

void DetailScreen::update(input::Gamepad &gamepad)
{
   using input::Action;
   handleTouch(gamepad);
   int distance = 0;
   if (gamepad.isPressedOrRepeated(Action::PreviousPokemon)) --distance;
   if (gamepad.isPressedOrRepeated(Action::NextPokemon)) ++distance;
   selection.select(selection.index() + distance);
   if (selection.selected().pokeApiName != requestedName) open();

   if (gamepad.isPressed(Action::ToggleShiny)) isShiny = !isShiny;
   const bool canRetry = detailLoader.failure(requestedName).has_value();
   if (canRetry && gamepad.isPressed(Action::Retry)) {
      requestMilliseconds = SDL_GetTicks64();
      detailLoader.retry();
   }
}

void DetailScreen::handleTouch(input::Gamepad &gamepad)
{
   using input::Action;
   const input::TouchScreen &touchScreen = gamepad.touchScreen();
   if (touchScreen.isSwipedRight(kSwipeArea)) gamepad.press(Action::PreviousPokemon);
   if (touchScreen.isSwipedLeft(kSwipeArea)) gamepad.press(Action::NextPokemon);
   if (touchScreen.isTapped(kCardArea)) gamepad.press(Action::ToggleShiny);
}

void DetailScreen::requestDetails()
{
   requestedName = selection.selected().pokeApiName;
   requestMilliseconds = SDL_GetTicks64();

   std::vector<std::string> pokeApiNames = {requestedName};
   for (int distance : kPreloadedNeighbors) {
      const api::PokemonSummary *neighbor = selection.neighbor(distance);
      if (neighbor) pokeApiNames.push_back(neighbor->pokeApiName);
   }
   detailLoader.request(std::move(pokeApiNames));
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
   const localization::Language language = settings.language();
   const api::PokemonDetail *detail = detailLoader.find(selection.selected().pokeApiName);
   drawHeader(detail);
   drawFooterBar(renderer, touchButtons, kControls, language);
   detailCard.draw(selection.selected(), detail, language, isShiny, kCardArea.x, kCardArea.y);
   preloadNeighborModels();
   drawPanels();
   if (!detail) {
      drawPendingState();
      return;
   }
   statsTable.draw(detail->stats, language, kStatsArea);
   drawAbilities(detail->abilities);
   drawEntry(*detail);
}

void DetailScreen::drawHeader(const api::PokemonDetail *detail)
{
   const localization::Language language = settings.language();
   const api::PokemonSummary &pokemon = selection.selected();
   // PokeAPI only has the name of the species.
   const localization::LocalizedText &name =
      detail && !pokemon.formGroup ? detail->name : pokemon.fullName;
   drawHeaderBar(renderer, selection);
   const float nameWidth =
      renderer.drawText(name.in(language), kHeaderContentArea, gfx::FontSize::Large, kTextColor);
   if (!detail) return;

   SDL_FRect genusArea = kHeaderContentArea;
   genusArea.x += nameWidth + kGenusGap;
   genusArea.y += kGenusDrop;
   genusArea.w -= nameWidth + kGenusGap;
   renderer.drawText(detail->genus.in(language), genusArea, gfx::FontSize::Medium,
                     kSecondaryTextColor);
}

void DetailScreen::drawPanels()
{
   renderer.drawTexture(statsBackground.get(), kStatsArea, kPanelColor);
   renderer.drawTexture(abilitiesBackground.get(), kAbilitiesArea, kPanelColor);
   renderer.drawTexture(entryBackground.get(), kEntryArea, kPanelColor);
}

void DetailScreen::drawPendingState()
{
   const std::optional<api::LoadFailure> failure = detailLoader.failure(requestedName);
   if (failure) {
      drawFailureMessage(renderer, touchButtons, *failure, settings.language(), kStatsArea);
      return;
   }
   if (SDL_GetTicks64() - requestMilliseconds < kSpinnerDelayMilliseconds) return;
   loadingSpinner.draw(kStatsArea.x + (kStatsArea.w - LoadingSpinner::kSize) / 2,
                       kStatsArea.y + (kStatsArea.h - LoadingSpinner::kSize) / 2);
}

void DetailScreen::drawAbilities(const std::vector<api::PokemonAbility> &abilities)
{
   const localization::Language language = settings.language();
   float left = kAbilitiesArea.x + kPanelPadding;
   for (const api::PokemonAbility &ability : abilities) {
      renderer.drawText(abilityLabel(ability, language),
                        {left, kAbilitiesArea.y + kPanelLabelTop, kAbilityWidth, kPanelLabelHeight},
                        gfx::FontSize::Small, kSecondaryTextColor);
      renderer.drawText(ability.name.in(language),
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
   const localization::Language language = settings.language();
   const std::string game = localization::gameName(detail.entryGame.in(language), language);
   renderer.drawText(texts::kPokedexEntry.in(language) + ("  -  " + game),
                     {left, kEntryArea.y + kPanelLabelTop, width, kPanelLabelHeight},
                     gfx::FontSize::Small, kSecondaryTextColor);
   renderer.drawParagraph(detail.entryText.in(language),
                          {left, kEntryArea.y + kEntryTextTop, width, kEntryTextHeight},
                          gfx::FontSize::Medium, kTextColor);
}

} // namespace ui
