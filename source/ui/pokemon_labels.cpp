#include "pokemon_labels.h"

#include <cctype>
#include <cstdio>

namespace ui {

namespace {

constexpr int kNumberLabelSize = 16;
constexpr int kTenthsPerUnit = 10;

struct SpecialLabel {
   const char *name;
   const char *label;
};

// Names that would lose their punctuation.
constexpr SpecialLabel kSpecialLabels[] = {
   {"ho-oh", "Ho-Oh"},
   {"legends-arceus", "Legends: Arceus"},
   {"legends-za", "Legends: Z-A"},
};

std::string formatTenths(int tenths, const char *unit)
{
   return std::to_string(tenths / kTenthsPerUnit) + "." + std::to_string(tenths % kTenthsPerUnit) +
          " " + unit;
}

} // namespace

std::string formatNumber(int number)
{
   char label[kNumberLabelSize];
   std::snprintf(label, sizeof(label), "#%04d", number);
   return label;
}

std::string formatName(const std::string &name)
{
   for (const SpecialLabel &entry : kSpecialLabels) {
      if (name == entry.name) return entry.label;
   }

   std::string label = name;
   bool startsWord = true;
   for (char &character : label) {
      if (character == '-') {
         character = ' ';
      } else if (startsWord) {
         character = (char)std::toupper((unsigned char)character);
      }
      startsWord = character == ' ';
   }
   return label;
}

std::string formatHeight(int decimeters)
{
   return formatTenths(decimeters, "m");
}

std::string formatWeight(int hectograms)
{
   return formatTenths(hectograms, "kg");
}

} // namespace ui
