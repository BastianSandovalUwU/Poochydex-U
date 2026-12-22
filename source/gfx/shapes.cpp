#include "shapes.h"

#include <algorithm>
#include <cmath>

namespace gfx {

namespace {

constexpr int kBitsPerPixel = 32;
constexpr int kBytesPerPixel = 4;
constexpr int kAlphaChannel = 3;
constexpr float kMaximumChannel = 255.0f;
constexpr float kPixelCenter = 0.5f;

// Negative inside the shape, zero at the border and positive outside.
float distanceToBorder(const RoundedRect &shape, float pointLeft, float pointTop)
{
   const float halfWidth = shape.area.w / 2;
   const float halfHeight = shape.area.h / 2;
   const float horizontalDistance =
      std::fabs(pointLeft - shape.area.x - halfWidth) - halfWidth + shape.radius;
   const float verticalDistance =
      std::fabs(pointTop - shape.area.y - halfHeight) - halfHeight + shape.radius;

   const float horizontalOutside = std::max(horizontalDistance, 0.0f);
   const float verticalOutside = std::max(verticalDistance, 0.0f);
   const float outsideDistance = std::sqrt(horizontalOutside * horizontalOutside +
                                           verticalOutside * verticalOutside);
   const float insideDistance = std::min(std::max(horizontalDistance, verticalDistance), 0.0f);
   return outsideDistance + insideDistance - shape.radius;
}

void blendPixel(Uint8 *pixel, SDL_Color color, float coverage)
{
   const float sourceAlpha = coverage * color.a / kMaximumChannel;
   const float remainingAlpha = pixel[kAlphaChannel] / kMaximumChannel * (1 - sourceAlpha);
   const float resultAlpha = sourceAlpha + remainingAlpha;
   if (resultAlpha <= 0) return;

   const Uint8 sourceChannels[] = {color.r, color.g, color.b};
   for (int channel = 0; channel < kAlphaChannel; ++channel) {
      const float blended =
         (sourceChannels[channel] * sourceAlpha + pixel[channel] * remainingAlpha) / resultAlpha;
      pixel[channel] = (Uint8)std::lround(blended);
   }
   pixel[kAlphaChannel] = (Uint8)std::lround(resultAlpha * kMaximumChannel);
}

} // namespace

SurfacePointer createCanvas(int width, int height)
{
   // RGBA32 keeps the bytes in R, G, B, A order on both big and little endian machines.
   return SurfacePointer(
      SDL_CreateRGBSurfaceWithFormat(0, width, height, kBitsPerPixel, SDL_PIXELFORMAT_RGBA32));
}

void paintRoundedRect(SDL_Surface *canvas, const RoundedRect &shape)
{
   paintRoundedRect(canvas, shape, SDL_Rect{0, 0, canvas->w, canvas->h});
}

void paintRoundedRect(SDL_Surface *canvas, const RoundedRect &shape, const SDL_Rect &clipArea)
{
   for (int row = clipArea.y; row < clipArea.y + clipArea.h; ++row) {
      Uint8 *rowPixels = static_cast<Uint8 *>(canvas->pixels) + row * canvas->pitch;
      for (int column = clipArea.x; column < clipArea.x + clipArea.w; ++column) {
         const float distance =
            distanceToBorder(shape, column + kPixelCenter, row + kPixelCenter);
         const float coverage = std::clamp(0.5f - distance / shape.softness, 0.0f, 1.0f);
         if (coverage > 0) blendPixel(rowPixels + column * kBytesPerPixel, shape.color, coverage);
      }
   }
}

} // namespace gfx
