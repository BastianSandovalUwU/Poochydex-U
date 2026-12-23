#pragma once

#include <condition_variable>
#include <mutex>
#include <optional>
#include <thread>

#include "localization/language.h"

namespace ui {

// What the user can choose, remembered on the SD card.
struct Choices {
   localization::Language language = localization::Language::Spanish;
   bool isListOnTv = false;
   bool isMusicOn = true;
};

class Settings {
public:
   // Reads the SD card: create it before the main loop.
   Settings();
   ~Settings();
   Settings(const Settings &) = delete;
   Settings &operator=(const Settings &) = delete;

   localization::Language language() const;

   // True when the TV repeats the picture of the GamePad, and false when it has its own one.
   bool isListOnTv() const;
   bool isMusicOn() const;

   // The changes are saved in the background.
   void toggleLanguage();
   void toggleTv();
   void toggleMusic();

private:
   void save();
   void runWriter();

   Choices choices;

   // Shared with the writer and protected by the mutex.
   std::mutex mutex;
   std::condition_variable workAvailable;
   std::optional<Choices> unsavedChoices;
   bool isStopping = false;

   std::thread writer;
};

} // namespace ui
