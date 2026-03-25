#pragma once

#include <string>
#include <unordered_map>

namespace QuickNotes::Config {

// default Catppuccin Mocha color palette.
struct Palette {
    std::string red = "#f38ba8";
    std::string orange = "#fab387";
    std::string yellow = "#f9e2af";
    std::string green = "#a6e3a1";
    std::string cyan = "#89dceb";
    std::string blue = "#89b4fa";
    std::string purple = "#b4befe";
    std::string pink = "#f5c2e7";
    std::string foreground = "#cdd6f4";
    std::string background = "#1e1e2e";
    std::string overlay = "#6c7086";
    std::string surface = "#313244";
    std::string muted = "#a6adc8";
    std::string crust = "#11111b";
};

/// @brief Color settings for every markdown and UI element.
///
/// Each field holds a hex color string (e.g. "#CBA6F7"). Default values are
/// the Catppuccin Mocha palette. Fields are grouped by the element they style:
/// headings, emphasis, code, block elements, lists, tables, and base text.
///
/// Loaded from the TOML config file by ConfigLoader; falls back to these
/// defaults if the file is absent or a key is missing.
///
/// @see Config
/// @see ConfigLoader
struct ColorConfig {
    Palette palette;

    // headings
    std::string heading1fg = palette.red;
    std::string heading2fg = palette.orange;
    std::string heading3fg = palette.yellow;
    std::string heading4fg = palette.green;
    std::string heading5fg = palette.cyan;
    std::string heading6fg = palette.blue;
    std::string headingBackground = palette.surface;

    // emphasis
    std::string boldfg = palette.blue;
    std::string italicfg = palette.cyan;
    std::string boldItalicfg = palette.pink;

    // code
    std::string inLineCodefg = palette.muted;
    std::string inLineCodebg = palette.crust;
    std::string codeBlockfg = palette.foreground;
    std::string codeBlockbg = palette.crust;

    // block elements
    std::string horizontalRulefg = palette.overlay;
    std::string blockQuoteLeftBorderfg = palette.muted;

    // lists
    std::string listBulletsfg = palette.orange;
    std::string listNumberfg = palette.orange;

    // tables
    std::string tableBorders = palette.orange;
    std::string tableHeaderfg = palette.purple;
    std::string tableBodyfg = palette.foreground;

    // base
    std::string textForeground = palette.foreground;
    std::string textBackground = palette.background;

    // tags
    std::string tagfg = palette.green;
    std::string tagbg = palette.surface;

    // cards
    std::string cardFg = palette.muted;
    std::string cardBg = palette.surface;
    std::string cardSelectedBg = palette.pink;

    // visual selection
    std::string cardVisualfg = palette.crust;
    std::string cardVisualbg = palette.orange;

    // syntax highlighting
    std::string synKeywordFg  = palette.purple;
    std::string synStringFg   = palette.green;
    std::string synCommentFg  = palette.overlay;
    std::string synNumberFg   = palette.orange;
    std::string synFunctionFg = palette.blue;
    std::string synTypeFg     = palette.yellow;
    std::string synOperatorFg = palette.cyan;
    std::string synVariableFg = palette.foreground;
};

/// @brief Semantic actions that can be bound to keys in KeyBindsConfig.
///
/// States map raw ncurses key codes to Action values via
/// KeyBindsConfig::bindings so that all key-handling logic operates on named
/// actions rather than hard-coded key codes. This makes the keybinds fully
/// remappable.
///
/// @see KeyBindsConfig
enum class Action {
  // navigation
  MOVE_UP,
  MOVE_DOWN,
  MOVE_LEFT,
  MOVE_RIGHT,
  SELECT,
  ESCAPE,

  // viewing note
  VIEW_EDIT,

  // main menu
  MAIN_MENU_NOTES,
  MAIN_MENU_SETTINGS,
  MAIN_MENU_QUIT,

  // notes
  NEW_NOTE,
  DELETE_NOTE,
  OPEN_NOTE,
  RENAME_NOTE,
  PIN_NOTE,
  TAG_NOTE,
  VISUAL_MODE,

  // app
  QUIT,
  SAVE,
  SEARCH,
  YES,
  NO,
  BACKSPACE,
};

/// @brief Maps each semantic Action to its ncurses key code.
///
/// Default bindings follow a Vim-style layout (hjkl navigation, q to quit,
/// etc.). ConfigLoader overwrites individual entries when the user's TOML
/// config specifies custom bindings.
///
/// @see Action
struct KeyBindsConfig {
    std::unordered_map<Action, int> bindings = {
        {Action::MOVE_UP, 'k'},
        {Action::MOVE_DOWN, 'j'},
        {Action::MOVE_RIGHT, 'l'},
        {Action::MOVE_LEFT, 'h'},
        {Action::VIEW_EDIT, 'e'},
        {Action::MAIN_MENU_NOTES, 'n'},
        {Action::MAIN_MENU_SETTINGS, 's'},
        {Action::MAIN_MENU_QUIT, 'q'},
        {Action::NEW_NOTE, 'a'},
        {Action::DELETE_NOTE, 'd'},
        {Action::SELECT, '\n'},
        {Action::RENAME_NOTE, 'r'},
        {Action::PIN_NOTE, 'p'},
        {Action::TAG_NOTE, 't'},
        {Action::VISUAL_MODE, 'v'},
        {Action::QUIT, 'q'},
        {Action::SAVE, 's'},
        {Action::SEARCH, '/'},
        {Action::ESCAPE, 27},
        {Action::YES, 'y'},
        {Action::NO, 'n'},
        {Action::BACKSPACE, 127},
    };
};

/// @brief Top-level configuration object passed throughout the application.
///
/// Aggregates ColorConfig and KeyBindsConfig. Constructed by
/// ConfigLoader::load() and shared as a std::shared_ptr<const Config> so that
/// all components see the same immutable snapshot for the lifetime of the
/// application.
///
/// @see ColorConfig
/// @see KeyBindsConfig
/// @see ConfigLoader
struct Config {
    ColorConfig colors;
    KeyBindsConfig keyBinds;
};

} // namespace QuickNotes::Config
