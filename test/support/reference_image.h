#pragma once

// Pictures of the tests against the references in test/fixtures/ui/. Every
// picture is also written to .pio/preview/. With INKTAVLA_UPDATE_PREVIEWS=1
// the references are written instead, and the tests that did so count as
// ignored: nothing was compared.

#include <unity.h>

#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>

#include "hal/png.h"

namespace test_support {

inline bool references_written = false;

inline std::string readFile(const std::string& path) {
  std::ifstream file(path, std::ios::binary);
  std::stringstream buffer;
  buffer << file.rdbuf();
  return buffer.str();
}

inline void writeFile(const std::string& path, const std::string& data) {
  std::filesystem::create_directories(std::filesystem::path(path).parent_path());
  std::ofstream(path, std::ios::binary) << data;
}

inline void checkPng(const std::string& png, const char* name) {
  writeFile(std::string(".pio/preview/") + name + ".png", png);
  const std::string reference = std::string("test/fixtures/ui/") + name + ".png";
  if (std::getenv("INKTAVLA_UPDATE_PREVIEWS") != nullptr) {
    writeFile(reference, png);
    references_written = true;
    return;
  }
  const std::string expected = readFile(reference);
  TEST_ASSERT_TRUE_MESSAGE(!expected.empty(), ("missing reference " + reference).c_str());
  TEST_ASSERT_TRUE_MESSAGE(hal::png::criticalChunks(expected) == png,
                           ("differs from " + reference + ", see .pio/preview/").c_str());
}

// For tearDown(), so that a test with several pictures writes all of them
// first. A failed test stays failed.
inline void ignoreIfReferencesWritten() {
  const bool written = references_written;
  references_written = false;
  if (written && !Unity.CurrentTestFailed) {
    TEST_IGNORE_MESSAGE("reference pictures written, not compared");
  }
}

}  // namespace test_support
