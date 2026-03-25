#pragma once

#include "config/Config.hpp"
#include <string>

namespace QuickNotes::Themes {

// default
inline const Config::Palette catppuccin;

inline const Config::Palette dracula{
    .red = "#ff5555",
    .orange = "#ffb86c",
    .yellow = "#f1fa8c",
    .green = "#50fa7b",
    .cyan = "#8be9fd",
    .blue = "#6272a4",
    .purple = "#bd93f9",
    .pink = "#ff79c6",
    .foreground = "#f8f8f2",
    .background = "#282a36",
    .overlay = "#6272a4",
    .surface = "#44475a",
    .muted = "#6272a4",
    .crust = "#191a21",
};

inline const Config::Palette rosePine{
    .red        = "#eb6f92",
    .orange     = "#ea9a97",
    .yellow     = "#f6c177",
    .green      = "#9ccfd8",
    .cyan       = "#9ccfd8",
    .blue       = "#31748f",
    .purple     = "#c4a7e7",
    .pink       = "#ebbcba",
    .foreground = "#e0def4",
    .background = "#191724",
    .overlay    = "#6e6a86",
    .surface    = "#26233a",
    .muted      = "#6e6a86",
    .crust      = "#111019",
};

inline const Config::Palette *get(const std::string &name) {
  if (name == "catppuccin") return &catppuccin;
  if (name == "dracula")    return &dracula;
  if (name == "rose-pine")  return &rosePine;
  return nullptr;
}

} // namespace QuickNotes::Themes
