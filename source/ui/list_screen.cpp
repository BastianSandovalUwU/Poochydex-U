#include "list_screen.h"

#include <algorithm>
#include <cmath>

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

constexpr float kSpinnerTop = 260;
constexpr float kLoadingTop = 380;
constexpr float kErrorTop = 320;
constexpr float kMessageLineHeight = 40;

} // namespace

ListScreen::ListScreen(gfx::Renderer &targetRenderer, gfx::TextureLoader &iconLoader,
                       api::PokemonCatalog &pokemonCatalog, PokemonSelection &pokemonSelection)
   : renderer(targetRenderer),
     textureLoader(iconLoader),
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
   if (selection.isEmpty()) {
      drawEmptyState();
      return;
   }
   // New texts are prepared in drawing order: the header and the footer must not wait for the grid.
   drawHeader();
   drawFooter();
   drawScrollBar();
   renderer.setClipArea(kGridClipArea);
   drawGrid();
   renderer.clearClipArea();
}

void ListScreen::drawEmptyState()
{
   SDL_FRect line = {kContentLeft, kLoadingTop, kContentWidth, kMessageLineHeight};
   if (catalog.status() == api::CatalogStatus::Loading) {
      loadingSpinner.draw((gfx::kScreenWidth - LoadingSpinner::kSize) / 2.0f, kSpinnerTop);
      renderer.drawText("Loading...", line, gfx::FontSize::Large, kTextColor,
                        gfx::TextAlignment::Center);
      return;
   }

   line.y = kErrorTop;
   renderer.drawText(catalog.errorMessage(), line, gfx::FontSize::Medium, kWarningColor,
                     gfx::TextAlignment::Center);
   line.y += kMessageLineHeight;
   renderer.drawText("Press Y to try again", line, gfx::FontSize::Medium, kTextColor,
                     gfx::TextAlignment::Center);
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
      pokemonCard.draw(selection.at(pokemonIndex), left, top, isSelected);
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
   drawHeaderBar(renderer, selection);
   renderer.drawText("Pok\u00e9mon List", kHeaderContentArea, gfx::FontSize::Large, kTextColor);

   const api::CatalogStatus status = catalog.status();
   if (status == api::CatalogStatus::Loading) {
      renderer.drawText("Updating...", kHeaderContentArea, gfx::FontSize::Small,
                        kSecondaryTextColor, gfx::TextAlignment::Center);
   } else if (status == api::CatalogStatus::Failed) {
      renderer.drawText("Showing the saved list - Press Y to update", kHeaderContentArea,
                        gfx::FontSize::Small, kWarningColor, gfx::TextAlignment::Center);
   }
}

void ListScreen::drawFooter()
{
   drawFooterBar(renderer, "A: Open     D-Pad: Move     L / R: Page     HOME: Exit");

   const api::PokemonSummary &pokemon = selection.selected();
   renderer.drawText(formatNumber(pokemon.number) + "  " + formatName(pokemon.name),
                     kFooterContentArea, gfx::FontSize::Medium, kTextColor);
}

} // namespace ui
