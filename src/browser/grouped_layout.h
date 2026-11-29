#pragma once

#include "browser/directory_model.h"

#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <vector>

namespace luciole {
  // Maps a view's cells to model rows when group headers take space between them. A group starts a new line with a
  // header cell, pads that line and its last one with spacers, and keeps its rows in order. Without groups the
  // cells are the rows.
  class GroupedLayout {
  public:
    enum class Kind : std::uint8_t { Entry, Header, Spacer };
    struct Item {
      Kind kind = Kind::Entry;
      std::size_t index = 0; // The model row of an entry, otherwise the group.
    };

    // `groups` cover `rowCount` rows in order, or are empty.
    void rebuild(std::span<const RowGroup> groups, std::size_t rowCount, std::size_t columns);
    bool grouped() const { return !m_blocks.empty(); }
    std::size_t columns() const { return m_columns; }
    std::size_t size() const { return m_size; }
    // `index` must be below size().
    Item item(std::size_t index) const;
    std::optional<std::size_t> rowAt(std::size_t index) const;
    // The row at `index`, or else the next one; nullopt past the last row.
    std::optional<std::size_t> rowFrom(std::size_t index) const;
    // The cell of `row`, which must be a model row.
    std::size_t indexOfRow(std::size_t row) const;
    // The cell to bring to the top so `row` shows: its group's header when it begins that group.
    std::size_t anchorOfRow(std::size_t row) const;
    // The row `lines` entry lines below (negative: above) `row`, in the same column or the nearest one before it.
    // Stops at the first and last lines.
    std::size_t verticalStep(std::size_t row, std::ptrdiff_t lines) const;

  private:
    struct Block {
      std::size_t start = 0; // The header's cell.
      std::size_t firstRow = 0;
      std::size_t rowCount = 0;
    };
    std::size_t blockOfRow(std::size_t row) const;

    std::vector<Block> m_blocks;
    std::size_t m_columns = 1;
    std::size_t m_size = 0;
  };
} // namespace luciole
