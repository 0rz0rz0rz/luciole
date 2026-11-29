#pragma once

#include "render/scene/node.h"
#include "ui/controls/selection_contour.h"
#include "ui/palette.h"

#include <cstddef>
#include <string>
#include <vector>

class Box;
class Label;

namespace luciole {
  struct GroupHeaderLine {
    float top = 0; // Of the header's cell, within the decoration.
    std::string label;
    std::size_t count = 0;
    bool operator==(const GroupHeaderLine&) const = default;
  };

  // The artwork behind a file view's cells: the selection contour, then a label, item count and rule across each
  // group header line. A header sits at the bottom of its cell, next to the group it introduces.
  class FileViewDecoration final : public Node {
  public:
    FileViewDecoration();
    SelectionContour& contour() { return *m_contour; }
    void bindHeaders(std::vector<GroupHeaderLine> lines, float cellHeight, bool rtl);

  protected:
    void doLayout(Renderer& renderer) override;

  private:
    struct Row {
      Label* label;
      Label* count;
      Box* rule;
    };
    SelectionContour* m_contour = nullptr;
    std::vector<Row> m_rows;
    std::vector<GroupHeaderLine> m_lines;
    float m_cellHeight = 0;
    bool m_rtl = false;
    Signal<>::ScopedConnection m_paletteConn;
  };
} // namespace luciole
