#include "browser/entry_groups.h"
#include "fs/gio_ptr.h"
#include "test_check.h"

#include <clocale>
#include <cstdint>
#include <print>
#include <stdexcept>
#include <string>

namespace {
  using luciole::DirectoryEntry;
  using luciole::EntryBrief;
  using luciole::EntryGroup;
  using luciole::FileType;
  using luciole::GroupField;

  EntryGroup byName(GroupField field, const std::string& name, FileType type = FileType::Regular) {
    const EntryBrief brief{
        .id = 1,
        .name = name,
        .displayName = name,
        .type = type,
        .hidden = name.starts_with('.'),
        .symlink = false,
        .linksToDirectory = false
    };
    return luciole::entryGroup(field, {.entry = brief, .typeLabel = {}});
  }

  EntryGroup
  byFacts(GroupField field, const DirectoryEntry* known, std::int64_t now = 0, FileType type = FileType::Regular) {
    const EntryBrief brief{
        .id = 1,
        .name = "a",
        .displayName = "a",
        .type = type,
        .hidden = false,
        .symlink = false,
        .linksToDirectory = false
    };
    return luciole::entryGroup(field, {.entry = brief, .known = known, .typeLabel = {}, .now = now});
  }

  std::int64_t at(int year, int month, int day, int hour = 12) {
    GDateTime* time = g_date_time_new_local(year, month, day, hour, 0, 0);
    const auto seconds = g_date_time_to_unix(time);
    g_date_time_unref(time);
    return seconds;
  }

  void testExtension() {
    TEST_CHECK(byName(GroupField::Extension, "a.JPG") == byName(GroupField::Extension, "b.jpg"));
    TEST_CHECK(byName(GroupField::Extension, "a.JPG").label == "jpg");
    TEST_CHECK(byName(GroupField::Extension, "backup.tar.gz").label == "tar.gz");
    TEST_CHECK(byName(GroupField::Extension, "holiday.2024.png").label == "png");
    TEST_CHECK(byName(GroupField::Extension, "data.zzunknown").label == "zzunknown");
    TEST_CHECK(byName(GroupField::Extension, "noext").label == "No Extension");
    TEST_CHECK(byName(GroupField::Extension, ".bashrc").label == "No Extension");
    TEST_CHECK(byName(GroupField::Extension, "trailing.").label == "No Extension");
    TEST_CHECK(byName(GroupField::Extension, ".config.toml").label == "toml");
    const auto folder = byName(GroupField::Extension, "photos.d", FileType::Directory);
    TEST_CHECK(folder.label == "Folders" && folder.number < byName(GroupField::Extension, "noext").number);
  }

  void testInitial() {
    TEST_CHECK(byName(GroupField::Name, "apple") == byName(GroupField::Name, "Avocado"));
    TEST_CHECK(byName(GroupField::Name, "apple").label == "A");
    TEST_CHECK(byName(GroupField::Name, "éclair").label == "É");
    TEST_CHECK(byName(GroupField::Name, "7zip").label == "0–9");
    TEST_CHECK(byName(GroupField::Name, "_private").label == "Other");
    TEST_CHECK(byName(GroupField::Name, "\xff").label == "Other");
    TEST_CHECK(byName(GroupField::Name, "7zip").number < byName(GroupField::Name, "apple").number);
    TEST_CHECK(byName(GroupField::Name, "apple").number < byName(GroupField::Name, "_x").number);
  }

  void testSize() {
    const auto label = [](std::uint64_t size) {
      DirectoryEntry entry;
      entry.size = size;
      return byFacts(GroupField::Size, &entry).label;
    };
    constexpr std::uint64_t kKiB = 1024;
    constexpr std::uint64_t kMiB = 1024 * kKiB;
    TEST_CHECK(label(0) == "Empty" && label(1) == "Tiny");
    TEST_CHECK(label(16 * kKiB - 1) == "Tiny" && label(16 * kKiB) == "Small");
    TEST_CHECK(label(kMiB - 1) == "Small" && label(kMiB) == "Medium");
    TEST_CHECK(label(128 * kMiB - 1) == "Medium" && label(128 * kMiB) == "Large");
    TEST_CHECK(label(1024 * kMiB - 1) == "Large" && label(1024 * kMiB) == "Huge");
    DirectoryEntry folder;
    TEST_CHECK(byFacts(GroupField::Size, &folder, 0, FileType::Directory).label == "Folders");
    TEST_CHECK(byFacts(GroupField::Size, &folder).unknown);
  }

  void testDates() {
    const auto label = [](std::int64_t time, std::int64_t now) {
      DirectoryEntry entry;
      entry.modifiedSeconds = static_cast<std::uint64_t>(time);
      return byFacts(GroupField::Modified, &entry, now).label;
    };
    // Thursday, 19 March 2026.
    const auto now = at(2026, 3, 19);
    TEST_CHECK(label(at(2026, 3, 19, 0), now) == "Today");
    TEST_CHECK(label(at(2026, 4, 1), now) == "Today");
    TEST_CHECK(label(at(2026, 3, 18, 23), now) == "Yesterday");
    TEST_CHECK(label(at(2026, 3, 16), now) == "Earlier This Week");
    TEST_CHECK(label(at(2026, 3, 15), now) == "Last Week");
    TEST_CHECK(label(at(2026, 3, 9), now) == "Last Week");
    TEST_CHECK(label(at(2026, 3, 8), now) == "Earlier This Month");
    TEST_CHECK(label(at(2026, 2, 28), now) == "Last Month");
    TEST_CHECK(label(at(2026, 1, 31), now) == "Earlier This Year");
    TEST_CHECK(label(at(2025, 12, 31), now) == "2025");
    // The week and the month before January reach into the previous year.
    const auto january = at(2026, 1, 20);
    TEST_CHECK(label(at(2025, 12, 1), january) == "Last Month");
    TEST_CHECK(label(at(2026, 1, 1), at(2026, 1, 2)) == "Yesterday");
    DirectoryEntry newer;
    DirectoryEntry older;
    newer.modifiedSeconds = static_cast<std::uint64_t>(at(2025, 6, 1));
    older.modifiedSeconds = static_cast<std::uint64_t>(at(2019, 6, 1));
    TEST_CHECK(byFacts(GroupField::Modified, &newer, now).number < byFacts(GroupField::Modified, &older, now).number);
  }

  void testUnknownAndText() {
    TEST_CHECK(byFacts(GroupField::Modified, nullptr).unknown);
    TEST_CHECK(byFacts(GroupField::Size, nullptr).label == "Unknown");
    TEST_CHECK(byName(GroupField::Type, "a").unknown);
    DirectoryEntry entry;
    TEST_CHECK(byFacts(GroupField::Owner, &entry).unknown);
    TEST_CHECK(byFacts(GroupField::Created, &entry).unknown);
    const EntryBrief brief{
        .id = 1,
        .name = "a",
        .displayName = "a",
        .type = FileType::Regular,
        .hidden = false,
        .symlink = false,
        .linksToDirectory = false
    };
    const auto location = luciole::Location::fromPath("/tmp/luciole-groups/a");
    TEST_CHECK(
        luciole::entryGroup(GroupField::Location, {.entry = brief, .typeLabel = {}, .location = &location}).label
        == "/tmp/luciole-groups"
    );
    TEST_CHECK(
        luciole::entryGroup(GroupField::Type, {.entry = brief, .typeLabel = "JPEG image"}).label == "JPEG image"
    );
  }
} // namespace

int main() {
  try {
    g_setenv("LC_ALL", "C.UTF-8", true);
    std::setlocale(LC_ALL, "C.UTF-8");
    testExtension();
    testInitial();
    testSize();
    testDates();
    testUnknownAndText();
    std::println("entry group checks passed");
    return 0;
  } catch (const std::exception& error) {
    std::println(stderr, "entry groups test: {}", error.what());
    return 1;
  }
}
