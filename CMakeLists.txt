cmake_minimum_required(VERSION 3.25)
project(TuiNotes)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Output binaries to build/
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)

include(FetchContent)
# FetchContent_Populate is used intentionally to fetch grammar sources without
# running their CMakeLists.txt. Suppress the deprecation warning for this pattern.
cmake_policy(SET CMP0169 OLD)

find_package(tomlplusplus REQUIRED)
find_package(spdlog REQUIRED)
find_package(GTest REQUIRED)
find_package(Curses REQUIRED)
find_library(NCURSESW_LIBRARY NAMES ncursesw REQUIRED)

# ----------- Tree-sitter -------------------------------------------------------

FetchContent_Declare(tree_sitter
  GIT_REPOSITORY   https://github.com/tree-sitter/tree-sitter
  GIT_TAG          v0.26.7
  GIT_SHALLOW      TRUE
  UPDATE_DISCONNECTED TRUE
)
FetchContent_GetProperties(tree_sitter)
if(NOT tree_sitter_POPULATED)
  FetchContent_Populate(tree_sitter)
endif()

# ----------- Sources -------------------------------------------------------------

set(MARKDOWN_SOURCES
	src/markdown/Lexer.cpp
	src/markdown/Parser.cpp
	src/markdown/Renderer.cpp
)

set(CONFIG_SOURCES
	src/config/ConfigLoader.cpp
	src/config/Colors.cpp
	src/config/Editor.cpp
)

set(APP_SOURCES
	src/app/App.cpp
	src/app/state/MainMenuState.cpp
	src/app/state/NoteListState.cpp
	src/app/state/NewNoteState.cpp
	src/app/state/DeleteNoteState.cpp
	src/app/state/RenameNoteState.cpp
)

set(UI_SOURCES
	src/ui/MainMenu.cpp
	src/ui/NoteListWidget.cpp
	src/ui/PreviewWidget.cpp
	src/ui/AddNoteWidget.cpp
	src/ui/RenameNoteWidget.cpp
	src/ui/DeleteConfirmWidget.cpp
	src/ui/DialogBox.cpp
	src/ui/StatusBar.cpp
	src/ui/NoteContainer.cpp
	src/ui/SearchBar.cpp
	src/ui/NoteCard.cpp
)

set(DB_SOURCES
	src/db/Database.cpp
	src/db/NoteRepository.cpp
)

add_library(notes_lib STATIC
	${MARKDOWN_SOURCES}
	${CONFIG_SOURCES}
	${APP_SOURCES}
	${UI_SOURCES}
	${DB_SOURCES}
)

target_include_directories(notes_lib PUBLIC
	${CMAKE_SOURCE_DIR}/src
	${CURSES_INCLUDE_DIRS}
)

target_link_libraries(notes_lib PRIVATE
	${NCURSESW_LIBRARY}
	tomlplusplus::tomlplusplus
	sqlite3
	spdlog::spdlog
)

# ----------- Tree-sitter grammars -----------------------------------------------

target_sources(notes_lib PRIVATE ${tree_sitter_SOURCE_DIR}/lib/src/lib.c)
target_include_directories(notes_lib PUBLIC  ${tree_sitter_SOURCE_DIR}/lib/include)
target_include_directories(notes_lib PRIVATE ${tree_sitter_SOURCE_DIR}/lib/src)

# Embed highlights.scm files as C++ raw string literal headers in build/generated/
file(MAKE_DIRECTORY ${CMAKE_BINARY_DIR}/generated)
target_include_directories(notes_lib PUBLIC ${CMAKE_BINARY_DIR}/generated)

# Fetches a grammar, compiles its parser, and embeds its highlights.scm.
# NAME     : identifier used for FetchContent and variable names (e.g. ts_python)
# REPO     : git repository URL
# TAG      : git tag, branch, or SHA
macro(add_ts_grammar NAME REPO TAG)
  FetchContent_Declare(${NAME}
    GIT_REPOSITORY   ${REPO}
    GIT_TAG          ${TAG}
    GIT_SHALLOW      TRUE
    UPDATE_DISCONNECTED TRUE
  )
  FetchContent_GetProperties(${NAME})
  if(NOT ${NAME}_POPULATED)
    FetchContent_Populate(${NAME})
  endif()

  target_sources(notes_lib PRIVATE ${${NAME}_SOURCE_DIR}/src/parser.c)
  if(EXISTS "${${NAME}_SOURCE_DIR}/src/scanner.c")
    target_sources(notes_lib PRIVATE ${${NAME}_SOURCE_DIR}/src/scanner.c)
  endif()
  if(EXISTS "${${NAME}_SOURCE_DIR}/src/scanner.cc")
    target_sources(notes_lib PRIVATE ${${NAME}_SOURCE_DIR}/src/scanner.cc)
  endif()
  target_include_directories(notes_lib PRIVATE ${${NAME}_SOURCE_DIR}/src)

  string(TOUPPER "${NAME}" NAME_UPPER)
  set(HIGHLIGHTS_FILE "${${NAME}_SOURCE_DIR}/queries/highlights.scm")
  if(EXISTS "${HIGHLIGHTS_FILE}")
    file(READ "${HIGHLIGHTS_FILE}" HIGHLIGHTS_CONTENT)
    file(WRITE "${CMAKE_BINARY_DIR}/generated/${NAME}_highlights.hpp"
      "#pragma once\nstatic const char* TS_HIGHLIGHTS_${NAME_UPPER} = R\"HIGHLIGHTS(\n${HIGHLIGHTS_CONTENT})HIGHLIGHTS\";\n"
    )
  else()
    file(WRITE "${CMAKE_BINARY_DIR}/generated/${NAME}_highlights.hpp"
      "#pragma once\nstatic const char* TS_HIGHLIGHTS_${NAME_UPPER} = \"\";\n"
    )
  endif()
endmacro()

add_ts_grammar(ts_python     "https://github.com/tree-sitter/tree-sitter-python"             "master")
add_ts_grammar(ts_cpp        "https://github.com/tree-sitter/tree-sitter-cpp"                "master")
add_ts_grammar(ts_c          "https://github.com/tree-sitter/tree-sitter-c"                  "master")
add_ts_grammar(ts_java       "https://github.com/tree-sitter/tree-sitter-java"               "master")
add_ts_grammar(ts_javascript "https://github.com/tree-sitter/tree-sitter-javascript"         "master")
add_ts_grammar(ts_lua        "https://github.com/tree-sitter-grammars/tree-sitter-lua"       "main")
add_ts_grammar(ts_rust       "https://github.com/tree-sitter/tree-sitter-rust"               "master")
add_ts_grammar(ts_ruby       "https://github.com/tree-sitter/tree-sitter-ruby"               "master")
add_ts_grammar(ts_c_sharp    "https://github.com/tree-sitter/tree-sitter-c-sharp"            "master")
add_ts_grammar(ts_html       "https://github.com/tree-sitter/tree-sitter-html"               "master")
add_ts_grammar(ts_bash       "https://github.com/tree-sitter/tree-sitter-bash"               "master")
add_ts_grammar(ts_css        "https://github.com/tree-sitter/tree-sitter-css"                "master")

# ------------ Main Executable -----------------------------------------------------

add_executable(${PROJECT_NAME}
	src/main.cpp
)

target_link_libraries(${PROJECT_NAME} PRIVATE notes_lib)


# ---------------------- Tests ----------------------------------------------------
enable_testing()
add_executable(LexerTests tests/lexer_tests.cpp src/markdown/Lexer.cpp)
add_executable(ParserTests tests/parser_tests.cpp src/markdown/Parser.cpp src/markdown/Lexer.cpp)
target_include_directories(LexerTests PRIVATE src)
target_include_directories(ParserTests PRIVATE src)
target_link_libraries(LexerTests GTest::gtest_main)
target_link_libraries(ParserTests GTest::gtest_main)

include(GoogleTest)
gtest_discover_tests(LexerTests)
gtest_discover_tests(ParserTests)
add_subdirectory(tests)

add_custom_target(run
	COMMAND ${CMAKE_RUNTIME_OUTPUT_DIRECTORY}/${PROJECT_NAME}
	DEPENDS ${PROJECT_NAME}
	WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}
)

add_custom_target(check
	COMMAND ${CMAKE_CTEST_COMMAND} --output-on-failure
	DEPENDS LexerTests ParserTests RepositoryTests
	WORKING_DIRECTORY ${CMAKE_BINARY_DIR}
)

# ---------------------------- install -------------------------------

install(TARGETS ${PROJECT_NAME} DESTINATION bin)
