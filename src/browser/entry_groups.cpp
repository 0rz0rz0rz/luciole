#include "browser/entry_groups.h"

#include "browser/entry_details.h"
#include "browser/location_presentation.h"
#include "fs/file_filter.h"
#include "fs/gio_ptr.h"
#include "fs/name_matching.h"

#include <algorithm>
#include <array>
#include <format>
#include <gio/gio.h>
#include <memory>
#include <utility>

namespace {
  using luciole::EntryGroup;
  using DateTime = std::unique_ptr<GDateTime, decltype(&g_date_time_unref)>;

  EntryGroup unknownGroup() { return {.label = "Unknown", .sortKey = {}, .number = 0, .unknown = true}; }

  // Ranks ahead of the text groups of the same field.
  EntryGroup folderGroup() { return {.label = "Folders", .sortKey = {}, .number = -1}; }

  EntryGroup textGroup(std::string label, std::int64_t number = 0) {
    const luciole::GString key(g_utf8_collate_key_for_filename(luciole::foldedDisplayText(label).c_str(), -1));
    return {.label = std::move(label), .sortKey = key.get(), .number = number};
  }

  EntryGroup extensionGroup(const luciole::EntryBrief& entry) {
    if (entry.type == luciole::FileType::Directory || entry.linksToDirectory) {
      return folderGroup();
    }
    const std::string_view name = entry.displayName;
    // A leading dot marks a hidden file rather than starting an extension.
    const auto dot = name.rfind('.');
    if (dot == std::string_view::npos || dot == 0 || dot + 1 == name.size()) {
      return {.label = "No Extension", .sortKey = {}, .number = 0};
    }
    const auto folded = luciole::foldedDisplayText(std::string(name));
    const auto known = luciole::knownExtensionLength(folded);
    const auto start = known != 0 && known < folded.size() ? folded.size() - known : folded.rfind('.');
    return textGroup(folded.substr(start + 1), 1);
  }

  EntryGroup initialGroup(std::string_view displayName) {
    const std::string name(displayName);
    if (name.empty() || g_utf8_validate(name.data(), static_cast<gssize>(name.size()), nullptr) == FALSE) {
      return {.label = "Other", .sortKey = {}, .number = 2};
    }
    const gunichar first = g_utf8_get_char(name.c_str());
    if (g_unichar_isdigit(first) != FALSE) {
      return {.label = "0–9", .sortKey = {}, .number = 0};
    }
    if (g_unichar_isalpha(first) == FALSE) {
      return {.label = "Other", .sortKey = {}, .number = 2};
    }
    std::array<char, 6> bytes{};
    const auto length = g_unichar_to_utf8(g_unichar_toupper(first), bytes.data());
    return textGroup(std::string(bytes.data(), static_cast<std::size_t>(length)), 1);
  }

  EntryGroup sizeGroup(std::uint64_t size) {
    struct Bucket {
      std::uint64_t below;
      std::string_view label;
    };
    constexpr std::uint64_t kKiB = 1024;
    constexpr std::uint64_t kMiB = 1024 * kKiB;
    constexpr std::uint64_t kGiB = 1024 * kMiB;
    constexpr std::array<Bucket, 5> kBuckets{
        {{1, "Empty"}, {16 * kKiB, "Tiny"}, {kMiB, "Small"}, {128 * kMiB, "Medium"}, {kGiB, "Large"}}
    };
    const auto* const found =
        std::ranges::find_if(kBuckets, [size](const Bucket& bucket) { return size < bucket.below; });
    return {
        .label = std::string(found == kBuckets.end() ? "Huge" : found->label),
        .sortKey = {},
        .number = found - kBuckets.begin()
    };
  }

  // The local calendar day, counted from year 1.
  std::int64_t dayNumber(GDateTime* time) {
    GDate date;
    g_date_clear(&date, 1);
    g_date_set_dmy(
        &date, static_cast<GDateDay>(g_date_time_get_day_of_month(time)),
        static_cast<GDateMonth>(g_date_time_get_month(time)), static_cast<GDateYear>(g_date_time_get_year(time))
    );
    return g_date_get_julian(&date);
  }

  // Newest first: the numbers rise with age, and each earlier year follows the named periods.
  EntryGroup dateGroup(std::uint64_t seconds, std::int64_t now) {
    if (seconds > static_cast<std::uint64_t>(G_MAXINT64)) {
      return unknownGroup();
    }
    const DateTime then(g_date_time_new_from_unix_local(static_cast<gint64>(seconds)), &g_date_time_unref);
    const DateTime today(g_date_time_new_from_unix_local(now), &g_date_time_unref);
    if (!then || !today) {
      return unknownGroup();
    }
    const auto day = dayNumber(then.get());
    const auto current = dayNumber(today.get());
    // Weeks start on Monday.
    const auto week = current - (g_date_time_get_day_of_week(today.get()) - 1);
    const auto year = g_date_time_get_year(then.get());
    const bool thisYear = year == g_date_time_get_year(today.get());
    const bool thisMonth = thisYear && g_date_time_get_month(then.get()) == g_date_time_get_month(today.get());
    const auto named = [](std::string_view label, std::int64_t number) {
      return EntryGroup{.label = std::string(label), .sortKey = {}, .number = number};
    };
    // Times ahead of the clock count as today.
    if (day >= current) {
      return named("Today", 0);
    }
    if (day == current - 1) {
      return named("Yesterday", 1);
    }
    if (day >= week) {
      return named("Earlier This Week", 2);
    }
    if (day >= week - 7) {
      return named("Last Week", 3);
    }
    if (thisMonth) {
      return named("Earlier This Month", 4);
    }
    const auto previousMonth = DateTime(g_date_time_add_months(today.get(), -1), &g_date_time_unref);
    if (previousMonth
        && year == g_date_time_get_year(previousMonth.get())
        && g_date_time_get_month(then.get()) == g_date_time_get_month(previousMonth.get())) {
      return named("Last Month", 5);
    }
    if (thisYear) {
      return named("Earlier This Year", 6);
    }
    // GDateTime years stay within 1 to 9999.
    return {.label = std::format("{}", year), .sortKey = {}, .number = 10000 - year + 6};
  }

  EntryGroup factGroup(luciole::GroupField field, const luciole::EntryGroupInput& input) {
    using luciole::GroupField;
    const auto* known = input.known;
    if (known == nullptr) {
      return unknownGroup();
    }
    if (field == GroupField::Owner || field == GroupField::Group) {
      const auto& account = field == GroupField::Owner ? known->details.owner : known->details.group;
      return account ? textGroup(std::string(*account)) : unknownGroup();
    }
    if (field == GroupField::Size
        && (input.entry.type == luciole::FileType::Directory || input.entry.linksToDirectory)) {
      return folderGroup();
    }
    const auto sort = luciole::groupSortField(field);
    const auto value = sort ? luciole::entrySortNumber(*known, *sort) : std::nullopt;
    if (!value) {
      return unknownGroup();
    }
    return field == GroupField::Size ? sizeGroup(*value) : dateGroup(*value, input.now);
  }
} // namespace

luciole::EntryGroup luciole::entryGroup(GroupField field, const EntryGroupInput& input) {
  switch (field) {
  case GroupField::None:
    return {};
  case GroupField::Extension:
    return extensionGroup(input.entry);
  case GroupField::Name:
    return initialGroup(input.entry.displayName);
  case GroupField::Type:
    return input.typeLabel.empty() ? unknownGroup() : textGroup(std::string(input.typeLabel));
  case GroupField::Location: {
    const auto parent = input.location != nullptr ? input.location->parent() : std::nullopt;
    return parent ? textGroup(locationEditText(*parent)) : unknownGroup();
  }
  case GroupField::Size:
  case GroupField::Modified:
  case GroupField::Accessed:
  case GroupField::Created:
  case GroupField::Owner:
  case GroupField::Group:
    return factGroup(field, input);
  }
  std::unreachable();
}
