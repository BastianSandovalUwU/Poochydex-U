#include "list_screen.h"

#include <algorithm>
#include <cmath>

#include "localization/texts.h"
#include "ui/failure_message.h"
#include "ui/pokemon_labels.h"
#include "ui/screen_bars.h"
#include "ui/theme.h"

namespace ui {

namespace {

constexpr int kColumnCount = 7;
constexpr int kVisibleRowCount = 3;
constexpr int kCardGap = 14;
constexpr int kColumnWidth = PokemonCard::kWidth + kCardGap;
constexpr int kRowHeight = PokemonCard::kHeight + kCardGap;

constexpr int kGridHeight = kRowHeight * kVisibleRowCount;
static_assert(kHeaderHeight + kGridHeight == kFooterTop);
static_assert(kColumnWidth * kColumnCount - kCardGap == kContentWidth);
constexpr SDL_Rect kGridClipArea = {0, kHeaderHeight, gfx::kScreenWidth, kGridHeight};

constexpr float kScrollSpeed = 14;
constexpr float kScrollSnapDistance = 0.5f;

constexpr float kScrollBarWidth = 6;
constexpr float kScrollBarLeft = gfx::kScreenWidth - 28;
constexpr float kScrollBarMinimumHeight = 32;

// Space on the right of the header for the position of the selected Pokemon.
constexpr float kPositionWidth = 116;
constexpr float kHeaderGap = 20;
constexpr SDL_FRect kStatusArea = {kContentLeft, 0, kContentWidth - kPositionWidth - kHeaderGap,
                                   kHeaderHeight};
// Puts the filters on the same baseline as the title, which has a bigger font.
constexpr float kFilterSummaryDrop = 5;

constexpr float kSpinnerTop = 260;
constexpr SDL_FRect kMessageArea = {kContentLeft, 380, kContentWidth, 40};
constexpr SDL_FRect kFailureArea = {kContentLeft, 0, kContentWidth, gfx::kScreenHeight};

void addToSummary(std::string &summary, const std::string &item)
{
   if (!summary.empty()) summary += ", ";
   summary += item;
}

// "Generación 1, 3  +  Alola, Mega", or an empty text when nothing is marked.
std::string summarize(const PokemonFilter &filter, localization::Language language)
{
   std::string generations;
   for (int generationId = 1; generationId <= PokemonFilter::kGenerationCount; ++generationId) {
      if (filter.hasGeneration(generationId)) {
         addToSummary(generations, std::to_string(generationId));
      }
   }
   std::string forms;
   for (int groupIndex = 0; groupIndex < api::kFormGroupCount; ++groupIndex) {
      if (filter.hasForms(static_cast<api::FormGroup>(groupIndex))) {
         addToSummary(forms, texts::kFormLabels[groupIndex].in(language));
      }
   }
   if (generations.empty()) return forms;

   generations = texts::kGeneration.in(language) + (" " + generations);
   return forms.empty() ? generations : generations + "  +  " + forms;
}

} // namespace

ListScreen::ListScreen(gfx::Renderer &targetRenderer, gfx::TextureLoader &iconLoader,
                       const Settings &userSettings, api::PokemonCatalog &pokemonCatalog,
                       PokemonSelection &pokemonSelection)
   : renderer(targetRenderer),
     textureLoader(iconLoader),
     settings(userSettings),
     catalog(pokemonCatalog),
     selection(pokemonSelection),
     pokemonCard(targetRenderer, iconLoader),
     loadingSpinner(targetRenderer)
{
}

void ListScreen::open()
{
   followSelection();
   scrollOffset = firstVisibleRow * kRowHeight;
}

void ListScreen::update(const input::Gamepad &gamepad, float elapsedSeconds)
{
   const bool canRetry = catalog.status() == api::CatalogStatus::Failed;
   if (canRetry && gamepad.isPressed(input::Action::Retry)) catalog.startLoading();
   if (selection.isEmpty()) return;

   handleNavigation(gamepad);
   followSelection();
   animateScroll(elapsedSeconds);
}

void ListScreen::handleNavigation(const input::Gamepad &gamepad)
{
   using input::Action;
   const bool isOnFirstRow = selectedRow() == 0;
   const bool isOnLastRow = selectedRow() == rowCount() - 1;

   if (gamepad.isPressedOrRepeated(Action::MoveLeft)) selection.select(selection.index() - 1);
   if (gamepad.isPressedOrRepeated(Action::MoveRight)) selection.select(selection.index() + 1);
   if (gamepad.isPressedOrRepeated(Action::MoveUp) && !isOnFirstRow) {
      selection.select(selection.index() - kColumnCount);
   }
   if (gamepad.isPressedOrRepeated(Action::MoveDown) && !isOnLastRow) {
      selection.select(selection.index() + kColumnCount);
   }
   if (gamepad.isPressedOrRepeated(Action::PreviousPage)) movePage(-1);
   if (gamepad.isPressedOrRepeated(Action::NextPage)) movePage(1);
}

void ListScreen::movePage(int pageCount)
{
   const int movedRows = pageCount * kVisibleRowCount;
   firstVisibleRow = std::clamp(firstVisibleRow + movedRows, 0, lastFirstVisibleRow());
   selection.select(selection.index() + movedRows * kColumnCount);
}

void ListScreen::followSelection()
{
   firstVisibleRow =
      std::clamp(firstVisibleRow, selectedRow() - kVisibleRowCount + 1, selectedRow());
   firstVisibleRow = std::min(firstVisibleRow, lastFirstVisibleRow());
}

void ListScreen::animateScroll(float elapsedSeconds)
{
   const float remainingDistance = firstVisibleRow * kRowHeight - scrollOffset;
   if (std::fabs(remainingDistance) < kScrollSnapDistance) {
      scrollOffset = firstVisibleRow * kRowHeight;
      return;
   }
   scrollOffset += remainingDistance * (1 - std::exp(-kScrollSpeed * elapsedSeconds));
}

int ListScreen::rowCount() const
{
   return (selection.count() + kColumnCount - 1) / kColumnCount;
}

int ListScreen::selectedRow() const
{
   return selection.index() / kColumnCount;
}

int ListScreen::lastFirstVisibleRow() const
{
   return std::max(rowCount() - kVisibleRowCount, 0);
}

void ListScreen::draw()
{
   if (!selection.isLoaded()) {
      drawEmptyState();
      return;
   }
   // New texts are prepared in drawing order: the header and the footer must not wait for the grid.
   drawHeader();
   drawFooter();
   if (selection.isEmpty()) {
      renderer.drawText(texts::kNoMatches.in(settings.language()), kMessageArea,
                        gfx::FontSize::Large, kTextColor, gfx::TextAlignment::Center);
      return;
   }
   drawScrollBar();
   renderer.setClipArea(kGridClipArea);
   drawGrid();
   renderer.clearClipArea();
}

void ListScreen::drawEmptyState()
{
   const localization::Language language = settings.language();
   if (catalog.status() == api::CatalogStatus::Failed) {
      drawFailureMessage(renderer, catalog.failure(), language, kFailureArea);
      return;
   }
   loadingSpinner.draw((gfx::kScreenWidth - LoadingSpinner::kSize) / 2.0f, kSpinnerTop);
   renderer.drawText(texts::kLoadingList.in(language), kMessageArea, gfx::FontSize::Large,
                     kTextColor, gfx::TextAlignment::Center);
}

void ListScreen::drawGrid()
{
   const int scrolledPixels = (int)std::lround(scrollOffset);
   const int firstRow = scrolledPixels / kRowHeight;
   const int lastRow = std::min((scrolledPixels + kGridHeight - 1) / kRowHeight, rowCount() - 1);

   for (int row = firstRow; row <= lastRow; ++row) {
      drawRow(row, kHeaderHeight + kCardGap / 2 + row * kRowHeight - scrolledPixels);
   }
   requestIcons(lastRow + 1);
   requestIcons(firstRow - 1);
}

void ListScreen::drawRow(int row, float top)
{
   const int firstIndex = row * kColumnCount;
   const int endIndex = std::min(firstIndex + kColumnCount, selection.count());
   for (int pokemonIndex = firstIndex; pokemonIndex < endIndex; ++pokemonIndex) {
      const float left = kContentLeft + (pokemonIndex - firstIndex) * kColumnWidth;
      const bool isSelected = pokemonIndex == selection.index();
      pokemonCard.draw(selection.at(pokemonIndex), settings.language(), left, top, isSelected);
   }
}

void ListScreen::requestIcons(int row)
{
   if (row < 0 || row >= rowCount()) return;
   const int firstIndex = row * kColumnCount;
   const int endIndex = std::min(firstIndex + kColumnCount, selection.count());
   for (int pokemonIndex = firstIndex; pokemonIndex < endIndex; ++pokemonIndex) {
      textureLoader.find(selection.at(pokemonIndex).iconUrl);
   }
}

void ListScreen::drawScrollBar()
{
   const float contentHeight = rowCount() * kRowHeight;
   if (contentHeight <= kGridHeight) return;

   const SDL_FRect track = {kScrollBarLeft, kHeaderHeight + kCardGap / 2, kScrollBarWidth,
                            kGridHeight - kCardGap};
   SDL_FRect thumb = track;
   thumb.h = std::max(track.h * kGridHeight / contentHeight, kScrollBarMinimumHeight);
   thumb.y += (track.h - thumb.h) * scrollOffset / (contentHeight - kGridHeight);
   renderer.fillRect(track, kPanelColor);
   renderer.fillRect(thumb, kSecondaryTextColor);
}

void ListScreen::drawHeader()
{
   const localization::Language language = settings.language();
   drawHeaderBar(renderer, selection);
   const float titleWidth = renderer.drawText(texts::kListTitle.in(language), kHeaderContentArea,
                                              gfx::FontSize::Large, kTextColor);
   const float statusWidth = drawStatus();

   SDL_FRect summaryArea = kStatusArea;
   summaryArea.x += titleWidth + kHeaderGap;
   summaryArea.y += kFilterSummaryDrop;
   summaryArea.w -= titleWidth + statusWidth + kHeaderGap * 2;
   renderer.drawText(summarize(selection.filter(), language), summaryArea, gfx::FontSize::Small,
                     kSecondaryTextColor);
}

// Returns the drawn width.
float ListScreen::drawStatus()
{
   const localization::Language language = settings.language();
   const api::CatalogStatus status = catalog.status();
   if (status == api::CatalogStatus::Loading) {
      return renderer.drawText(texts::kUpdatingList.in(language), kStatusArea,
                               gfx::FontSize::Small, kSecondaryTextColor,
                               gfx::TextAlignment::Right);
   }
   if (status == api::CatalogStatus::Failed) {
      return renderer.drawText(texts::kSavedList.in(language), kStatusArea, gfx::FontSize::Small,
                               kWarningColor, gfx::TextAlignment::Right);
   }
   return 0;
}

void ListScreen::drawFooter()
{
   const localization::Language language = settings.language();
   drawFooterBar(renderer, texts::kListControls.in(language));
   if (selection.isEmpty()) return;

   const api::PokemonSummary &pokemon = selection.selected();
   renderer.drawText(formatNumber(pokemon.number) + "  " + pokemon.fullName.in(language),
                     kFooterContentArea, gfx::FontSize::Medium, kTextColor);
}

} // namespace ui
