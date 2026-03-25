#include "Renderer.hpp"
#include "AST.hpp"
#include "config/Colors.hpp"
#include "config/Config.hpp"
#include "ts_bash_highlights.hpp"
#include "ts_c_highlights.hpp"
#include "ts_c_sharp_highlights.hpp"
#include "ts_cpp_highlights.hpp"
#include "ts_css_highlights.hpp"
#include "ts_html_highlights.hpp"
#include "ts_java_highlights.hpp"
#include "ts_javascript_highlights.hpp"
#include "ts_lua_highlights.hpp"
#include "ts_python_highlights.hpp"
#include "ts_ruby_highlights.hpp"
#include "ts_rust_highlights.hpp"
#include <algorithm>
#include <array>
#include <cstdint>
#include <cstring>
#include <ncurses.h>
#include <spdlog/spdlog.h>
#include <string>
#include <tree_sitter/api.h>
#include <unordered_map>
#include <vector>

extern "C" {
const TSLanguage *tree_sitter_bash();
const TSLanguage *tree_sitter_c();
const TSLanguage *tree_sitter_cpp();
const TSLanguage *tree_sitter_c_sharp();
const TSLanguage *tree_sitter_css();
const TSLanguage *tree_sitter_html();
const TSLanguage *tree_sitter_javascript();
const TSLanguage *tree_sitter_java();
const TSLanguage *tree_sitter_lua();
const TSLanguage *tree_sitter_python();
const TSLanguage *tree_sitter_ruby();
const TSLanguage *tree_sitter_rust();
}

using namespace QuickNotes::Config::Colors;

namespace {
std::string cellText(const QuickNotes::Markdown::TableCellNode &cell) {
  std::string text;
  for (const auto &child : cell.children) {
    if (auto *t =
            dynamic_cast<const QuickNotes::Markdown::TextNode *>(child.get())) {
      text += t->value;
    }
  }
  return text;
}
} // namespace

namespace QuickNotes::Markdown {

// --- Public Methods ---

// Constructor.
Renderer::Renderer(WINDOW *window, const Config::Config &config)
    : m_window(window),
      m_config(config) {
  start_color();
  if (can_change_color()) {
    initColorPairs(m_config);
    wbkgd(m_window, COLOR_PAIR(PAIR_TEXT));
  }
}

void Renderer::visit(const DocumentNode &node) {
  for (const auto &child : node.children) {
    child->accept(*this);
  }
}

void Renderer::visit(const HeadingNode &node) {
  static constexpr std::array<const char *, 6> HEADING_SYMBOLS = {
      "①",
      "②",
      "③",
      "④",
      "⑤",
      "⑥",
  };
  std::string prefix(node.level - 1, ' ');
  prefix += HEADING_SYMBOLS[node.level - 1];
  int pair;
  switch (node.level) {
    case 1: pair = PAIR_HEADING_1; break;
    case 2: pair = PAIR_HEADING_2; break;
    case 3: pair = PAIR_HEADING_3; break;
    case 4: pair = PAIR_HEADING_4; break;
    case 5: pair = PAIR_HEADING_5; break;
    case 6: pair = PAIR_HEADING_6; break;
    default: pair = PAIR_HEADING_6; break;
  }
  wattron(m_window, COLOR_PAIR(pair) | A_BOLD);
  wmove(m_window, m_currentRow, m_currentColumn);
  wprintw(m_window, "%s", prefix.c_str());
  m_currentColumn += (node.level - 1) + 2;
  for (const auto &child : node.children) {
    child->accept(*this);
  }
  int width = getmaxx(m_window);
  mvwprintw(
      m_window,
      m_currentRow,
      m_currentColumn,
      "%-*s",
      width - m_currentColumn,
      ""
  );
  wattroff(m_window, COLOR_PAIR(pair) | A_BOLD);
  m_currentRow++;
  m_currentColumn = COLUMN_START;
  m_currentRow++;
}

void Renderer::visit(const ParagraphNode &node) {
  wmove(m_window, m_currentRow, m_currentColumn);
  for (const auto &child : node.children) {
    child->accept(*this);
  }
  m_currentRow += EMPTY_LINE;
  m_currentColumn = COLUMN_START;
}

void Renderer::visit(const CodeBlockNode &node) {
  std::string code;
  int width = getmaxx(m_window);
  for (const auto &child : node.children) {
    if (auto *text = dynamic_cast<const TextNode *>(child.get())) {
      code = text->value;
    }
  }

  // Build a color pair for every byte, defaulting to the plain code block color.
  // Spans are applied in order so later (more specific) captures override earlier ones.
  std::vector<int> byteColors(code.size(), PAIR_CODE_BLOCK);
  for (const auto &h : highlight(code, node.language)) {
    uint32_t end = std::min(h.end, static_cast<uint32_t>(code.size()));
    for (uint32_t i = h.start; i < end; i++) {
      byteColors[i] = h.colorPair;
    }
  }

  uint32_t pos = 0;
  int col      = COLUMN_START;

  while (pos <= code.size()) {
    bool atEnd     = (pos == code.size());
    bool atNewline = !atEnd && code[pos] == '\n';

    if (atNewline || atEnd) {
      // Pad remainder of line with code block background
      wattron(m_window, COLOR_PAIR(PAIR_CODE_BLOCK));
      mvwprintw(m_window, m_currentRow, col, "%-*s", width - col, "");
      wattroff(m_window, COLOR_PAIR(PAIR_CODE_BLOCK));
      m_currentRow++;
      col = COLUMN_START;
      if (atEnd) break;
      pos++;
      continue;
    }

    // Find the extent of the current color run
    int currentColor = byteColors[pos];
    uint32_t runEnd  = pos;
    while (runEnd < code.size() && code[runEnd] != '\n' &&
           byteColors[runEnd] == currentColor) {
      runEnd++;
    }

    wattron(m_window, COLOR_PAIR(currentColor));
    mvwaddnstr(m_window, m_currentRow, col, code.c_str() + pos, runEnd - pos);
    wattroff(m_window, COLOR_PAIR(currentColor));
    col += static_cast<int>(runEnd - pos);
    pos = runEnd;
  }

  m_currentRow += EMPTY_LINE;
  m_currentColumn = COLUMN_START;
}

void Renderer::visit(const BlockQuoteNode &node) {
  m_indentLevel++;
  m_currentColumn = m_indentLevel * 2;
  for (const auto &child : node.children) {
    wattron(m_window, COLOR_PAIR(PAIR_BLOCK_QUOTE_LEFT_BORDER));
    mvwaddch(m_window, m_currentRow, COLUMN_START, ACS_VLINE);
    wattroff(m_window, COLOR_PAIR(PAIR_BLOCK_QUOTE_LEFT_BORDER));
    child->accept(*this);
  }
  m_indentLevel--;
  m_currentColumn = m_indentLevel * 2;
  m_currentRow++;
}

void Renderer::visit(const ListNode &node) {
  m_listKindStack.push(node.kind);
  m_listDepth++;
  m_listIndex = 1;
  for (const auto &item : node.items) {
    item->accept(*this);
  }
  m_listDepth--;
  m_listKindStack.pop();
  m_currentRow++;
}

void Renderer::visit(const ListItemNode &node) {
  static constexpr std::array<const char *, 4> BULLETS = {"●", "○", "◆", "◇"};
  int indent = m_listDepth * 2;
  ListKind kind = m_listKindStack.top();
  wattron(m_window, COLOR_PAIR(PAIR_LIST_BULLETS));
  if (kind == ListKind::UNORDERED) {
    int depth = std::clamp(m_listDepth - 1, 0, (int)BULLETS.size() - 1);
    mvwprintw(m_window, m_currentRow, indent, "%s", BULLETS[depth]);
  } else {
    mvwprintw(m_window, m_currentRow, indent, "%d.", m_listIndex++);
  }
  wattroff(m_window, COLOR_PAIR(PAIR_LIST_BULLETS));
  m_currentColumn = indent + 3;
  for (const auto &child : node.children) {
    child->accept(*this);
  }
  m_currentRow++;
  m_currentColumn = COLUMN_START;
}

void Renderer::visit(const TableNode &node) {
  m_columnWidths.clear();
  m_columnAlignments = node.columnAlignments;

  for (const auto &rowPtr : node.rows) {
    const auto *row = dynamic_cast<const TableRowNode *>(rowPtr.get());
    if (!row) continue;
    for (size_t i = 0; i < row->cells.size(); i++) {
      const auto *cell =
          dynamic_cast<const TableCellNode *>(row->cells[i].get());
      if (!cell) continue;
      int width = static_cast<int>(cellText(*cell).size());
      if (i >= m_columnWidths.size()) {
        m_columnWidths.push_back(width);
      } else {
        m_columnWidths[i] = std::max(m_columnWidths[i], width);
      }
    }
  }
  auto drawHBorder = [&](chtype left, chtype mid, chtype right) {
    wattron(m_window, COLOR_PAIR(PAIR_TABLE_BORDERS));
    mvwaddch(m_window, m_currentRow, 0, left);
    int col = 1;
    for (size_t i = 0; i < m_columnWidths.size(); i++) {
      mvwhline(m_window, m_currentRow, col, ACS_HLINE, m_columnWidths[i] + 2);
      col += m_columnWidths[i] + 2;
      mvwaddch(
          m_window,
          m_currentRow,
          col,
          i < m_columnWidths.size() - 1 ? mid : right
      );
      col++;
    }
    wattroff(m_window, COLOR_PAIR(PAIR_TABLE_BORDERS));
    m_currentRow++;
  };

  drawHBorder(ACS_ULCORNER, ACS_TTEE, ACS_URCORNER);

  for (const auto &row : node.rows) {
    row->accept(*this);
  }

  drawHBorder(ACS_LLCORNER, ACS_BTEE, ACS_LRCORNER);

  m_currentRow++;
  m_currentColumn = 0;
}

void Renderer::visit(const TableRowNode &node) {
  m_inTableHeader = node.isHeader;
  m_currentCell = 0;
  wattron(m_window, COLOR_PAIR(PAIR_TABLE_BORDERS));
  mvwaddch(m_window, m_currentRow, 0, ACS_VLINE);
  wattroff(m_window, COLOR_PAIR(PAIR_TABLE_BORDERS));
  for (const auto &cell : node.cells) {
    cell->accept(*this);
  }
  m_currentRow++;
  if (node.isHeader) {
    wattron(m_window, COLOR_PAIR(PAIR_TABLE_BORDERS));
    mvwaddch(m_window, m_currentRow, 0, ACS_LTEE);
    int col = 1;
    for (size_t i = 0; i < m_columnWidths.size(); i++) {
      mvwhline(m_window, m_currentRow, col, ACS_HLINE, m_columnWidths[i] + 2);
      col += m_columnWidths[i] + 2;
      mvwaddch(
          m_window,
          m_currentRow,
          col,
          i < m_columnWidths.size() - 1 ? ACS_PLUS : ACS_RTEE
      );
      col++;
    }
    wattroff(m_window, COLOR_PAIR(PAIR_TABLE_BORDERS));
    m_currentRow++;
  }
  m_currentColumn = COLUMN_START;
}

void Renderer::visit(const TableCellNode &node) {
  int colWidth = m_currentCell < static_cast<int>(m_columnWidths.size()) ?
                     m_columnWidths[m_currentCell] :
                     0;

  ColumnAlignment alignment =
      m_currentCell < static_cast<int>(m_columnAlignments.size()) ?
          m_columnAlignments[m_currentCell] :
          ColumnAlignment::NONE;

  std::string text = cellText(node);
  int padding = colWidth - static_cast<int>(text.size());
  int leftPad = 1, rightPad = 1;
  switch (alignment) {
    case ColumnAlignment::RIGHT: leftPad += padding; break;
    case ColumnAlignment::CENTER:
      leftPad += padding / 2;
      rightPad += padding - padding / 2;
      break;
    case ColumnAlignment::LEFT:
    case ColumnAlignment::NONE: rightPad += padding; break;
  }
  int colStart = 1;
  for (int i = 0; i < m_currentCell; i++) {
    colStart += m_columnWidths[i] + 3; // +2 padding +1 border
  }
  int pair = m_inTableHeader ? PAIR_TABLE_HEADER : PAIR_TABLE_BODY;
  wattron(m_window, COLOR_PAIR(pair));
  mvwprintw(
      m_window,
      m_currentRow,
      colStart,
      "%*s%s%*s",
      leftPad,
      "",
      text.c_str(),
      rightPad,
      ""
  );
  wattroff(m_window, COLOR_PAIR(pair));
  wattron(m_window, COLOR_PAIR(PAIR_TABLE_BORDERS));
  mvwaddch(
      m_window,
      m_currentRow,
      colStart + leftPad + static_cast<int>(text.size()) + rightPad,
      ACS_VLINE
  );
  wattroff(m_window, COLOR_PAIR(PAIR_TABLE_BORDERS));
  m_currentCell++;
}

void Renderer::visit(const HorizontalRuleNode &node) {
  int width = getmaxx(m_window);
  wattron(m_window, COLOR_PAIR(PAIR_HORIZONTAL_RULE));
  mvwhline(m_window, m_currentRow, COLUMN_START, ACS_HLINE, width);
  wattroff(m_window, COLOR_PAIR(PAIR_HORIZONTAL_RULE));
  m_currentRow += EMPTY_LINE;
  m_currentColumn = COLUMN_START;
}

void Renderer::visit(const TextNode &node) {
  wmove(m_window, m_currentRow, m_currentColumn);
  wprintw(m_window, "%s", node.value.c_str());
  m_currentColumn += static_cast<int>(node.value.size());
}

void Renderer::visit(const BoldNode &node) {
  wattron(m_window, COLOR_PAIR(PAIR_BOLD) | A_BOLD);
  for (const auto &child : node.children) {
    child->accept(*this);
  }
  wattroff(m_window, COLOR_PAIR(PAIR_BOLD) | A_BOLD);
}

void Renderer::visit(const ItalicNode &node) {
  wattron(m_window, COLOR_PAIR(PAIR_ITALIC) | A_ITALIC);
  for (const auto &child : node.children) {
    child->accept(*this);
  }
  wattroff(m_window, COLOR_PAIR(PAIR_ITALIC) | A_ITALIC);
}

void Renderer::visit(const ItalicBoldNode &node) {
  wattron(m_window, COLOR_PAIR(PAIR_BOLD_ITALIC) | A_ITALIC);
  wattron(m_window, A_BOLD);
  for (const auto &child : node.children) {
    child->accept(*this);
  }
  wattroff(m_window, A_BOLD);
  wattroff(m_window, COLOR_PAIR(PAIR_BOLD_ITALIC) | A_ITALIC);
}

void Renderer::visit(const InLineCodeNode &node) {
  wattron(m_window, COLOR_PAIR(PAIR_INLINE_CODE));
  wmove(m_window, m_currentRow, m_currentColumn);
  wprintw(m_window, "%s", node.value.c_str());
  wattroff(m_window, COLOR_PAIR(PAIR_INLINE_CODE));
  m_currentColumn += static_cast<int>(node.value.size());
}

// --- Private Methods ---

std::vector<Renderer::Highlight>
Renderer::highlight(const std::string &code, CodeLanguage lang) {
  struct LangInfo {
      const TSLanguage *(*fn)();
      std::string query;
  };
  static const std::unordered_map<CodeLanguage, LangInfo> LANGUAGES = {
      {CodeLanguage::PYTHON, {tree_sitter_python, TS_HIGHLIGHTS_TS_PYTHON}},
      {CodeLanguage::C, {tree_sitter_c, TS_HIGHLIGHTS_TS_C}},
      {CodeLanguage::C_SHARP, {tree_sitter_c_sharp, TS_HIGHLIGHTS_TS_C_SHARP}},
      // CPP inherits C highlights, so combine both query files
      {CodeLanguage::CPP, {tree_sitter_cpp, std::string(TS_HIGHLIGHTS_TS_C) + TS_HIGHLIGHTS_TS_CPP}},
      {CodeLanguage::CSS, {tree_sitter_css, TS_HIGHLIGHTS_TS_CSS}},
      {CodeLanguage::HTML, {tree_sitter_html, TS_HIGHLIGHTS_TS_HTML}},
      {CodeLanguage::JAVA, {tree_sitter_java, TS_HIGHLIGHTS_TS_JAVA}},
      {CodeLanguage::JAVASCRIPT,
       {tree_sitter_javascript, TS_HIGHLIGHTS_TS_JAVASCRIPT}},
      {CodeLanguage::RUBY, {tree_sitter_ruby, TS_HIGHLIGHTS_TS_RUBY}},
      {CodeLanguage::RUST, {tree_sitter_rust, TS_HIGHLIGHTS_TS_RUST}},
      {CodeLanguage::LUA, {tree_sitter_lua, TS_HIGHLIGHTS_TS_LUA}},
      {CodeLanguage::BASH, {tree_sitter_bash, TS_HIGHLIGHTS_TS_BASH}},
  };

  // Maps capture name prefixes to color pairs.
  // Dot-suffixed variants (e.g. "keyword.return") match on the first component.
  static const std::unordered_map<std::string, int> CAPTURE_COLORS = {
      {"keyword", PAIR_SYN_KEYWORD},
      {"string", PAIR_SYN_STRING},
      {"comment", PAIR_SYN_COMMENT},
      {"number", PAIR_SYN_NUMBER},
      {"float", PAIR_SYN_NUMBER},
      {"constant", PAIR_SYN_NUMBER},
      {"function", PAIR_SYN_FUNCTION},
      {"method", PAIR_SYN_FUNCTION},
      {"type", PAIR_SYN_TYPE},
      {"attribute", PAIR_SYN_TYPE},
      {"tag", PAIR_SYN_KEYWORD},
      {"operator", PAIR_SYN_OPERATOR},
      {"variable", PAIR_SYN_VARIABLE},
      {"property", PAIR_SYN_VARIABLE},
  };

  auto it = LANGUAGES.find(lang);
  if (it == LANGUAGES.end()) {
    spdlog::debug("highlight: no language entry for lang={}", static_cast<int>(lang));
    return {};
  }
  const TSLanguage *tsLang = it->second.fn();
  const std::string &scm = it->second.query;

  TSParser *parser = ts_parser_new();
  if (!ts_parser_set_language(parser, tsLang)) {
    spdlog::debug("highlight: ts_parser_set_language failed (version mismatch?)");
    ts_parser_delete(parser);
    return {};
  }
  TSTree *tree =
      ts_parser_parse_string(parser, nullptr, code.c_str(), code.size());
  if (!tree) {
    spdlog::debug("highlight: ts_parser_parse_string returned null");
    ts_parser_delete(parser);
    return {};
  }
  TSNode root = ts_tree_root_node(tree);

  uint32_t errorOffset;
  TSQueryError errorType;
  TSQuery *query =
      ts_query_new(tsLang, scm.c_str(), scm.size(), &errorOffset, &errorType);

  if (!query) {
    spdlog::debug("highlight: ts_query_new failed errorType={} errorOffset={}", static_cast<int>(errorType), errorOffset);
    ts_tree_delete(tree);
    ts_parser_delete(parser);
    return {};
  }

  std::vector<Highlight> highlights;

  TSQueryCursor *cursor = ts_query_cursor_new();
  ts_query_cursor_exec(cursor, query, root);

  TSQueryMatch match;
  while (ts_query_cursor_next_match(cursor, &match)) {
    for (uint32_t i = 0; i < match.capture_count; i++) {
      TSNode node = match.captures[i].node;
      uint32_t capIdx = match.captures[i].index;

      uint32_t nameLen;
      const char *name =
          ts_query_capture_name_for_id(query, capIdx, &nameLen);
      std::string captureName(name, nameLen);

      // Match on the first dot-separated component ("keyword.return" →
      // "keyword")
      std::string prefix = captureName.substr(0, captureName.find('.'));

      auto colorIt = CAPTURE_COLORS.find(prefix);
      if (colorIt == CAPTURE_COLORS.end()) {
        spdlog::debug("highlight: unmatched capture '{}'", captureName);
        continue;
      }

      highlights.push_back({
          ts_node_start_byte(node),
          ts_node_end_byte(node),
          colorIt->second,
      });
    }
  }

  spdlog::debug("highlight: lang={} highlights={}", static_cast<int>(lang), highlights.size());

  ts_query_cursor_delete(cursor);
  ts_query_delete(query);
  ts_tree_delete(tree);
  ts_parser_delete(parser);

  return highlights;
}

} // namespace QuickNotes::Markdown
