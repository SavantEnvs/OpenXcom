// Shared helpers for the OpenXcom fuzz harnesses (mayhem integration layer).
// The engine's loaders take a file NAME, not a buffer, so each input is written to a
// private scratch file under $TMPDIR (default /tmp) and the loader is pointed at it.
#pragma once
#include <cstdint>
#include <cstdlib>
#include <cstdio>
#include <string>
#include <unistd.h>
#include "../../src/Engine/Logger.h"
#include "../../src/Engine/Options.h"

namespace fuzz {

// One scratch path per process (the suffix keeps the extension the engine expects).
inline std::string scratchPath(const char *suffix) {
  const char *t = getenv("TMPDIR");
  std::string dir = (t && *t) ? t : "/tmp";
  return dir + "/oxc-fuzz-" + std::to_string(getpid()) + suffix;
}

inline bool writeFile(const std::string &path, const uint8_t *data, size_t size) {
  FILE *f = fopen(path.c_str(), "wb");
  if (!f) return false;
  if (size && fwrite(data, 1, size, f) != size) { fclose(f); return false; }
  fclose(f);
  return true;
}

// Process-wide engine state set once and never changed by an input: option defaults and a
// silent logger.
inline void initEngine() {
  OpenXcom::Logger::reportingLevel() = OpenXcom::LOG_FATAL;
  OpenXcom::Logger::logFile() = "/dev/null";
  OpenXcom::Options::create();
  OpenXcom::Options::resetDefault(true);
  OpenXcom::Options::mute = false;
}

}  // namespace fuzz
