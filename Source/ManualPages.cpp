#include <jam.h>
#include <Page.h>
#include "Manual.h"

namespace manual
{
static jam::PropertyValue getBoxProperty (const jam::Array<jam::Properties>& styles,
                                          const jam::Identifier& key,
                                          const jam::PropertyValue& defaultValue = {})
{
    const auto styleKey { jam::Identifier::toType (key) };

    for (const auto& style : styles)
        if (style.hasProperty (styleKey))
            return style.getProperty (styleKey);

    return defaultValue;
}

static jam::Array<int> getChapterStarts (const jam::Document::Element& root,
                                         const jam::TextEditor& body,
                                         const jam::Properties& elementStyle)
{
    jam::Array<int> rows;
    auto row { body.getNumRows() };

    for (const auto* block : root)
        if (block->contains (Id::type) and *block->get<int> (Id::type) != map::BlockType::metadataBlock)
        {
            row = body.getRowNumber (*block);
            break;
        }

    rows.add (row);

    for (const auto* block : root)
        if (block->contains (Id::type) and *block->get<int> (Id::type) == map::BlockType::heading)
        {
            const auto text { jam::PropertyConvert::toString (elementStyle.getChildWithName (jam::Identifier::toType (block->id)).getProperty (jam::Identifier::toType (Id::breakBefore), jam::PropertyValue { Id::none.toString() })) };

            if (jam::Identifier { text } == Id::page)
                rows.addIfNotAlreadyThere (body.getRowNumber (*block));
        }

    return rows;
}

static jam::String getHeadingString (const jam::Identifier& tag,
                                     const jam::Array<const jam::Document::Element*>& headings,
                                     const jam::TextEditor& body,
                                     jam::Range<int> rows)
{
    jam::String text;

    for (const auto* heading : headings)
    {
        if (jam::Identifier::toType (heading->id) == tag)
        {
            const auto row { body.getRowNumber (*heading) };

            if (row < rows.getEnd())
                text = heading->getAllSubText();

            if (row >= rows.getStart())
                break;
        }
    }

    return text;
}

static jam::String getBoxText (const jam::Properties& box,
                               int pageNumber,
                               const jam::HashMap<jam::Identifier, jam::String>& strings)
{
    static const auto contentText {
        []
        {
            jam::Function::Map<jam::Identifier, jam::Function::pointerCapacity, jam::String (const jam::PropertyValue&, int, const jam::HashMap<jam::Identifier, jam::String>&)> contentText;

            contentText.add (Id::string, [] (const jam::Identifier&, const jam::PropertyValue& argument, int, const jam::HashMap<jam::Identifier, jam::String>& strings)
                             {
                                 const jam::Identifier name { jam::PropertyConvert::toString (argument) };

                                 return strings.contains (name) ? strings.at (name) : jam::String {};
                             });
            contentText.add (Id::counter, [] (const jam::Identifier&, const jam::PropertyValue& argument, int number, const jam::HashMap<jam::Identifier, jam::String>&)
                             { return jam::Identifier { jam::PropertyConvert::toString (argument) } == Id::page ? jam::String { number } : jam::String {}; });
            return contentText;
        }() };

    const auto content { box.getProperty (jam::Identifier::toType (Id::content)) };

    static constexpr int numFunctionParts { 2 };

    if (const auto* items { std::get_if<jam::Strings> (&content) }; items != nullptr and items->size() == numFunctionParts)
        return contentText.get (jam::Identifier { items->at (0) }, items->at (1), pageNumber, strings);

    const auto text { jam::PropertyConvert::toString (content) };

    if (text.isNotEmpty() and jam::Identifier { text } != Id::none)
        return text;

    return {};
}

static jam::Colour getBoxColour (const jam::StyleSheet& style, const jam::PropertyValue& value)
{
    if (const auto* argb { std::get_if<int64_t> (&value) }; argb != nullptr)
        return jam::Colour { static_cast<uint32_t> (*argb) };

    const auto text { jam::PropertyConvert::toString (value) };
    const jam::Identifier alias { text };

    if (style.hasColour (alias))
        return style.getColour (alias);

    const auto cssName { text.toLowerCase() };

    if (map::cssColours.contains (cssName))
        return jam::Colour { map::cssColours.at (cssName) };

    jam::ConsoleApplication::fail (jam::String { "Unknown colour: " } + text);
}

static void paintBoxBorder (const jam::StyleSheet& style,
                            jam::Graphics& g,
                            const jam::Array<jam::Properties>& boxStyles,
                            const jam::Identifier& widthKey,
                            const jam::Identifier& colourKey,
                            jam::Colour boxColour,
                            jam::Rectangle<float> area,
                            jam::Justification justification)
{
    const auto thickness { jam::PropertyConvert::toFloat (getBoxProperty (boxStyles, widthKey, jam::PropertyValue { 0.0 })) };

    if (thickness > 0.0f)
    {
        const auto colourValue { getBoxProperty (boxStyles, colourKey) };

        g.setColour (std::holds_alternative<std::monostate> (colourValue) ? boxColour : getBoxColour (style, colourValue));
        g.fillRect (justification.appliedToRectangle (area.withHeight (thickness), area));
    }
}

jam::Array<jam::Range<int>> getChapterRows (const jam::Document::Element& root,
                                             const jam::TextEditor& body,
                                             const jam::Properties& elementStyle)
{
    auto rows (getChapterStarts (root, body, elementStyle));
    jam::Array<jam::Range<int>> chapters;

    rows.add (body.getNumRows());

    for (int index { 1 }; index < rows.size(); ++index)
    {
        const jam::Range<int> chapter { rows.at (index - 1), rows.at (index) };

        if (not chapter.isEmpty())
            chapters.add (chapter);
    }

    return chapters;
}

jam::HashMap<jam::Identifier, jam::String> getPageStrings (const jam::HashMap<jam::Identifier, jam::PropertyValue>& properties,
                                                           const jam::Array<const jam::Document::Element*>& headings,
                                                           const jam::TextEditor& body,
                                                           const jam::Properties& elementStyle,
                                                           jam::Range<int> rows)
{
    jam::HashMap<jam::Identifier, jam::String> strings;

    for (const auto& record : elementStyle)
    {
        if (record.hasProperty (jam::Identifier::toType (Id::stringSet)))
        {
            const jam::Identifier name { jam::PropertyConvert::toString (record.getProperty (jam::Identifier::toType (Id::stringSet))) };

            if (record.getType() == jam::Identifier::toType (Id::title))
                strings.set (name, getPropertyText (properties, Id::title));
            else
                strings.set (name, getHeadingString (record.getType(), headings, body, rows));
        }
    }

    return strings;
}

void paintMarginBoxes (const jam::StyleSheet& style,
                       jam::Graphics& g,
                       const jam::Properties& pageStyle,
                       const jam::Identifier& pageType,
                       jam::Rectangle<float> page,
                       float margin,
                       int pageNumber,
                       const jam::HashMap<jam::Identifier, jam::String>& strings)
{
    const auto topArea { page.withHeight (margin).reduced (margin, 0.0f) };
    const auto bottomArea { page.withTrimmedTop (page.getHeight() - margin).reduced (margin, 0.0f) };
    const auto specificPage { pageStyle.getChildWithName (jam::Identifier::toType (pageType)) };

    for (const auto& [index, name] : map::MarginBoxType::getInstance()->get())
    {
        const auto base { pageStyle.getChildWithName (jam::Identifier::toType (jam::Identifier { name })) };
        const auto specific { specificPage.getChildWithName (jam::Identifier::toType (jam::Identifier { name })) };
        const jam::Array<jam::Properties> boxStyles { specific, base };
        const jam::Array<jam::Properties> inheritedStyles { specific, base, specificPage, pageStyle };
        const auto box { specific.hasProperty (jam::Identifier::toType (Id::content)) ? specific : base };
        const auto text { getBoxText (box, pageNumber, strings) };

        if (text.isNotEmpty())
        {
            const auto area { map::bottomMarginBoxes[index] ? bottomArea : topArea };
            const auto boxColour { getBoxColour (style, getBoxProperty (inheritedStyles, Id::color)) };
            const auto fontFamily (jam::PropertyConvert::toString (getBoxProperty (inheritedStyles, Id::fontFamily)));
            auto display { text };

            if (jam::Identifier { jam::PropertyConvert::toString (getBoxProperty (inheritedStyles, Id::textTransform, jam::PropertyValue { Id::none.toString() })) } == Id::uppercase)
                display = display.toUpperCase();

            if (not style.hasFont (jam::Strings::getView (fontFamily)))
                jam::ConsoleApplication::fail (jam::String { "Unknown font family: " } + fontFamily);

            g.setFont (style.getFont (jam::Strings::getView (fontFamily)).withPointHeight (jam::PropertyConvert::toFloat (getBoxProperty (inheritedStyles, Id::fontSize))));
            g.setColour (boxColour);
            g.drawText (display, area, jam::Justification { map::marginBoxJustifications[index] }, false);

            paintBoxBorder (style, g, boxStyles, Id::borderBottomWidth, Id::borderBottomColor, boxColour, area, jam::Justification::bottom);
            paintBoxBorder (style, g, boxStyles, Id::borderTopWidth, Id::borderTopColor, boxColour, area, jam::Justification::top);
        }
    }
}
}// namespace manual
