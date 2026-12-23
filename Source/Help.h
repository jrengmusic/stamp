#pragma once
#include <jam.h>

/**
 * @file Help.h
 * @brief Help page of the command line.
 */

/**
 * @brief Renders the help markdown for a terminal and writes it to standard output.
 *
 * The text renders when the program runs. Thus `HELP.md` in the binary data is the only source of the help, and the build
 * needs no second program that makes the frames.
 *
 * @param helpText  Markdown text of the help.
 */
void printHelp (std::string_view helpText);
