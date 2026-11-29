#include "browser/grouped_layout.h"
#include "test_check.h"

#include <array>
#include <print>
#include <stdexcept>
#include <string>

namespace {
  using luciole::GroupedLayout;
  using luciole::RowGroup;

  // E<row> for an entry, H<group> for a header, - for padding.
  std::string cells(const GroupedLayout& layout) {
    std::string result;
    for (std::size_t i = 0; i < layout.size(); ++i) {
      const auto item = layout.item(i);
      if (item.kind == GroupedLayout::Kind::Entry) {
        result += 'E' + std::to_string(item.index);
      } else if (item.kind == GroupedLayout::Kind::Header) {
        result += 'H' + std::to_string(item.index);
      } else {
        result += '-';
      }
      result += ' ';
    }
    return result;
  }

  std::array<RowGroup, 3> groups() {
    return {
        RowGroup{.firstRow = 0, .rowCount = 3, .label = "a"},
        RowGroup{.firstRow = 3, .rowCount = 6, .label = "b"},
        RowGroup{.firstRow = 9, .rowCount = 1, .label = "c"},
    };
  }

  void testIdentity() {
    GroupedLayout layout;
    layout.rebuild({}, 7, 3);
    TEST_CHECK(!layout.grouped() && layout.size() == 7);
    for (std::size_t row = 0; row < 7; ++row) {
      TEST_CHECK(layout.indexOfRow(row) == row && layout.anchorOfRow(row) == row && layout.rowAt(row) == row);
    }
    TEST_CHECK(!layout.rowAt(7) && !layout.rowFrom(7));
    TEST_CHECK(layout.verticalStep(1, 1) == 4 && layout.verticalStep(4, -1) == 1);
    // A short last line is reached at its last entry.
    TEST_CHECK(layout.verticalStep(5, 1) == 6 && layout.verticalStep(6, 1) == 6);
    layout.rebuild({}, 0, 1);
    TEST_CHECK(layout.size() == 0 && layout.verticalStep(0, 1) == 0);
  }

  void testSingleColumn() {
    const auto source = groups();
    GroupedLayout layout;
    layout.rebuild(source, 10, 1);
    TEST_CHECK(cells(layout) == "H0 E0 E1 E2 H1 E3 E4 E5 E6 E7 E8 H2 E9 ");
    TEST_CHECK(layout.anchorOfRow(0) == 0 && layout.anchorOfRow(1) == 2 && layout.anchorOfRow(3) == 4);
    TEST_CHECK(!layout.rowAt(4) && layout.rowFrom(4) == 3);
    TEST_CHECK(layout.verticalStep(2, 1) == 3 && layout.verticalStep(3, -1) == 2);
    TEST_CHECK(layout.verticalStep(0, -1) == 0 && layout.verticalStep(9, 1) == 9);
    TEST_CHECK(layout.verticalStep(1, 5) == 6 && layout.verticalStep(6, -100) == 0);
  }

  void testColumns() {
    const auto source = groups();
    GroupedLayout layout;
    layout.rebuild(source, 10, 4);
    TEST_CHECK(cells(layout) == "H0 - - - E0 E1 E2 - H1 - - - E3 E4 E5 E6 E7 E8 - - H2 - - - E9 - - - ");
    for (std::size_t row = 0; row < 10; ++row) {
      TEST_CHECK(layout.rowAt(layout.indexOfRow(row)) == row);
    }
    // The column is kept, or the nearest one before it.
    TEST_CHECK(layout.verticalStep(1, 1) == 4 && layout.verticalStep(4, 1) == 8);
    TEST_CHECK(layout.verticalStep(6, 1) == 8 && layout.verticalStep(8, 1) == 9);
    TEST_CHECK(layout.verticalStep(9, -1) == 7 && layout.verticalStep(5, -1) == 2);
    TEST_CHECK(layout.verticalStep(0, -1) == 0 && layout.verticalStep(9, 1) == 9);
  }
} // namespace

int main() {
  try {
    testIdentity();
    testSingleColumn();
    testColumns();
    std::println("grouped layout checks passed");
    return 0;
  } catch (const std::exception& error) {
    std::println(stderr, "grouped layout test: {}", error.what());
    return 1;
  }
}
