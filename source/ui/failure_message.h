#pragma once

#include "api/load_failure.h"
#include "gfx/renderer.h"
#include "localization/language.h"

namespace ui {

// Explains why something could not be loaded and how to try again, in the center of the area.
void drawFailureMessage(gfx::Renderer &renderer, const api::LoadFailure &failure,
                        localization::Language language, const SDL_FRect &area);

} // namespace ui
