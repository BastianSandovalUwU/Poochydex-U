#include "pokemon_labels.h"

#include <cctype>
#include <cstdio>

namespace ui {

namespace {

constexpr int kNumberLabelSize = 16;
constexpr const char *kHoOhName = "ho-oh";
constexpr const char *kHoOhLabel = "Ho-Oh";

} // namespace

std::string formatNumber(int number)
{
   char label[kNumberLabelSize];
   std::snprintf(label, sizeof(label), "#%04d", number);
   return label;
}

std::string formatName(const std::string &name)
{
   if (name == kHoOhName) return kHoOhLabel;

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

} // namespace ui
