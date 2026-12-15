// Music archives, as Mod::loadMusic reads them: ADLIB.CAT tracks through AdlibMusic (the Adlib
// sequencer in src/Engine/Adlib/adlplayer.cpp driving the OPL emulator in fmopl.cpp), and GM.CAT
// tracks through GMCatFile::loadMIDI (src/Engine/GMCat.cpp, stream -> standard MIDI -> SDL_mixer).
// Input: bit 0 of byte 0 selects GM (1) or Adlib (0); the rest is the CAT archive.
#include <cstdint>
#include <cstdlib>
#include <exception>
#include <vector>
#include <SDL.h>
#include <SDL_mixer.h>
#include "fuzz_common.h"
#include "../../src/Engine/AdlibMusic.h"
#include "../../src/Engine/CatFile.h"
#include "../../src/Engine/GMCat.h"
#include "../../src/Engine/Music.h"

using namespace OpenXcom;

// AdlibMusic::delay (private static) is the sample count left until the next sequencer tick; it
// survives from one track to the next. An explicit instantiation may name a private member, so
// this gives the harness a pointer to it to reset it per input.
int *adlibDelay();
template <int *P> struct AdlibDelayAccess { friend int *adlibDelay() { return P; } };
template struct AdlibDelayAccess<&AdlibMusic::delay>;

extern "C" int LLVMFuzzerInitialize(int *, char ***) {
  fuzz::initEngine();
  Options::audioBitDepth = 16;
  setenv("SDL_AUDIODRIVER", "dummy", 0);
  if (SDL_Init(SDL_INIT_AUDIO) == 0 && Mix_OpenAudio(22050, AUDIO_S16SYS, 2, 1024) == 0)
    SDL_PauseAudio(1);  // keep SDL's audio thread from calling the music hook: the harness alone
                        // drives AdlibMusic::player, so the sequencer/OPL state has one writer
  return 0;
}

extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
  if (size < 1) return -1;
  *adlibDelay() = 0;
  bool gm = data[0] & 1;
  std::string path = fuzz::scratchPath(".CAT");
  if (!fuzz::writeFile(path, data + 1, size - 1)) return 0;
  try {
    if (gm) {
      GMCatFile cat(path.c_str());
      if (!!cat) {
        int n = cat.getAmount() < 4 ? cat.getAmount() : 4;
        for (int i = 0; i < n; ++i) delete cat.loadMIDI(i);
      }
    } else {
      CatFile cat(path.c_str());
      if (!!cat) {
        int n = cat.getAmount() < 4 ? cat.getAmount() : 4;
        std::vector<Uint8> pcm(4096);
        for (int i = 0; i < n; ++i) {
          // The calls Mod::loadMusic and AdlibMusic::play make; the mixer callback that would
          // render the track is driven by hand for a fixed number of samples.
          AdlibMusic music;
          music.load(cat.load(i, true), cat.getObjectSize(i));
          music.play();
          for (int k = 0; k < 8; ++k) AdlibMusic::player(&music, pcm.data(), (int)pcm.size());
          music.stop();
        }
      }
    }
  } catch (const std::exception &) {
  }
  unlink(path.c_str());
  return 0;
}
