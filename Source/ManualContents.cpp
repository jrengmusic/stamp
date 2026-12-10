#include <JuceHeader.h>
#include "Manual.h"

namespace manual
{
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
    text.append (term);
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

jam::String getCoverText (const jam::Properties<jam::PropertyValue>& properties)
{
    jam::String text;

    if (properties.contains (Id::title))
    {
        if (properties.contains (Id::coverImage))
        {
            jam::Codec::Utf8::appendEncoded (text, Chars::exclamation);
            jam::Codec::Utf8::appendEncoded (text, Chars::openBracket);
            jam::Codec::Utf8::appendEncoded (text, Chars::closeBracket);
            jam::Codec::Utf8::appendEncoded (text, Chars::openParen);
            text.append (properties.get<jam::String> (Id::coverImage, jam::String {}));
            jam::Codec::Utf8::appendEncoded (text, Chars::closeParen);
            jam::Codec::Utf8::appendEncoded (text, Chars::newline);
            jam::Codec::Utf8::appendEncoded (text, Chars::newline);
        }

        jam::Codec::Utf8::appendEncoded (text, Chars::hash);
        jam::Codec::Utf8::appendEncoded (text, Chars::space);
        text.append (properties.get<jam::String> (Id::title, jam::String {}));
        jam::Codec::Utf8::appendEncoded (text, Chars::newline);
        jam::Codec::Utf8::appendEncoded (text, Chars::newline);
        text.append (properties.get<jam::String> (Id::subtitle, jam::String {}));
    }

    return text;
}

jam::String getContentsText (const jam::Properties<jam::PropertyValue>& properties,
                             const jam::Array<const jam::Document::Element*>& headings,
                             const jam::HashMap<const jam::Document::Element*, int>& pageNumbers)
{
    static constexpr int defaultDepth { 3 };
    static constexpr int indentWidth { 3 };
    jam::String text;

    if (jam::MarkdownDocument::isEnabled (properties, Id::toc))
    {
        const auto depth { properties.get<jam::String> (Id::tocDepth, jam::String { defaultDepth }).getIntValue() };
        auto minimumLevel { std::numeric_limits<int>::max() };

        for (const auto* heading : headings)
            minimumLevel = jam::Math::min (minimumLevel, *heading->get<int> (Id::level));

        jam::Codec::Utf8::appendEncoded (text, Chars::hash);
        jam::Codec::Utf8::appendEncoded (text, Chars::space);
        text.append (properties.get<jam::String> (Id::tocTitle, jam::String { text::English::tableOfContents }));
        jam::Codec::Utf8::appendEncoded (text, Chars::newline);
        jam::Codec::Utf8::appendEncoded (text, Chars::newline);

        for (const auto* heading : headings)
        {
            const auto level { *heading->get<int> (Id::level) };

            if (level <= depth and pageNumbers.contains (heading) and not heading->get<jam::Document::Identifiers> (Id::classes)->contains (Id::unlisted))
            {
                for (int space { 0 }; space < indentWidth * (level - minimumLevel); ++space)
                    jam::Codec::Utf8::appendEncoded (text, Chars::space);

                jam::Codec::Utf8::appendEncoded (text, Chars::dash);
                jam::Codec::Utf8::appendEncoded (text, Chars::space);
                text.append (getPageLink ((heading->get<jam::String> (Id::number, jam::String {}) + jam::String::charToString (Chars::space) + *heading->get<jam::String> (Id::id)).trim(), pageNumbers.at (heading)));
                jam::Codec::Utf8::appendEncoded (text, Chars::space);
                jam::String::appendDecimal (text, pageNumbers.at (heading));
                jam::Codec::Utf8::appendEncoded (text, Chars::newline);
            }
        }
    }

    return text;
}

jam::HashMap<jam::String, jam::Array<int>> getTermPages (const jam::Properties<jam::PropertyValue>& properties,
                                                         const jam::Document::Element& root,
                                                         const jam::TextEditor& body,
                                                         const jam::HashMap<int, int>& rowPages)
{
    jam::HashMap<jam::String, jam::Array<int>> termPages;

    if (properties.isType<jam::Strings> (Id::index))
        for (const auto& term : *properties.get<jam::Strings> (Id::index))
        {
            const jam::String termText { term };
            auto& numbers { termPages[termText] };

            root.applyFunctionRecursively ([&numbers, &termText, &body, &rowPages] (const jam::Document::Element& block)
            {
                if (block.contains (Id::type)
                    and (*block.get<int> (Id::type) == map::BlockType::paragraph or *block.get<int> (Id::type) == map::BlockType::heading)
                    and block.getAllSubText().containsIgnoreCase (termText))
                {
                    const auto row { body.getRowNumber (block) };

                    if (rowPages.contains (row))
                        numbers.addIfNotAlreadyThere (rowPages.at (row));
                }
            });

            numbers.sort();
        }

    return termPages;
}

jam::String getIndexText (const jam::HashMap<jam::String, jam::Array<int>>& termPages)
{
    jam::Strings terms;
    jam::String text;
    auto group { Chars::nullCharacter };

    for (const auto& [term, numbers] : termPages)
        terms.add (term);

    terms.sort (true);

    if (terms.size() > 0)
    {
        jam::Codec::Utf8::appendEncoded (text, Chars::hash);
        jam::Codec::Utf8::appendEncoded (text, Chars::space);
        text.append (text::English::index);
        jam::Codec::Utf8::appendEncoded (text, Chars::newline);
        jam::Codec::Utf8::appendEncoded (text, Chars::newline);
    }

    for (const auto& term : terms)
    {
        const auto upperTerm { term.toUpperCase() };
        const auto letter { juce::CharPointer_UTF8 { upperTerm.c_str() }.getAndAdvance() };

        if (letter != group)
        {
            jam::Codec::Utf8::appendEncoded (text, Chars::newline);
            jam::Codec::Utf8::appendEncoded (text, Chars::hash);
            jam::Codec::Utf8::appendEncoded (text, Chars::hash);
            jam::Codec::Utf8::appendEncoded (text, Chars::space);
            jam::Codec::Utf8::appendEncoded (text, letter);
            jam::Codec::Utf8::appendEncoded (text, Chars::newline);
            jam::Codec::Utf8::appendEncoded (text, Chars::newline);
        }

        group = letter;
        text.append (getIndexEntry (term, termPages.at (term)));
    }

    return text;
}
}// namespace manual
