/**
 * @file HelpFrames.cpp
 * @brief The build program that makes the guide of ggwp into terminal bytes.
 *
 * It runs one time in the build, and ggwp embeds its output. Thus the markdown,
 * style and terminal modules are in this program and not in ggwp, which keeps ggwp
 * small and lets it start fast.
 */

#include <jam.h>

/**
 * @brief Renders one markdown document to its frame file.
 *
 * @param frameFile     The file that the build embeds.
 * @param documentName  The name of the markdown document in the binary data.
 * @return @c true when the file is on disk.
 */
static bool writeHelpFrame (const jam::File& frameFile, const jam::String& documentName)
{
    jam::TerminalPage page { { BinaryData::fetcher }, jam::Strings { files::styleSheet } };
    auto document { jam::MarkdownDocument::parse (BinaryData::getString (documentName), documentName) };
    EXPECT (document != nullptr);
    page.setDocument (std::move (*document));
    jam::MemoryOutputStream frame {};
    page.writeToStream (frame);
    return frameFile.replaceWithText (frame.getView()).wasOk();
}

/**
 * @brief Writes the bytes that clear the screen.
 *
 * They are a separate frame, because ggwp sends them only to a terminal, and the
 * guide can also go to a file.
 *
 * @param frameFile  The file that the build embeds.
 * @return @c true when the file is on disk.
 */
static bool writeEraseFrame (const jam::File& frameFile)
{
    jam::MemoryOutputStream frame {};
    jam::TerminalEncoder::writeEraseScreen (frame);
    return frameFile.replaceWithText (frame.getView()).wasOk();
}

/** @brief The program that the build runs. It opens no window and ends when the files are on disk. */
class Application : public jam::ApplicationBase
{
public:
    Application() = default;

    const jam::String getApplicationName() override
    {
        return jam::String { ProjectInfo::projectName };
    }

    const jam::String getApplicationVersion() override
    {
        return jam::String { ProjectInfo::versionString };
    }

    /**
     * @brief Writes all frames, then ends the program.
     *
     * The arguments are the output folder, the name of the erase frame, then each
     * markdown document. One failure does not stop the other documents, so one
     * build shows all faults. The exit code then stops the build, because ggwp
     * must not embed an old frame.
     */
    void initialise (const jam::String&) override
    {
        static constexpr int folderIndex { 0 };
        static constexpr int eraseFileIndex { 1 };
        static constexpr int firstDocumentIndex { 2 };
        static constexpr std::string_view frameExtension { ".frame" };

        const auto arguments (getCommandLineParameterArray());
        EXPECT (arguments.size() > firstDocumentIndex);

        const jam::File folder { arguments.at (folderIndex) };
        const jam::File eraseFile { folder.getChildFile (arguments.at (eraseFileIndex)) };
        bool isWritten { writeEraseFrame (eraseFile) };

        for (int index { firstDocumentIndex }; index < arguments.size(); ++index)
        {
            const auto& documentName { arguments.at (index) };
            const auto frameFile { folder.getChildFile (documentName).withFileExtension (frameExtension) };
            isWritten = writeHelpFrame (frameFile, documentName) and isWritten;
        }

        setApplicationReturnValue (isWritten ? EXIT_SUCCESS : EXIT_FAILURE);
        quit();
    }

    void shutdown() override
    {
    }

private:
    JAM_DECLARE_NON_COPYABLE (Application)
};

START_JAM_APPLICATION (Application)
