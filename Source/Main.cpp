#include <jam.h>
#include <Files.h>
#include <Page.h>
#include <ProjectInfo.h>
#include "Manual.h"
#include "Help.h"

static jam::Document::Elements getDiagrams (jam::Document::Element& block)
{
    jam::Document::Elements diagrams;

    for (auto* child : block)
    {
        if (child->contains (Id::type) and *child->get<int> (Id::type) == map::BlockType::mermaid)
            diagrams.add (child);
        else
            for (auto* nested : getDiagrams (*child))
                diagrams.add (nested);
    }

    return diagrams;
}

static std::unique_ptr<jam::TextEditor> getComponent (jam::MarkdownDocument&& markdown, jam::Rectangle<float> content, float maxImageHeight)
{
    auto component { std::make_unique<jam::TextEditor>() };

    component->setScrollBarsShown (false, false);
    component->setSize (static_cast<int> (content.getWidth()), static_cast<int> (content.getHeight()));

    for (auto* image : jam::MarkdownDocument::getImages (*markdown.getRoot()))
        image->add<double> (Id::maxHeight, maxImageHeight);

    for (auto* diagram : getDiagrams (*markdown.getRoot()))
        diagram->add<double> (Id::maxHeight, maxImageHeight);

    component->setDocument (std::move (markdown));

    while (component->setNextBlock()) {}

    return component;
}

static std::unique_ptr<jam::TextEditor> getComponent (std::string_view text, const jam::File& inputFile, jam::Rectangle<float> content, float maxImageHeight)
{
    return getComponent (std::move (*jam::MarkdownDocument::parse (text, jam::String { inputFile.getFullPathName() })), content, maxImageHeight);
}

static std::unique_ptr<jam::TextEditor> getCover (const jam::String& text, const jam::File& inputFile, jam::Rectangle<float> content)
{
    static constexpr int firstTextRow { 1 };
    const auto component { getComponent (text, inputFile, content, content.getHeight()) };
    const auto textHeight { component->getRowTop (component->getNumRows()) - component->getRowTop (firstTextRow) };

    return getComponent (text, inputFile, content, std::floor (content.getHeight() - textHeight));
}

static jam::Rectangle<float> getPageArea (const jam::Properties& pageStyle)
{
    const auto size (jam::PropertyConvert::toString (pageStyle.getProperty (jam::Identifier::toType (Id::size))).toLowerCase());
    const auto page { map::Page::getInstance()->find (size) };

    if (not page.has_value())
        jam::ConsoleApplication::fail (jam::String { "Unknown page size: " } + size);

    return { static_cast<float> (map::pageWidths[*page]), static_cast<float> (map::pageHeights[*page]) };
}

static jam::Array<jam::Range<int>> getSectionPages (const jam::TextEditor& component, float contentHeight)
{
    return component.getPageRows (contentHeight, { 0, component.getNumRows() });
}

static jam::Array<jam::Range<int>> getBodyPages (const jam::TextEditor& body,
                                                 const jam::Array<jam::Range<int>>& chapters,
                                                 const jam::Array<const jam::Document::Element*>& headings,
                                                 float contentHeight,
                                                 const jam::Identifier& pageType)
{
    const jam::Identifier backCover { map::PageType::getInstance()->get (map::PageType::backCover) };
    jam::Array<jam::Range<int>> pages;

    for (const auto& chapter : chapters)
    {
        jam::Identifier name { Id::none };

        for (const auto* heading : headings)
            if (body.getRowNumber (*heading) == chapter.getStart() and heading->get<jam::Document::Identifiers> (Id::classes)->contains (backCover))
                name = backCover;

        if (name == pageType)
            for (const auto& rows : body.getPageRows (contentHeight, chapter))
                pages.add (rows);
    }

    return pages;
}

static jam::HashMap<int, int> getRowPages (const jam::Array<jam::Range<int>>& pages, int pageNumber)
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

static std::unique_ptr<jam::TextEditor> getContents (const jam::HashMap<jam::Identifier, jam::PropertyValue>& properties,
                                                     const jam::Array<const jam::Document::Element*>& headings,
                                                     const jam::TextEditor& body,
                                                     const jam::Array<jam::Range<int>>& bodyPages,
                                                     int pageIndex,
                                                     const jam::File& inputFile,
                                                     jam::Rectangle<float> content)
{
    const auto component { getComponent (manual::getContentsText (properties, headings, getPageNumbers (body, headings, getRowPages (bodyPages, pageIndex + 1))), inputFile, content, content.getHeight()) };
    const auto pages (getSectionPages (*component, content.getHeight()));
    auto contents { getComponent (manual::getContentsText (properties, headings, getPageNumbers (body, headings, getRowPages (bodyPages, pageIndex + pages.size() + 1))), inputFile, content, content.getHeight()) };

    EXPECT (getSectionPages (*contents, content.getHeight()).size() == pages.size());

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
                            const jam::Array<jam::Range<int>>& pages,
                            const jam::Identifier& pageType,
                            const jam::HashMap<jam::Identifier, jam::PropertyValue>& properties,
                            const jam::Array<const jam::Document::Element*>& headings,
                            jam::Rectangle<float> page,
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
            g.addTransform (jam::AffineTransform::translation (margin, margin));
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
                      const jam::HashMap<jam::Identifier, jam::PropertyValue>& properties,
                      const jam::File& inputFile,
                      jam::Rectangle<float> area)
{
    const auto margin { jam::PropertyConvert::toFloat (style.getConfig (getPageSheet()).getProperty (jam::Identifier::toType (Id::margin))) };
    const auto content { area.reduced (margin) };
    const jam::Identifier backCover { map::PageType::getInstance()->get (map::PageType::backCover) };
    jam::Array<const jam::Document::Element*> headings;

    for (const auto* block : markdown)
        if (block->contains (Id::type) and *block->get<int> (Id::type) == map::BlockType::heading)
            headings.add (block);

    const auto* root { markdown.getRoot() };
    const auto body { getComponent (std::move (markdown), content, content.getHeight()) };
    const auto chapters (manual::getChapterRows (*root, *body, style.getConfig (getElementSheet())));
    const auto bodyPages (getBodyPages (*body, chapters, headings, content.getHeight(), Id::none));
    const auto cover { getCover (manual::getCoverText (properties), inputFile, content) };
    const auto coverPages (getSectionPages (*cover, content.getHeight()));
    const auto contents { getContents (properties, headings, *body, bodyPages, coverPages.size(), inputFile, content) };
    const auto contentsPages (getSectionPages (*contents, content.getHeight()));
    const auto index { getComponent (manual::getIndexText (manual::getTermPages (properties, *root, *body, getRowPages (bodyPages, coverPages.size() + contentsPages.size() + 1))), inputFile, content, content.getHeight()) };

    auto pageIndex { addSectionPages (style, document, *cover, coverPages, jam::Identifier { map::PageType::getInstance()->get (map::PageType::cover) }, properties, {}, area, margin, 0) };
    pageIndex = addSectionPages (style, document, *contents, contentsPages, jam::Identifier { map::PageType::getInstance()->get (map::PageType::toc) }, properties, {}, area, margin, pageIndex);
    pageIndex = addSectionPages (style, document, *body, bodyPages, Id::none, properties, headings, area, margin, pageIndex);
    pageIndex = addSectionPages (style, document, *index, getSectionPages (*index, content.getHeight()), jam::Identifier { map::PageType::getInstance()->get (map::PageType::index) }, properties, {}, area, margin, pageIndex);
    addSectionPages (style, document, *body, getBodyPages (*body, chapters, headings, content.getHeight(), backCover), backCover, properties, headings, area, margin, pageIndex);
}

static jam::Array<jam::Properties> getSheetTrees (const jam::HashMap<jam::Identifier, jam::PropertyValue>& properties, const jam::File& inputFile)
{
    const jam::Identifier css { Extensions::css };
    jam::Array<jam::Properties> trees;

    for (const auto& sheet : std::array { files::pageStyleSheet, files::manualStyleSheet })
        trees.add (jam::Css::getOrCreate (jam::Identifier { sheet })->getProperties (jam::Identifier::toType (Id::config), Id::style));

    const auto cssPath (manual::getPropertyText (properties, css));

    if (cssPath.isNotEmpty())
    {
        const auto cssFile (jam::ArgumentList::Argument { inputFile.getSiblingFile (cssPath).getFullPathName() }.resolveAsExistingFile());
        const auto userSheet (jam::Css::parse (cssFile.loadFileAsString()));

        if (userSheet == nullptr)
            jam::ConsoleApplication::fail (jam::String { "Invalid stylesheet: " } + cssFile.getFullPathName());

        trees.add (userSheet->getProperties (jam::Identifier::toType (Id::config), Id::style));
    }

    return trees;
}

static void writeDocument (const jam::File& inputFile, const jam::File& outputFile)
{
    jam::CpuGraphicsEngine::getOrCreate();

    jam::SharedInstance<jam::SharedDocuments> documents { std::in_place };

    auto markdown { jam::MarkdownDocument::parse (jam::String { inputFile.loadFileAsString() }, jam::String { inputFile.getFullPathName() }) };

    if (markdown == nullptr)
        jam::ConsoleApplication::fail (jam::String { "Invalid markdown: " } + inputFile.getFullPathName());

    const auto properties (markdown->getProperties());
    const auto sheetTrees (getSheetTrees (properties, inputFile));

    jam::StyleSheet styleSheet { { BinaryData::fetcher }, jam::Css::getProperties (jam::Identifier::toType (Id::config), sheetTrees) };
    jam::Desktop::getInstance().setDefaultStyle (&styleSheet);
    const jam::ScopeGuard defaultStyleReset { [] { jam::Desktop::getInstance().setDefaultStyle (nullptr); } };
    jam::StyleMarkdown::registerStyle (styleSheet);
    styleSheet.setAppearance (Id::light.toStringView());

    const auto area { getPageArea (styleSheet.getConfig (getPageSheet())) };
    jam::PdfDocument document;
    addPages (styleSheet, document, std::move (*markdown), properties, inputFile, area);

    if (not jam::PdfWriter {}.toFile (document, outputFile))
        jam::ConsoleApplication::fail (jam::String { "Could not write file: " } + outputFile.getFullPathName());
}

static void writeDocument (const jam::ArgumentList& arguments)
{
    static constexpr int inputArgumentIndex { 0 };
    static constexpr int outputArgumentIndex { 1 };

    writeDocument (arguments[inputArgumentIndex].resolveAsExistingFile(), arguments[outputArgumentIndex].resolveAsFile());
}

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

    void initialise (const jam::String&) override
    {
        static constexpr int argumentCount { 2 };
        jam::SharedInstance<map::Page> pages { std::in_place };
        jam::SharedInstance<map::PageType> pageType { std::in_place };
        jam::SharedInstance<map::MarginBoxType> box { std::in_place };
        const jam::ArgumentList arguments { ProjectInfo::projectName, getCommandLineParameterArray() };

        if (arguments.size() == argumentCount)
        {
            setApplicationReturnValue (jam::ConsoleApplication::invokeCatchingFailures ([&arguments]
            {
                writeDocument (arguments);
                return EXIT_SUCCESS;
            }));
        }
        else
        {
            printHelp (BinaryData::getString (files::help));
            setApplicationReturnValue (EXIT_FAILURE);
        }

        quit();
    }

    void shutdown() override
    {
    }

private:
    JAM_DECLARE_NON_COPYABLE (Application)
};

START_JAM_APPLICATION (Application)
