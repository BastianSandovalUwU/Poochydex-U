#include "built_in_song.h"

#include "music_ogg.h"

namespace audio {

std::string builtInSong()
{
   return std::string(reinterpret_cast<const char *>(music_ogg), music_ogg_size);
}

} // namespace audio
