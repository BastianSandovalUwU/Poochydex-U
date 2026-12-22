#pragma once

#include <string>

namespace ui {

// 25 -> "#0025"
std::string formatNumber(int number);

// "mr-mime" -> "Mr Mime"
std::string formatName(const std::string &name);

} // namespace ui
