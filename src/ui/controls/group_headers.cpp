#include "ui/controls/group_headers.h"

#include "ui/builders.h"
#include "ui/style.h"

#include <algorithm>
#include <format>

namespace {
  constexpr float kBandHeight = 24.0F;
} // namespace

luciole::FileViewDecoration::FileViewDecoration() {
  setHitTestVisible(false);
  m_contour = static_cast<SelectionContour*>(addChild(std::make_unique<SelectionContour>()));
  m_paletteConn = paletteChanged().connect([this] { markLayoutDirty(); });
}

void luciole::FileViewDecoration::bindHeaders(std::vector<GroupHeaderLine> lines, float cellHeight, bool rtl) {
  if (lines == m_lines && cellHeight == m_cellHeight && rtl == m_rtl) {
    return;
  }
  while (m_rows.size() < lines.size()) {
    Row row{};
    addChild(ui::label({.out = &row.label, .fontWeight = FontWeight::SemiBold, .maxLines = 1}));
    addChild(ui::label({.out = &row.count, .fontSize = Style::fontSizeCaption, .maxLines = 1}));
    addChild(ui::box({.out = &row.rule}));
    m_rows.push_back(row);
  }
  for (std::size_t i = 0; i < m_rows.size(); ++i) {
    const bool used = i < lines.size();
    auto& row = m_rows[i];
    row.label->setVisible(used);
    row.count->setVisible(used);
    row.rule->setVisible(used);
    if (used) {
      row.label->setText(lines[i].label);
      row.count->setText(std::format("{}", lines[i].count));
    }
  }
  m_lines = std::move(lines);
  m_cellHeight = cellHeight;
  m_rtl = rtl;
  markLayoutDirty();
}

void luciole::FileViewDecoration::doLayout(Renderer& renderer) {
  m_contour->setPosition(0, 0);
  m_contour->setSize(width(), height());
  if (m_contour->visible()) {
    m_contour->layout(renderer);
  }
  const float band = std::min(kBandHeight, m_cellHeight);
  const float inset = Style::spaceSm;
  for (std::size_t i = 0; i < m_lines.size(); ++i) {
    const auto& row = m_rows[i];
    const float middle = m_lines[i].top + m_cellHeight - band * 0.5F;
    float cursor = inset;
    const auto place = [&](Node& node, float nodeWidth, float nodeHeight) {
      const float x = m_rtl ? width() - cursor - nodeWidth : cursor;
      node.arrange(renderer, {x, middle - nodeHeight * 0.5F, nodeWidth, nodeHeight});
      cursor += nodeWidth + Style::spaceSm;
    };
    row.label->setColor(colorSpecFromRole(ColorRole::OnSurface));
    row.count->setColor(colorSpecFromRole(ColorRole::OnSurfaceVariant));
    const auto countSize = row.count->Node::measure(renderer, LayoutConstraints{});
    // A long label gives way to the count.
    row.label->setMaxWidth(std::max(1.0F, width() - inset * 2 - Style::spaceSm - countSize.width));
    const auto labelSize = row.label->Node::measure(renderer, LayoutConstraints{});
    place(*row.label, labelSize.width, labelSize.height);
    place(*row.count, countSize.width, countSize.height);
    row.rule->setFill(colorSpecFromRole(ColorRole::OutlineVariant));
    place(*row.rule, std::max(0.0F, width() - cursor - inset), 1.0F);
  }
}
