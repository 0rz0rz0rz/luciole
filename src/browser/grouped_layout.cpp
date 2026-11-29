#include "browser/grouped_layout.h"

#include <algorithm>
#include <functional>

void luciole::GroupedLayout::rebuild(std::span<const RowGroup> groups, std::size_t rowCount, std::size_t columns) {
  m_columns = std::max<std::size_t>(1, columns);
  m_blocks.clear();
  m_blocks.reserve(groups.size());
  std::size_t start = 0;
  for (const auto& group : groups) {
    m_blocks.push_back({.start = start, .firstRow = group.firstRow, .rowCount = group.rowCount});
    start += m_columns * (1 + (group.rowCount + m_columns - 1) / m_columns);
  }
  m_size = m_blocks.empty() ? rowCount : start;
}

luciole::GroupedLayout::Item luciole::GroupedLayout::item(std::size_t index) const {
  if (m_blocks.empty()) {
    return {.kind = Kind::Entry, .index = index};
  }
  const auto next = std::ranges::upper_bound(m_blocks, index, std::less{}, &Block::start);
  const auto group = static_cast<std::size_t>(next - m_blocks.begin()) - 1;
  const auto& block = m_blocks[group];
  const auto offset = index - block.start;
  if (offset == 0) {
    return {.kind = Kind::Header, .index = group};
  }
  if (offset < m_columns || offset - m_columns >= block.rowCount) {
    return {.kind = Kind::Spacer, .index = group};
  }
  return {.kind = Kind::Entry, .index = block.firstRow + offset - m_columns};
}

std::optional<std::size_t> luciole::GroupedLayout::rowAt(std::size_t index) const {
  if (index >= m_size) {
    return std::nullopt;
  }
  const auto found = item(index);
  return found.kind == Kind::Entry ? std::optional(found.index) : std::nullopt;
}

std::optional<std::size_t> luciole::GroupedLayout::rowFrom(std::size_t index) const {
  // A header and its padding span less than two lines.
  for (; index < m_size; ++index) {
    if (const auto row = rowAt(index)) {
      return row;
    }
  }
  return std::nullopt;
}

std::size_t luciole::GroupedLayout::blockOfRow(std::size_t row) const {
  const auto next = std::ranges::upper_bound(m_blocks, row, std::less{}, &Block::firstRow);
  return static_cast<std::size_t>(next - m_blocks.begin()) - 1;
}

std::size_t luciole::GroupedLayout::indexOfRow(std::size_t row) const {
  if (m_blocks.empty()) {
    return row;
  }
  const auto& block = m_blocks[blockOfRow(row)];
  return block.start + m_columns + (row - block.firstRow);
}

std::size_t luciole::GroupedLayout::anchorOfRow(std::size_t row) const {
  if (m_blocks.empty()) {
    return row;
  }
  const auto& block = m_blocks[blockOfRow(row)];
  return row == block.firstRow ? block.start : indexOfRow(row);
}

std::size_t luciole::GroupedLayout::verticalStep(std::size_t row, std::ptrdiff_t lines) const {
  if (m_size == 0) {
    return row;
  }
  const auto start = indexOfRow(row);
  const auto column = start % m_columns;
  const auto lineCount = static_cast<std::ptrdiff_t>((m_size + m_columns - 1) / m_columns);
  const std::ptrdiff_t direction = lines < 0 ? -1 : 1;
  auto line = static_cast<std::ptrdiff_t>(start / m_columns);
  auto result = row;
  while (lines != 0) {
    line += direction;
    if (line < 0 || line >= lineCount) {
      break;
    }
    // A line's entries start at its first column, so one without an entry there holds a header or nothing.
    const auto first = static_cast<std::size_t>(line) * m_columns;
    if (!rowAt(first)) {
      continue;
    }
    auto target = column;
    while (!rowAt(first + target)) {
      --target;
    }
    result = *rowAt(first + target);
    lines -= direction;
  }
  return result;
}
