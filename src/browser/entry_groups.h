#pragma once

#include "fs/directory_session.h"
#include "model/directory_options.h"

#include <cstdint>
#include <string>
#include <string_view>

namespace luciole {
  // The group one entry belongs to. Groups order by `number`, then by `sortKey`; unknown ones come last.
  struct EntryGroup {
    std::string label;
    std::string sortKey;
    std::int64_t number = 0;
    bool unknown = false;
    bool operator==(const EntryGroup&) const = default;
  };

  // Everything one entry's group depends on.
  struct EntryGroupInput {
    const EntryBrief& entry;
    const DirectoryEntry* known = nullptr; // Null while the detailed facts are pending.
    std::string_view typeLabel;            // Empty while the type is unknown.
    const Location* location = nullptr;    // Needed by GroupField::Location only.
    std::int64_t now = 0;                  // Seconds since the epoch, shared by one sort.
  };

  [[nodiscard]] EntryGroup entryGroup(GroupField field, const EntryGroupInput& input);
} // namespace luciole
