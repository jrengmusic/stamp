#include "Help.h"

void printHelp (std::string_view helpText)
{
    jam::SharedInstance<jam::SharedDocuments> documents { std::in_place };
    jam::Typeface typeface;

    juce::MemoryOutputStream frame;
    jam::TerminalBuffer buffer;
    const jam::GlyphArrangement glyphArrangement;
    jam::StyleSheet styleSheet { { BinaryData::fetcher }, jam::Strings { files::styleSheet } };
    jam::Desktop::getInstance().setDefaultStyle (&styleSheet);
    jam::StyleMarkdown::registerStyle (styleSheet);
    styleSheet.setAppearance (Id::light.toStringView());

    const auto columnWidth { jam::StyleMarkdown { styleSheet }.getColumnWidth() };

    {
        jam::TextEditor component;
        component.setBounds (0, 0, columnWidth, 0);
        component.setDocument (std::move (*jam::MarkdownDocument::parse (helpText, jam::String { files::help })));

        const auto rows { component.getViewedComponent()->getHeight() };

        buffer.prepare (columnWidth, rows, rows);

        jam::TerminalGraphicsContext context { buffer, styleSheet.getAppearanceColours() };
        jam::Graphics g { context };
        component.getViewedComponent()->paintEntireComponent (g, false);
    }

    buffer.process();
    buffer.writeToStream (frame, styleSheet.getAppearanceColours());
    jam::Desktop::getInstance().setDefaultStyle (nullptr);

    fwrite (frame.getData(), sizeof (char), frame.getDataSize(), stdout);
}
