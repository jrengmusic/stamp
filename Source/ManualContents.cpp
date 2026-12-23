#include <jam.h>
#include "Manual.h"

namespace manual
{
static constexpr int titleLevel { 1 };

static jam::String getPageLink (std::string_view text, int pageNumber)
{
    jam::String link;
    jam::Codec::Utf8::appendEncoded (link, Chars::openBracket);
    link.append (text);
    jam::Codec::Utf8::appendEncoded (link, Chars::closeBracket);
    jam::Codec::Utf8::appendEncoded (link, Chars::openParen);
    jam::Codec::Utf8::appendEncoded (link, Chars::hash);
    jam::String::appendDecimal (link, pageNumber);
    jam::Codec::Utf8::appendEncoded (link, Chars::closeParen);
    return link;
}

static jam::String getIndexEntry (std::string_view term, const jam::Array<int>& numbers)
{
    jam::String text;
    jam::Codec::Utf8::appendEncoded (text, Chars::dash);
    jam::Codec::Utf8::appendEncoded (text, Chars::space);
    text.append (jam::MarkdownWriter::getEscapedText (term));
    jam::Codec::Utf8::appendEncoded (text, Chars::colon);

    for (int index { 0 }; index < numbers.size(); ++index)
    {
        if (index > 0)
            jam::Codec::Utf8::appendEncoded (text, Chars::comma);

        jam::Codec::Utf8::appendEncoded (text, Chars::space);
        text.append (getPageLink (jam::String { numbers.at (index) }, numbers.at (index)));
    }

    jam::Codec::Utf8::appendEncoded (text, Chars::newline);
    return text;
}

jam::String getPropertyText (const jam::HashMap<jam::Identifier, jam::PropertyValue>& properties, const jam::Identifier& key, const jam::String& defaultText)
{
    if (properties.contains (key))
    {
        if (auto text (jam::PropertyConvert::toString (properties.at (key))); text.isNotEmpty())
            return text;
    }

    return defaultText;
}

static jam::String getHeadingText (int level, std::string_view plainText)
{
    jam::String text;

    for (int hash { 0 }; hash < level; ++hash)
        jam::Codec::Utf8::appendEncoded (text, Chars::hash);

    jam::Codec::Utf8::appendEncoded (text, Chars::space);
    text.append (jam::MarkdownWriter::getEscapedText (plainText));
    jam::Codec::Utf8::appendEncoded (text, Chars::newline);
    jam::Codec::Utf8::appendEncoded (text, Chars::newline);
    return text;
}

jam::String getCoverText (const jam::HashMap<jam::Identifier, jam::PropertyValue>& properties)
{
    jam::String text;

    if (getPropertyText (properties, Id::title).isNotEmpty())
    {
        if (getPropertyText (properties, Id::coverImage).isNotEmpty())
        {
            jam::Codec::Utf8::appendEncoded (text, Chars::exclamation);
            jam::Codec::Utf8::appendEncoded (text, Chars::openBracket);
            jam::Codec::Utf8::appendEncoded (text, Chars::closeBracket);
            jam::Codec::Utf8::appendEncoded (text, Chars::openParen);
            text.append (getPropertyText (properties, Id::coverImage));
            jam::Codec::Utf8::appendEncoded (text, Chars::closeParen);
            jam::Codec::Utf8::appendEncoded (text, Chars::newline);
            jam::Codec::Utf8::appendEncoded (text, Chars::newline);
        }

        text.append (getHeadingText (titleLevel, getPropertyText (properties, Id::title)));
        text.append (jam::MarkdownWriter::getEscapedText (getPropertyText (properties, Id::subtitle)));
    }

    return text;
}

jam::String getContentsText (const jam::HashMap<jam::Identifier, jam::PropertyValue>& properties,
                             const jam::Array<const jam::Document::Element*>& headings,
                             const jam::HashMap<const jam::Document::Element*, int>& pageNumbers)
{
    static constexpr int defaultDepth { 3 };
    static constexpr int indentWidth { 3 };
    jam::String text;

    if (jam::MarkdownDocument::isEnabled (properties, Id::toc))
    {
        const auto maximumLevel { getPropertyText (properties, Id::tocDepth, jam::String { defaultDepth }).getIntValue() };
        jam::Array<const jam::Document::Element*> listedHeadings;
        auto minimumLevel { std::numeric_limits<int>::max() };

        for (const auto* heading : headings)
            if (*heading->get<int> (Id::level) <= maximumLevel and pageNumbers.contains (heading) and not heading->get<jam::Document::Identifiers> (Id::classes)->contains (Id::unlisted))
                listedHeadings.add (heading);

        for (const auto* heading : listedHeadings)
            minimumLevel = jam::Utilities::findMinimum (minimumLevel, *heading->get<int> (Id::level));

        text.append (getHeadingText (titleLevel, getPropertyText (properties, Id::tocTitle, jam::String { text::English::tableOfContents })));

        int previousDepth { -1 };

        for (const auto* heading : listedHeadings)
        {
            const auto depth { jam::Utilities::findMinimum (*heading->get<int> (Id::level) - minimumLevel, previousDepth + 1) };

            for (int space { 0 }; space < indentWidth * depth; ++space)
                jam::Codec::Utf8::appendEncoded (text, Chars::space);

            jam::Codec::Utf8::appendEncoded (text, Chars::dash);
            jam::Codec::Utf8::appendEncoded (text, Chars::space);
            text.append (getPageLink (jam::MarkdownWriter::getEscapedText ((heading->get<jam::String> (Id::number, jam::String {}) + jam::String::charToString (Chars::space) + heading->getAllSubText()).trim()), pageNumbers.at (heading)));
            jam::Codec::Utf8::appendEncoded (text, Chars::space);
            jam::String::appendDecimal (text, pageNumbers.at (heading));
            jam::Codec::Utf8::appendEncoded (text, Chars::newline);

            previousDepth = depth;
        }
    }

    return text;
}

jam::HashMap<jam::String, jam::Array<int>> getTermPages (const jam::HashMap<jam::Identifier, jam::PropertyValue>& properties,
                                                         const jam::Document::Element& root,
                                                         const jam::TextEditor& body,
                                                         const jam::HashMap<int, int>& rowPages)
{
    jam::HashMap<jam::String, jam::Array<int>> termPages;

    if (properties.contains (Id::index))
    {
        if (const auto* terms { std::get_if<jam::Strings> (&properties.at (Id::index)) })
        {
            for (const auto& term : *terms)
            {
                auto& numbers { termPages[term] };

                root.applyFunctionRecursively ([&numbers, &term, &body, &rowPages] (const jam::Document::Element& block)
                {
                    if (block.contains (Id::type)
                        and (*block.get<int> (Id::type) == map::BlockType::paragraph or *block.get<int> (Id::type) == map::BlockType::heading)
                        and block.getAllSubText().containsIgnoreCase (term))
                    {
                        const auto row { body.getRowNumber (block) };

                        if (rowPages.contains (row))
                            numbers.addIfNotAlreadyThere (rowPages.at (row));
                    }
                });

                numbers.sort();
            }
        }
    }

    return termPages;
}

jam::String getIndexText (const jam::HashMap<jam::String, jam::Array<int>>& termPages)
{
    static constexpr int groupLevel { 2 };
    jam::Strings terms;
    jam::String text;
    auto group { Chars::nullCharacter };

    for (const auto& [term, numbers] : termPages)
        terms.add (term);

    terms.sort (true);

    if (terms.size() > 0)
        text.append (getHeadingText (titleLevel, text::English::index));

    for (const auto& term : terms)
    {
        const auto upperTerm { term.toUpperCase() };
        [[maybe_unused]] const auto [letter, numBytes] { jam::Codec::Utf8::getDecoded (upperTerm) };

        if (letter != group)
        {
            jam::Codec::Utf8::appendEncoded (text, Chars::newline);
            text.append (getHeadingText (groupLevel, jam::String::charToString (letter)));
        }

        group = letter;
        text.append (getIndexEntry (term, termPages.at (term)));
    }

    return text;
}
}// namespace manual
