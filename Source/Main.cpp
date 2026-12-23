/**
 * @file Main.cpp
 * @brief The command line of ggwp: it registers the commands and runs the one that the user selects.
 *
 * A command that fails stops where it finds the fault. ConsoleApplication catches
 * that stop, prints the text and returns the exit code. Thus no command returns a
 * status, and the exit code has one source.
 */

#include <jam.h>
#include "generated/Generated.h"
#include "Build.h"
#include "Extract.h"
#include "Init.h"
#ifdef _WIN32
#include <io.h>
#include <windows.h>
#else
#include <unistd.h>
#endif

/** @brief Prints the banner above the guide. Only a request for help prints it, so the output of a command stays free of it. */
static void printBanner()
{
    for (const auto& [name, text] : map::banner)
        printf ("%s\n", text.c_str());
}

/**
 * @brief Copies a frame of the binary to stdout.
 *
 * The build already made each frame into terminal bytes. Thus ggwp needs no
 * markdown renderer and no terminal module at run time. A missing frame is a
 * fault of the build and not of the user.
 *
 * @param resourceName  The name of the frame in the binary data.
 */
static void writeFrame (const jam::String& resourceName)
{
    const auto [data, size] { BinaryData::fetcher (resourceName.c_str()) };
    EXPECT (data != nullptr);
    fwrite (data, sizeof (char), static_cast<size_t> (size), stdout);
}

/** @brief Prints the guide. It is also the answer to a call with no argument, because such a user does not know the options yet. */
static void printBannerAndHelp()
{
    static const auto newlineText { jam::String::charToString (Chars::newline) };

    printBanner();
    printf ("%s", newlineText.c_str());
    writeFrame (files::ggwpHelp.toString());
}

/**
 * @brief Answers if a person looks at the output, so that a script or a pipe gets no control bytes.
 *
 * @return @c true when stdout is a terminal.
 */
static bool isTerminalOutput() noexcept
{
#ifdef _WIN32
    return _isatty (_fileno (stdout)) != 0;
#else
    return isatty (fileno (stdout)) != 0;
#endif
}

/**
 * @brief Prepares the terminal, then runs the command.
 *
 * The Windows console needs the UTF-8 code page for the banner and the guide.
 *
 * The erase frame goes out before the command starts. The flush keeps it first,
 * because a failure text goes to stderr, which has no buffer.
 *
 * @param argc  The number of arguments.
 * @param argv  The arguments.
 * @return The exit code of the command.
 */
int main (int argc, char* argv[])
{
#ifdef _WIN32
    SetConsoleOutputCP (CP_UTF8);
#endif

    if (isTerminalOutput())
    {
        writeFrame (files::screenErase.toString());
        fflush (stdout);
    }

    jam::ConsoleApplication app;

    static const jam::String helpOption { "--help|-h" };
    static const jam::String versionOption { "--version|-v" };
    app.addDefaultCommand ({ helpOption, helpOption, text::Commands::helpShortDescription, text::Commands::helpLongDescription,
                             [] (const jam::ArgumentList&) { printBannerAndHelp(); } });
    app.addVersionCommand (versionOption,
                          jam::String { ProjectInfo::projectName } + " version " + ProjectInfo::versionString);

    app.addCommand ({ getBuildOption(), text::Commands::buildArgumentDescription, text::Commands::buildShortDescription,
                      text::Commands::buildLongDescription, runBuildCommand });
    app.addCommand ({ getExtractOption(), text::Commands::extractArgumentDescription, text::Commands::extractShortDescription,
                      text::Commands::extractLongDescription, runExtractCommand });
    app.addCommand ({ getInitOption(), text::Commands::initArgumentDescription, text::Commands::initShortDescription,
                      text::Commands::initLongDescription, runInitCommand });

    return app.findAndRunCommand (argc, argv);
}
