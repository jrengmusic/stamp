#include "Help.h"
#include <Files.h>

void printHelp (std::string_view helpText)
{
    jam::TerminalPage page { { BinaryData::fetcher }, jam::Strings { files::styleSheet } };
    page.setDocument (std::move (*jam::MarkdownDocument::parse (helpText, jam::String { files::help })));

    jam::MemoryOutputStream frame;
    page.writeToStream (frame);

    fwrite (frame.getData(), sizeof (char), frame.getDataSize(), stdout);
}
