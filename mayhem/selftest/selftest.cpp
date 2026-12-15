// Known-answer self-test of the engine code the fuzz targets reach (upstream ships no tests).
// Built by mayhem/build.sh with normal flags against the same engine sources; run by mayhem/test.sh.
// Each check prints "PASS <name>" or "FAIL <name>"; the process exits 1 if any check failed.
// Usage: selftest <repo root>
#include <cstdio>
#include <cstdlib>
#include <exception>
#include <sys/stat.h>
#include <string>
#include <vector>
#include "../../src/Engine/Language.h"
#include "../../src/Engine/Logger.h"
#include "../../src/Engine/Options.h"
#include "../../src/Engine/Surface.h"
#include "../../src/Engine/SurfaceSet.h"
#include "../../src/Engine/Unicode.h"
#include "../../src/Engine/FileMap.h"
#include "../../src/Mod/MapData.h"
#include "../../src/Mod/MapDataSet.h"

using namespace OpenXcom;

static int failed = 0;
static void check(const char *name, bool ok) {
  printf("%s %s\n", ok ? "PASS" : "FAIL", name);
  if (!ok) failed++;
}

static std::string tmpFile(const char *name, const std::vector<unsigned char> &bytes) {
  const char *t = getenv("TMPDIR");
  std::string p = std::string((t && *t) ? t : "/tmp") + "/oxc-selftest-" + name;
  FILE *f = fopen(p.c_str(), "wb");
  if (f) {
    fwrite(bytes.data(), 1, bytes.size(), f);
    fclose(f);
  }
  return p;
}

int main(int argc, char **argv) {
  if (argc < 2) {
    fprintf(stderr, "usage: %s <repo root>\n", argv[0]);
    return 2;
  }
  std::string root = argv[1];
  Logger::reportingLevel() = LOG_FATAL;
  Logger::logFile() = "/dev/null";
  Options::create();
  Options::resetDefault(true);
  Unicode::getUtf8Locale();

  // Unicode
  check("unicode_utf32_length", Unicode::convUtf8ToUtf32("h\xc3\xa9llo").size() == 5);
  check("unicode_roundtrip", Unicode::convUtf32ToUtf8(Unicode::convUtf8ToUtf32("h\xc3\xa9llo")) == "h\xc3\xa9llo");
  check("unicode_casefind_hit", Unicode::caseFind("Hello World", "WORLD"));
  check("unicode_casefind_miss", !Unicode::caseFind("Hello World", "planet"));
  std::string up = "skyranger";
  Unicode::upperCase(up);
  check("unicode_uppercase", up == "SKYRANGER");
  std::string low = "AVENGER";
  Unicode::lowerCase(low);
  check("unicode_lowercase", low == "avenger");
  // On non-Windows naturalCompare falls back to the locale collation order.
  check("unicode_natural_order", Unicode::naturalCompare("alpha", "beta") && !Unicode::naturalCompare("beta", "alpha"));
  std::string rep = "a-b-c";
  Unicode::replace(rep, "-", "+");
  check("unicode_replace", rep == "a+b+c");

  // Surface::loadScr: a 320x200 raw image, pixel (x,y) = (x + y) & 0xff
  try {
    std::vector<unsigned char> scr(320 * 200);
    for (int y = 0; y < 200; ++y)
      for (int x = 0; x < 320; ++x) scr[y * 320 + x] = (unsigned char)((x + y) & 0xff);
    Surface s(320, 200);
    s.loadScr(tmpFile("img.SCR", scr));
    check("surface_scr_pixels", s.getPixel(0, 0) == 0 && s.getPixel(10, 3) == 13 && s.getPixel(319, 199) == ((319 + 199) & 0xff));
  } catch (const std::exception &e) {
    check("surface_scr_pixels", false);
  }

  // SurfaceSet::loadPck: one 32x40 frame, skip 2 rows, 3 pixels of colour 7, end marker
  try {
    std::vector<unsigned char> pck = {2, 0xFE, 1, 7, 7, 7, 0xFF};
    std::vector<unsigned char> tab = {0, 0, 0, 0};  // one 32-bit offset
    SurfaceSet set(32, 40);
    set.loadPck(tmpFile("set.PCK", pck), tmpFile("set.TAB", tab));
    Surface *f = set.getFrame(0);
    check("surfaceset_pck_frame", set.getTotalFrames() == 1 && f && f->getPixel(1, 2) == 7 && f->getPixel(0, 2) == 0);
  } catch (const std::exception &e) {
    check("surfaceset_pck_frame", false);
  }

  // Language::loadFile on the shipped en-US translation
  try {
    Language lang;
    lang.loadFile(root + "/bin/common/Language/en-US.yml");
    check("language_en_us", std::string(lang.getString("STR_NEW_GAME").c_str()) == "New Game");
  } catch (const std::exception &e) {
    check("language_en_us", false);
  }

  // MapDataSet::loadData: two 62-byte MCD records read through FileMap from TERRAIN/SELF.MCD
  try {
    const char *t = getenv("TMPDIR");
    std::string dir = std::string((t && *t) ? t : "/tmp") + "/oxc-selftest-data";
    mkdir(dir.c_str(), 0700);
    mkdir((dir + "/TERRAIN").c_str(), 0700);
    std::vector<unsigned char> mcd(2 * 62, 0);
    mcd[8] = 5;          // record 0 LOFT[0]
    mcd[39] = 4;         // record 0 TU_Walk
    mcd[42] = 20;        // record 0 Armor
    mcd[44] = 1;         // record 0 Die_MCD -> record 1
    mcd[62 + 42] = 255;  // record 1 Armor
    mcd[62 + 46] = 1;    // record 1 Alt_MCD -> itself
    std::vector<unsigned char> none;
    FILE *f;
    if ((f = fopen((dir + "/TERRAIN/SELF.MCD").c_str(), "wb"))) { fwrite(mcd.data(), 1, mcd.size(), f); fclose(f); }
    if ((f = fopen((dir + "/TERRAIN/SELF.PCK").c_str(), "wb"))) fclose(f);
    if ((f = fopen((dir + "/TERRAIN/SELF.TAB").c_str(), "wb"))) fclose(f);
    FileMap::load("selftest", dir, true);
    MapDataSet set("SELF");
    set.loadData(nullptr);
    check("terrain_mcd_records", set.getSize() == 2 && set.getObject(0)->getArmor() == 20 &&
          set.getObject(0)->getDieMCD() == 1 && set.getObject(0)->getLoftID(0) == 5 &&
          set.getObject(1)->getArmor() == 255 && set.getObject(1)->getAltMCD() == 1);
  } catch (const std::exception &e) {
    check("terrain_mcd_records", false);
  }

  printf("selftest: %d failed\n", failed);
  return failed ? 1 : 0;
}
