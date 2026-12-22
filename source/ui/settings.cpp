#include "settings.h"

#include <utility>

#include "api/json.h"
#include "cache/sd_cache.h"
#include "platform/worker_thread.h"

namespace ui {

using localization::Language;

namespace {

constexpr const char *kSettingsPath = "settings.json";
constexpr const char *kLanguageKey = "language";
constexpr const char *kSpanishCode = "es";
constexpr const char *kEnglishCode = "en";

// Spanish until the user chooses another one, like in the web app.
Language readSavedLanguage()
{
   std::string savedJson;
   cache::readFile(kSettingsPath, savedJson);
   const json::ValuePointer root = json::parse(savedJson);
   const bool isEnglish = json::readString(root.get(), kLanguageKey) == kEnglishCode;
   return isEnglish ? Language::English : Language::Spanish;
}

void saveLanguage(Language language)
{
   const char *code = language == Language::English ? kEnglishCode : kSpanishCode;
   const json::ValuePointer root(json_pack("{s:s}", kLanguageKey, code));
   cache::writeFile(kSettingsPath, json::serialize(root.get()));
}

} // namespace

Settings::Settings()
   : currentLanguage(readSavedLanguage()),
     writer(&Settings::runWriter, this)
{
}

Settings::~Settings()
{
   {
      std::lock_guard<std::mutex> lock(mutex);
      isStopping = true;
   }
   workAvailable.notify_one();
   writer.join();
}

Language Settings::language() const
{
   return currentLanguage;
}

void Settings::toggleLanguage()
{
   currentLanguage =
      currentLanguage == Language::Spanish ? Language::English : Language::Spanish;
   {
      std::lock_guard<std::mutex> lock(mutex);
      unsavedLanguage = currentLanguage;
   }
   workAvailable.notify_one();
}

void Settings::runWriter()
{
   platform::lowerCurrentThreadPriority();

   std::unique_lock<std::mutex> lock(mutex);
   while (true) {
      workAvailable.wait(lock, [&] { return isStopping || unsavedLanguage; });
      // A change made right before exiting still has to be saved.
      if (!unsavedLanguage) return;

      const Language language = *std::exchange(unsavedLanguage, std::nullopt);
      lock.unlock();
      saveLanguage(language);
      lock.lock();
   }
}

} // namespace ui
