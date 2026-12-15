// Surface image loaders (src/Engine/Surface.cpp): SCR raw, SPK and BDY run-length images
// and loadImage (bundled lodepng, falling back to SDL_image), decoded into a 320x200 surface,
// as Mod::loadVanillaResources does for GEOGRAPH/*.SCR|SPK|BDY and mods do for sprites.
// Input: the low 2 bits of byte 0 pick the loader, the rest is the file.
#include <cstdint>
#include <exception>
#include "fuzz_common.h"
#include "../../src/Engine/Surface.h"

using namespace OpenXcom;

extern "C" int LLVMFuzzerInitialize(int *, char ***) {
  fuzz::initEngine();
  return 0;
}

extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
  if (size < 1) return -1;
  static const char *const ext[] = {".SCR", ".SPK", ".BDY", ".PNG"};
  int mode = data[0] & 3;
  std::string path = fuzz::scratchPath(ext[mode]);
  if (!fuzz::writeFile(path, data + 1, size - 1)) return 0;
  try {
    Surface s(320, 200);
    switch (mode) {
      case 0: s.loadScr(path); break;
      case 1: s.loadSpk(path); break;
      case 2: s.loadBdy(path); break;
      default: s.loadImage(path); break;
    }
  } catch (const std::exception &) {
  }
  unlink(path.c_str());
  return 0;
}
