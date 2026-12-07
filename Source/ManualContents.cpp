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

jam::String getCoverText (const juce::NamedValueSet& properties)
{
    jam::String text;

    if (properties.contains (Id::title.toJuceIdentifier()))
    {
        if (properties.contains (Id::coverImage.toJuceIdentifier()))
        {
            jam::Codec::Utf8::appendEncoded (text, Chars::exclamation);
            jam::Codec::Utf8::appendEncoded (text, Chars::openBracket);
            jam::Codec::Utf8::appendEncoded (text, Chars::closeBracket);
            jam::Codec::Utf8::appendEncoded (text, Chars::openParen);
            text.append (jam::String { properties[Id::coverImage.toJuceIdentifier()].toString() });
            jam::Codec::Utf8::appendEncoded (text, Chars::closeParen);
            jam::Codec::Utf8::appendEncoded (text, Chars::newline);
            jam::Codec::Utf8::appendEncoded (text, Chars::newline);
        }

        jam::Codec::Utf8::appendEncoded (text, Chars::hash);
        jam::Codec::Utf8::appendEncoded (text, Chars::space);
        text.append (jam::String { properties[Id::title.toJuceIdentifier()].toString() });
        jam::Codec::Utf8::appendEncoded (text, Chars::newline);
        jam::Codec::Utf8::appendEncoded (text, Chars::newline);
        text.append (jam::String { properties[Id::subtitle.toJuceIdentifier()].toString() });
    }

    return text;
}

jam::String getContentsText (const juce::NamedValueSet& properties,
                             const jam::Array<const jam::Document::Element*>& headings,
                             const jam::HashMap<const jam::Document::Element*, int>& pageNumbers)
{
    static constexpr int defaultDepth { 3 };
    static constexpr int indentWidth { 3 };
    jam::String text;

    if (jam::MarkdownDocument::isEnabled (properties, Id::toc))
    {
        const auto depth { static_cast<int> (properties.getWithDefault (Id::tocDepth.toJuceIdentifier(), defaultDepth)) };
        auto minimumLevel { std::numeric_limits<int>::max() };

        for (const auto* heading : headings)
            minimumLevel = juce::jmin (minimumLevel, *heading->get<int> (Id::level));

        jam::Codec::Utf8::appendEncoded (text, Chars::hash);
        jam::Codec::Utf8::appendEncoded (text, Chars::space);
        text.append (jam::String { properties.getWithDefault (Id::tocTitle.toJuceIdentifier(), text::English::tableOfContents).toString() });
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

jam::HashMap<jam::String, jam::Array<int>> getTermPages (const juce::NamedValueSet& properties,
                                                         const jam::Document::Element& root,
                                                         const jam::TextEditor& body,
                                                         const jam::HashMap<int, int>& rowPages)
{
    jam::HashMap<jam::String, jam::Array<int>> termPages;

    if (const auto* terms { properties[Id::index.toJuceIdentifier()].getArray() })
        for (const auto& term : *terms)
        {
            const jam::String termText { term.toString() };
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
