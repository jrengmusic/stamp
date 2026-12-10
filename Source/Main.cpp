#include <JuceHeader.h>
#include <Files.h>
#include <Page.h>
#include "Manual.h"
#include "Help.h"

static void printUsage()
{
    printHelp (BinaryData::getString (files::help));
}

static std::unique_ptr<jam::TextEditor> getComponent (jam::MarkdownDocument&& markdown, juce::Rectangle<float> content)
{
    auto component { std::make_unique<jam::TextEditor>() };

    component->setScrollBarsShown (false, false);
    component->setSize (static_cast<int> (content.getWidth()), static_cast<int> (content.getHeight()));
    component->setDocument (std::move (markdown));

    return component;
}

static std::unique_ptr<jam::TextEditor> getComponent (std::string_view text, const juce::File& inputFile, juce::Rectangle<float> content)
{
    return getComponent (std::move (*jam::MarkdownDocument::parse (text, jam::String { inputFile.getFullPathName() })), content);
}

static juce::Rectangle<float> getPageArea (const juce::ValueTree& pageStyle)
{
    const auto page { map::Page::getInstance()->get (jam::String { pageStyle.getProperty (Id::size.toJuceIdentifier()).toString() }.toLowerCase()) };

    return { static_cast<float> (map::pageWidths[page]), static_cast<float> (map::pageHeights[page]) };
}

static jam::Array<juce::Range<int>> getSectionPages (const jam::TextEditor& component, float contentHeight)
{
    return component.getPageRows (contentHeight, { 0, component.getNumRows() });
}

static jam::Array<juce::Range<int>> getBodyPages (const jam::TextEditor& body,
                                                  const jam::Array<juce::Range<int>>& chapters,
                                                  const jam::Array<const jam::Document::Element*>& headings,
                                                  float contentHeight,
                                                  const jam::Identifier& pageType)
{
    jam::Array<juce::Range<int>> pages;

    for (const auto& chapter : chapters)
    {
        jam::Identifier name { Id::none };

        for (const auto* heading : headings)
            if (body.getRowNumber (*heading) == chapter.getStart())
                for (const auto& item : *heading->get<jam::Document::Identifiers> (Id::classes))
                    if (map::PageType::getInstance()->contains (jam::Strings::getView (item.toString())))
                        name = item;

        if (name == pageType)
            for (const auto& rows : body.getPageRows (contentHeight, chapter))
                pages.add (rows);
    }

    return pages;
}

static jam::HashMap<int, int> getRowPages (const jam::Array<juce::Range<int>>& pages, int pageNumber)
{
    jam::HashMap<int, int> rowPages;

    for (const auto& rows : pages)
    {
        for (int row { rows.getStart() }; row < rows.getEnd(); ++row)
            rowPages.set (row, pageNumber);

        ++pageNumber;
    }

    return rowPages;
}

static jam::HashMap<const jam::Document::Element*, int> getPageNumbers (const jam::TextEditor& body,
                                                                        const jam::Array<const jam::Document::Element*>& headings,
                                                                        const jam::HashMap<int, int>& rowPages)
{
    jam::HashMap<const jam::Document::Element*, int> pageNumbers;

    for (const auto* heading : headings)
    {
        const auto row { body.getRowNumber (*heading) };

        if (rowPages.contains (row))
            pageNumbers.set (heading, rowPages.at (row));
    }

    return pageNumbers;
}

static std::unique_ptr<jam::TextEditor> getContents (const jam::Properties<jam::PropertyValue>& properties,
                                                     const jam::Array<const jam::Document::Element*>& headings,
                                                     const jam::TextEditor& body,
                                                     const jam::Array<juce::Range<int>>& bodyPages,
                                                     int pageIndex,
                                                     const juce::File& inputFile,
                                                     juce::Rectangle<float> content)
{
    const auto component { getComponent (manual::getContentsText (properties, headings, getPageNumbers (body, headings, getRowPages (bodyPages, pageIndex + 1))), inputFile, content) };
    const auto pages (getSectionPages (*component, content.getHeight()));
    auto contents { getComponent (manual::getContentsText (properties, headings, getPageNumbers (body, headings, getRowPages (bodyPages, pageIndex + pages.size() + 1))), inputFile, content) };

    assert (getSectionPages (*contents, content.getHeight()).size() == pages.size() and "getContents: the contents keep the section page count of the first pass");

    return contents;
}

static const jam::Identifier& getPageSheet()
{
    static const jam::Identifier pageSheet { jam::Identifier::toType (Id::page) };

    return pageSheet;
}

static const jam::Identifier& getElementSheet()
{
    static const jam::Identifier elementSheet { jam::Identifier::toType (Id::element) };

    return elementSheet;
}

static int addSectionPages (const jam::StyleSheet& style,
                            jam::PdfDocument& document,
                            jam::TextEditor& component,
                            const jam::Array<juce::Range<int>>& pages,
                            const jam::Identifier& pageType,
                            const jam::Properties<jam::PropertyValue>& properties,
                            const jam::Array<const jam::Document::Element*>& headings,
                            juce::Rectangle<float> page,
                            float margin,
                            int pageIndex)
{
    for (const auto& rows : pages)
    {
        const auto pageNumber { pageIndex + 1 };

        {
            jam::PdfLowLevelGraphicsContext context { document, page.getWidth(), page.getHeight() };
            jam::Graphics g { context };

            g.fillAll (component.findColour (map::ColourId::markdownBackgroundColourId));
            manual::paintMarginBoxes (style, g, style.getConfig (getPageSheet()), pageType, page, margin, pageNumber, manual::getPageStrings (properties, headings, component, style.getConfig (getElementSheet()), rows));
            g.addTransform (juce::AffineTransform::translation (margin, margin));
            component.paintPage (g, rows);
        }

        document.addDestination (jam::String { pageNumber }, pageIndex);
        ++pageIndex;
    }

    return pageIndex;
}

static void addPages (const jam::StyleSheet& style,
                      jam::PdfDocument& document,
                      jam::MarkdownDocument&& markdown,
                      const jam::Properties<jam::PropertyValue>& properties,
                      const juce::File& inputFile)
{
    const auto area { getPageArea (style.getConfig (getPageSheet())) };
    const auto margin { static_cast<float> (style.getConfig (getPageSheet()).getProperty (Id::margin.toJuceIdentifier())) };
    const auto content { area.reduced (margin) };
    const jam::Identifier backCover { map::PageType::getInstance()->get (map::PageType::backCover) };
    jam::Array<const jam::Document::Element*> headings;

    for (const auto* block : markdown)
        if (block->contains (Id::type) and *block->get<int> (Id::type) == map::BlockType::heading)
            headings.add (block);

    const auto* root { markdown.getRoot() };
    const auto body { getComponent (std::move (markdown), content) };
    const auto chapters (manual::getChapterRows (*root, *body, style.getConfig (getElementSheet())));
    const auto bodyPages (getBodyPages (*body, chapters, headings, content.getHeight(), Id::none));
    const auto cover { getComponent (manual::getCoverText (properties), inputFile, content) };
    const auto coverPages (getSectionPages (*cover, content.getHeight()));
    const auto contents { getContents (properties, headings, *body, bodyPages, coverPages.size(), inputFile, content) };
    const auto index { getComponent (manual::getIndexText (manual::getTermPages (properties, *root, *body, getRowPages (bodyPages, coverPages.size() + getSectionPages (*contents, content.getHeight()).size() + 1))), inputFile, content) };

    auto pageIndex { addSectionPages (style, document, *cover, coverPages, jam::Identifier { map::PageType::getInstance()->get (map::PageType::cover) }, properties, {}, area, margin, 0) };
    pageIndex = addSectionPages (style, document, *contents, getSectionPages (*contents, content.getHeight()), jam::Identifier { map::PageType::getInstance()->get (map::PageType::toc) }, properties, {}, area, margin, pageIndex);
    pageIndex = addSectionPages (style, document, *body, bodyPages, Id::none, properties, headings, area, margin, pageIndex);
    pageIndex = addSectionPages (style, document, *index, getSectionPages (*index, content.getHeight()), jam::Identifier { map::PageType::getInstance()->get (map::PageType::index) }, properties, {}, area, margin, pageIndex);
    addSectionPages (style, document, *body, getBodyPages (*body, chapters, headings, content.getHeight(), backCover), backCover, properties, headings, area, margin, pageIndex);
}

static bool writeDocument (const juce::File& inputFile, const juce::File& outputFile)
{
    const jam::Identifier css { Extensions::css };

    jam::CpuGraphicsEngine::getOrCreate();

    jam::SharedInstance<jam::SharedDocuments> documents { std::in_place };

    if (auto markdown { jam::MarkdownDocument::parse (jam::String { inputFile.loadFileAsString() }, jam::String { inputFile.getFullPathName() }) }; markdown != nullptr)
    {
        const auto properties (markdown->getProperties());
        juce::Array<juce::ValueTree> sheetTrees;

        sheetTrees.add (jam::Css::getOrCreate (jam::Identifier { files::pageStyleSheet })->getValueTree (jam::Identifier::toType (Id::config), Id::markdown));

        sheetTrees.add (jam::Css::getValueTree (jam::Identifier::toType (Id::config), jam::Strings { files::styleSheet }));

        if (properties.contains (css))
            sheetTrees.add (jam::Css::parse (jam::String { inputFile.getSiblingFile (properties.get<jam::String> (css, jam::String {}).toJuceString()).loadFileAsString() })->getValueTree (jam::Identifier::toType (Id::config), Id::markdown));

        jam::StyleSheet styleSheet { { BinaryData::fetcher }, jam::Css::getValueTree (jam::Identifier::toType (Id::config), sheetTrees) };
        jam::Desktop::getInstance().setDefaultStyle (&styleSheet);
        jam::StyleMarkdown::registerStyle (styleSheet);
        styleSheet.setAppearance (Id::light.toStringView());

        jam::PdfDocument document;
        addPages (styleSheet, document, std::move (*markdown), properties, inputFile);
        jam::Desktop::getInstance().setDefaultStyle (nullptr);

        return jam::PdfWriter {}.toFile (document, outputFile);
    }

    return false;
}

static bool writeDocument (const juce::ArgumentList& arguments)
{
    static constexpr int inputArgumentIndex { 0 };
    static constexpr int outputArgumentIndex { 1 };

    return writeDocument (arguments[inputArgumentIndex].resolveAsExistingFile(), arguments[outputArgumentIndex].resolveAsFile());
}

int main (int argc, char* argv[])
{
    static constexpr int argumentCount { 2 };
    juce::ScopedJuceInitialiser_GUI juceInitialiser;
    jam::SharedInstance<map::Page> pages { std::in_place };
    jam::SharedInstance<map::PageType> pageType { std::in_place };
    jam::SharedInstance<map::MarginBoxType> box { std::in_place };
    const juce::ArgumentList arguments { argc, argv };

    if (arguments.size() == argumentCount)
    {
        return juce::ConsoleApplication::invokeCatchingFailures ([&arguments]
        {
            return writeDocument (arguments) ? EXIT_SUCCESS : EXIT_FAILURE;
        });
    }

    printUsage();
    return EXIT_FAILURE;
}
