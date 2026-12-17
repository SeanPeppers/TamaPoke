// Reading GitHub's answer about the latest desktop release (desktop/release.h).
#include "framework.h"
#include "../desktop/release.h"

static const char *const ANSWER = R"({
  "tag_name": "desktop-12", "name": "TamaPoke for Windows and Linux",
  "assets": [
    {"name": "TamaPoke-linux", "label": "", "uploader": {"id": 1}, "size": 5500000},
    {"name": "TamaPoke-linux.tar.gz", "size": 4600000},
    {"name": "TamaPoke.exe", "size":5836800,"download_count": 7}
  ]})";

TEST(release, finds_the_number_and_the_size_of_its_own_file) {
  Release r = readRelease(ANSWER, "TamaPoke.exe");
  CHECK_EQ(r.number, 12);
  CHECK_EQ((int)r.size, 5836800);
  CHECK_EQ((int)readRelease(ANSWER, "TamaPoke-linux").size, 5500000);
}

TEST(release, ignores_answers_that_are_not_an_update) {
  CHECK_EQ(readRelease("", "TamaPoke.exe").number, 0);
  CHECK_EQ(readRelease("{\"message\": \"rate limit\"}", "TamaPoke.exe").number, 0);
  CHECK_EQ(readRelease(ANSWER, "TamaPoke.dmg").number, 0);
  CHECK_EQ(readRelease("{\"tag_name\": \"desktop-12\", \"name\": \"TamaPoke.exe\"", "TamaPoke.exe").number, 0);
  CHECK_EQ(readRelease("{\"tag_name\": \"board-12\", \"name\": \"TamaPoke.exe\", \"size\": 5}", "TamaPoke.exe").number, 0);
}

TEST(release, only_published_versions_have_a_number) {
  CHECK_EQ(releaseNumber("desktop-3"), 3);
  CHECK(releaseNumber("desktop-10") > releaseNumber("desktop-9"));
  for (const char *tag : {"", "dev", "test", "desktop-", "desktop-3b", "desktop--3", "desktop-99999999999"})
    CHECK_EQ(releaseNumber(tag), 0);
}
