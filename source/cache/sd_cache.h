#pragma once

#include <string>

// Files saved under fs:/vol/external01/poochydex/. Every path is relative to that folder.
// Without an SD card every read and write fails and the app keeps working from the network.
namespace cache {

constexpr const char *kImageFolder = "images";
constexpr const char *kPokemonFolder = "pokemon";
constexpr const char *kAbilityFolder = "abilities";

void initialize();

// Both block on the SD card: call only from a worker thread, never from the main loop.
bool readFile(const std::string &relativePath, std::string &contents);
bool writeFile(const std::string &relativePath, const std::string &contents);

} // namespace cache
