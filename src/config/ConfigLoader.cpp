#include "ConfigLoader.hpp"
#include "Themes.hpp"
#include "config/Config.hpp"
#include <cstdlib>
#include <filesystem>
#include <iostream>
#include <toml++/toml.hpp>

namespace QuickNotes::Config {

// Maps palette field names to pointers-to-member for name resolution.
static const std::unordered_map<std::string, std::string Palette::*> PALETTE_FIELDS = {
    {"red",        &Palette::red},
    {"orange",     &Palette::orange},
    {"yellow",     &Palette::yellow},
    {"green",      &Palette::green},
    {"cyan",       &Palette::cyan},
    {"blue",       &Palette::blue},
    {"purple",     &Palette::purple},
    {"pink",       &Palette::pink},
    {"foreground", &Palette::foreground},
    {"background", &Palette::background},
    {"overlay",    &Palette::overlay},
    {"surface",    &Palette::surface},
    {"muted",      &Palette::muted},
    {"crust",      &Palette::crust},
};

// Maps keybind action name strings to Action enum values.
static const std::unordered_map<std::string, Action> ACTION_NAMES = {
    {"move_up",            Action::MOVE_UP},
    {"move_down",          Action::MOVE_DOWN},
    {"move_left",          Action::MOVE_LEFT},
    {"move_right",         Action::MOVE_RIGHT},
    {"select",             Action::SELECT},
    {"escape",             Action::ESCAPE},
    {"view_edit",          Action::VIEW_EDIT},
    {"main_menu_notes",    Action::MAIN_MENU_NOTES},
    {"main_menu_settings", Action::MAIN_MENU_SETTINGS},
    {"main_menu_quit",     Action::MAIN_MENU_QUIT},
    {"new_note",           Action::NEW_NOTE},
    {"delete_note",        Action::DELETE_NOTE},
    {"open_note",          Action::OPEN_NOTE},
    {"rename_note",        Action::RENAME_NOTE},
    {"pin_note",           Action::PIN_NOTE},
    {"tag_note",           Action::TAG_NOTE},
    {"visual_mode",        Action::VISUAL_MODE},
    {"quit",               Action::QUIT},
    {"save",               Action::SAVE},
    {"search",             Action::SEARCH},
    {"yes",                Action::YES},
    {"no",                 Action::NO},
    {"backspace",          Action::BACKSPACE},
};

Config ConfigLoader::load() {
  auto path = configPath();
  if (!std::filesystem::exists(path)) {
    return defaults();
  }
  try {
    return parse(path);
  } catch (const toml::parse_error &e) {
    std::cerr << "Config parse error: " << e.description() << "\n";
    std::cerr << "Falling back to defaults. \n";
    return defaults();
  }
}

std::filesystem::path ConfigLoader::configPath() {
  const char *xdg = std::getenv("XDG_CONFIG_HOME");
  std::filesystem::path configDir =
      xdg ? std::filesystem::path(xdg) :
            std::filesystem::path(std::getenv("HOME")) / ".config";
  return configDir / "QuickNotes" / "config.toml";
}

Config ConfigLoader::defaults() { return Config{}; }

Config ConfigLoader::parse(const std::filesystem::path &path) {
  Config config;
  toml::table table = toml::parse_file(path.string());

  // 1. Apply bundled theme palette if specified
  if (auto name = table["theme"].value<std::string>()) {
    if (const Palette *p = Themes::get(*name)) {
      config.colors.palette = *p;
    } else {
      std::cerr << "Unknown theme: " << *name << ", ignoring.\n";
    }
  }

  // 2. Apply [palette] overrides on top of the active palette
  if (auto userPalette = table["palette"].as_table()) {
    for (const auto &[key, val] : *userPalette) {
      if (auto hex = val.value<std::string>()) {
        auto it = PALETTE_FIELDS.find(std::string(key));
        if (it != PALETTE_FIELDS.end()) {
          config.colors.palette.*(it->second) = *hex;
        }
      }
    }
  }

  // 3. Resolve a [colors] value: palette name → hex, or pass raw hex through
  auto resolve = [&](const std::string &val) -> std::string {
    auto it = PALETTE_FIELDS.find(val);
    if (it != PALETTE_FIELDS.end()) return config.colors.palette.*(it->second);
    return val;
  };

  // 4. Apply [colors] semantic overrides
  if (auto colors = table["colors"].as_table()) {
    auto get = [&](const std::string &key, std::string &field) {
      if (auto val = (*colors)[key].value<std::string>()) {
        field = resolve(*val);
      }
    };
    get("heading1",              config.colors.heading1fg);
    get("heading2",              config.colors.heading2fg);
    get("heading3",              config.colors.heading3fg);
    get("heading4",              config.colors.heading4fg);
    get("heading5",              config.colors.heading5fg);
    get("heading6",              config.colors.heading6fg);
    get("heading_bg",            config.colors.headingBackground);
    get("bold_fg",               config.colors.boldfg);
    get("italic_fg",             config.colors.italicfg);
    get("bold_italic_fg",        config.colors.boldItalicfg);
    get("in_line_code_fg",       config.colors.inLineCodefg);
    get("in_line_code_bg",       config.colors.inLineCodebg);
    get("code_block_fg",         config.colors.codeBlockfg);
    get("code_block_bg",         config.colors.codeBlockbg);
    get("horizontal_rule_fg",    config.colors.horizontalRulefg);
    get("block_quote_border_fg", config.colors.blockQuoteLeftBorderfg);
    get("list_bullet_fg",        config.colors.listBulletsfg);
    get("list_number_fg",        config.colors.listNumberfg);
    get("table_border_fg",       config.colors.tableBorders);
    get("table_header_fg",       config.colors.tableHeaderfg);
    get("table_body_fg",         config.colors.tableBodyfg);
    get("foreground",            config.colors.textForeground);
    get("background",            config.colors.textBackground);
    get("tag_fg",                config.colors.tagfg);
    get("tag_bg",                config.colors.tagbg);
    get("card_fg",               config.colors.cardFg);
    get("card_bg",               config.colors.cardBg);
    get("card_selected_bg",      config.colors.cardSelectedBg);
    get("card_visual_fg",        config.colors.cardVisualfg);
    get("card_visual_bg",        config.colors.cardVisualbg);
    get("syn_keyword_fg",        config.colors.synKeywordFg);
    get("syn_string_fg",         config.colors.synStringFg);
    get("syn_comment_fg",        config.colors.synCommentFg);
    get("syn_number_fg",         config.colors.synNumberFg);
    get("syn_function_fg",       config.colors.synFunctionFg);
    get("syn_type_fg",           config.colors.synTypeFg);
    get("syn_operator_fg",       config.colors.synOperatorFg);
    get("syn_variable_fg",       config.colors.synVariableFg);
  }

  // 5. Apply [keybinds] overrides (single character keys only)
  if (auto keybinds = table["keybinds"].as_table()) {
    for (const auto &[key, val] : *keybinds) {
      if (auto str = val.value<std::string>()) {
        auto actionIt = ACTION_NAMES.find(std::string(key));
        if (actionIt == ACTION_NAMES.end()) continue;
        if (str->size() == 1) {
          config.keyBinds.bindings[actionIt->second] = static_cast<int>((*str)[0]);
        }
      }
    }
  }

  return config;
}

} // namespace QuickNotes::Config
