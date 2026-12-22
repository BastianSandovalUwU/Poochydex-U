#pragma once

#include <condition_variable>
#include <mutex>
#include <optional>
#include <thread>

#include "localization/language.h"

namespace ui {

// What the user can choose, remembered on the SD card.
class Settings {
public:
   // Reads the SD card: create it before the main loop.
   Settings();
   ~Settings();
   Settings(const Settings &) = delete;
   Settings &operator=(const Settings &) = delete;

   localization::Language language() const;

   // It is saved in the background.
   void toggleLanguage();

private:
   void runWriter();

   localization::Language currentLanguage;

   // Shared with the writer and protected by the mutex.
   std::mutex mutex;
   std::condition_variable workAvailable;
   std::optional<localization::Language> unsavedLanguage;
   bool isStopping = false;

   std::thread writer;
};

} // namespace ui
