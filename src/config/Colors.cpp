#include "config/Colors.hpp"
#include <string>

namespace QuickNotes::Config::Colors {

NCursesRGB hexToRGB(const std::string &hex) {
  constexpr int SCALE_UP_FACTOR = 1000;
  constexpr int SCALE_DOWN_FACTOR = 255;
  constexpr int BASE = 16;
  constexpr int R_POS = 0;
  constexpr int G_POS = 2;
  constexpr int B_POS = 4;
  constexpr int SUBSTRING_LENGTH = 2;
  std::string h = hex[0] == '#' ? hex.substr(1) : hex;
  int r = std::stoi(h.substr(R_POS, SUBSTRING_LENGTH), nullptr, BASE);
  int g = std::stoi(h.substr(G_POS, SUBSTRING_LENGTH), nullptr, BASE);
  int b = std::stoi(h.substr(B_POS, SUBSTRING_LENGTH), nullptr, BASE);
  return {
      (r * SCALE_UP_FACTOR) / SCALE_DOWN_FACTOR,
      (g * SCALE_UP_FACTOR) / SCALE_DOWN_FACTOR,
      (b * SCALE_UP_FACTOR) / SCALE_DOWN_FACTOR
  };
}

void initColorPairs(const Config &config) {
  auto defineColor = [&](int colorID, const std::string &hex) {
    auto [r, g, b] = hexToRGB(hex);
    init_color(colorID, r, g, b);
  };
  defineColor(COLOR_HEADING_1, config.colors.heading1fg);
  defineColor(COLOR_HEADING_2, config.colors.heading2fg);
  defineColor(COLOR_HEADING_3, config.colors.heading3fg);
  defineColor(COLOR_HEADING_4, config.colors.heading4fg);
  defineColor(COLOR_HEADING_5, config.colors.heading5fg);
  defineColor(COLOR_HEADING_6, config.colors.heading6fg);
  defineColor(COLOR_HEADING_BG, config.colors.headingBackground);
  defineColor(COLOR_BOLD_FG, config.colors.boldfg);
  defineColor(COLOR_ITALIC_FG, config.colors.italicfg);
  defineColor(COLOR_BOLD_ITALIC_FG, config.colors.boldItalicfg);
  defineColor(COLOR_INLINE_CODE_FG, config.colors.inLineCodefg);
  defineColor(COLOR_INLINE_CODE_BG, config.colors.inLineCodebg);
  defineColor(COLOR_CODE_BLOCK_FG, config.colors.codeBlockfg);
  defineColor(COLOR_CODE_BLOCK_BG, config.colors.codeBlockbg);
  defineColor(COLOR_HORIZONTAL_RULE_FG, config.colors.horizontalRulefg);
  defineColor(
      COLOR_BLOCK_QUOTE_LEFT_BORDER_FG, config.colors.blockQuoteLeftBorderfg
  );
  defineColor(COLOR_LIST_BULLETS_FG, config.colors.listBulletsfg);
  defineColor(COLOR_LIST_NUMBERS_FG, config.colors.listNumberfg);
  defineColor(COLOR_TABLE_BORDERS_FG, config.colors.tableBorders);
  defineColor(COLOR_TABLE_HEADER_FG, config.colors.tableHeaderfg);
  defineColor(COLOR_TABLE_BODY_FG, config.colors.tableBodyfg);
  defineColor(COLOR_TEXT_FG, config.colors.textForeground);
  defineColor(COLOR_TEXT_BG, config.colors.textBackground);
  defineColor(COLOR_CARD_FG, config.colors.cardFg);
  defineColor(COLOR_CARD_BG, config.colors.cardBg);
  defineColor(COLOR_CARD_SELECTED_FG, config.colors.textBackground);
  defineColor(COLOR_CARD_SELECTED_BG, config.colors.cardSelectedBg);
  defineColor(COLOR_TAG_FG, config.colors.tagfg);
  defineColor(COLOR_TAG_BG, config.colors.tagbg);
  defineColor(COLOR_CARD_VISUAL_FG, config.colors.cardVisualfg);
  defineColor(COLOR_CARD_VISUAL_BG, config.colors.cardVisualbg);
  defineColor(COLOR_SYN_KEYWORD_FG,  config.colors.synKeywordFg);
  defineColor(COLOR_SYN_STRING_FG,   config.colors.synStringFg);
  defineColor(COLOR_SYN_COMMENT_FG,  config.colors.synCommentFg);
  defineColor(COLOR_SYN_NUMBER_FG,   config.colors.synNumberFg);
  defineColor(COLOR_SYN_FUNCTION_FG, config.colors.synFunctionFg);
  defineColor(COLOR_SYN_TYPE_FG,     config.colors.synTypeFg);
  defineColor(COLOR_SYN_OPERATOR_FG, config.colors.synOperatorFg);
  defineColor(COLOR_SYN_VARIABLE_FG, config.colors.synVariableFg);

  init_pair(PAIR_HEADING_1, COLOR_HEADING_1, COLOR_HEADING_BG);
  init_pair(PAIR_HEADING_2, COLOR_HEADING_2, COLOR_HEADING_BG);
  init_pair(PAIR_HEADING_3, COLOR_HEADING_3, COLOR_HEADING_BG);
  init_pair(PAIR_HEADING_4, COLOR_HEADING_4, COLOR_HEADING_BG);
  init_pair(PAIR_HEADING_5, COLOR_HEADING_5, COLOR_HEADING_BG);
  init_pair(PAIR_HEADING_6, COLOR_HEADING_6, COLOR_HEADING_BG);
  init_pair(PAIR_BOLD, COLOR_BOLD_FG, COLOR_TEXT_BG);
  init_pair(PAIR_ITALIC, COLOR_ITALIC_FG, COLOR_TEXT_BG);
  init_pair(PAIR_BOLD_ITALIC, COLOR_BOLD_ITALIC_FG, COLOR_TEXT_BG);
  init_pair(PAIR_INLINE_CODE, COLOR_INLINE_CODE_FG, COLOR_INLINE_CODE_BG);
  init_pair(PAIR_CODE_BLOCK, COLOR_CODE_BLOCK_FG, COLOR_CODE_BLOCK_BG);
  init_pair(
      PAIR_BLOCK_QUOTE_LEFT_BORDER,
      COLOR_BLOCK_QUOTE_LEFT_BORDER_FG,
      COLOR_TEXT_BG
  );
  init_pair(PAIR_HORIZONTAL_RULE, COLOR_HORIZONTAL_RULE_FG, COLOR_TEXT_BG);
  init_pair(PAIR_LIST_BULLETS, COLOR_LIST_BULLETS_FG, COLOR_TEXT_BG);
  init_pair(PAIR_LIST_NUMBERS, COLOR_LIST_NUMBERS_FG, COLOR_TEXT_BG);
  init_pair(PAIR_TABLE_BORDERS, COLOR_TABLE_BORDERS_FG, COLOR_TEXT_BG);
  init_pair(PAIR_TABLE_HEADER, COLOR_TABLE_HEADER_FG, COLOR_TEXT_BG);
  init_pair(PAIR_TABLE_BODY, COLOR_TABLE_BODY_FG, COLOR_TEXT_BG);
  init_pair(PAIR_TEXT, COLOR_TEXT_FG, COLOR_TEXT_BG);
  init_pair(PAIR_CARD, COLOR_CARD_FG, COLOR_CARD_BG);
  init_pair(PAIR_CARD_SELECTED, COLOR_CARD_SELECTED_FG, COLOR_CARD_SELECTED_BG);
  init_pair(PAIR_TAG, COLOR_TAG_FG, COLOR_TAG_BG);
  init_pair(PAIR_CARD_VISUAL, COLOR_CARD_VISUAL_FG, COLOR_CARD_VISUAL_BG);
  init_pair(PAIR_VISUAL_ACCENT, COLOR_CARD_VISUAL_BG, COLOR_TEXT_BG); // orange fg on default bg
  init_pair(PAIR_SYN_KEYWORD,  COLOR_SYN_KEYWORD_FG,  COLOR_CODE_BLOCK_BG);
  init_pair(PAIR_SYN_STRING,   COLOR_SYN_STRING_FG,   COLOR_CODE_BLOCK_BG);
  init_pair(PAIR_SYN_COMMENT,  COLOR_SYN_COMMENT_FG,  COLOR_CODE_BLOCK_BG);
  init_pair(PAIR_SYN_NUMBER,   COLOR_SYN_NUMBER_FG,   COLOR_CODE_BLOCK_BG);
  init_pair(PAIR_SYN_FUNCTION, COLOR_SYN_FUNCTION_FG, COLOR_CODE_BLOCK_BG);
  init_pair(PAIR_SYN_TYPE,     COLOR_SYN_TYPE_FG,     COLOR_CODE_BLOCK_BG);
  init_pair(PAIR_SYN_OPERATOR, COLOR_SYN_OPERATOR_FG, COLOR_CODE_BLOCK_BG);
  init_pair(PAIR_SYN_VARIABLE, COLOR_SYN_VARIABLE_FG, COLOR_CODE_BLOCK_BG);
}
} // namespace QuickNotes::Config::Colors
