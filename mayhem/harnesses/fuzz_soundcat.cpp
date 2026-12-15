// SoundSet::loadCat (src/Engine/SoundSet.cpp) over CatFile (src/Engine/CatFile.cpp): a sound
// .CAT archive (offset/size table); DOS 6-bit samples are rescaled and resampled into a WAV that
// SDL_mixer decodes, as Mod::loadVanillaResources loads SOUND/*.CAT.
// Input: bit 0 of byte 0 selects WAV-in-CAT (1) or raw DOS samples (0); the rest is the CAT file.
#include <cstdint>
#include <cstdlib>
#include <exception>
#include <SDL.h>
#include <SDL_mixer.h>
#include "fuzz_common.h"
#include "../../src/Engine/SoundSet.h"

using namespace OpenXcom;

extern "C" int LLVMFuzzerInitialize(int *, char ***) {
  fuzz::initEngine();
  setenv("SDL_AUDIODRIVER", "dummy", 0);
  // The mixer must be open for Mix_LoadWAV_RW's format conversion; nothing is played, so SDL's
  // audio thread is paused.
  if (SDL_Init(SDL_INIT_AUDIO) == 0 && Mix_OpenAudio(22050, AUDIO_S16SYS, 2, 1024) == 0)
    SDL_PauseAudio(1);
  return 0;
}

extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
  if (size < 1) return -1;
  bool wav = data[0] & 1;
  std::string path = fuzz::scratchPath(".CAT");
  if (!fuzz::writeFile(path, data + 1, size - 1)) return 0;
  try {
    SoundSet set;
    set.loadCat(path, wav);
  } catch (const std::exception &) {
  }
  unlink(path.c_str());
  return 0;
}
