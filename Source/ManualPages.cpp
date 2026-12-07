#include <JuceHeader.h>
#include <Page.h>
#include "Manual.h"

namespace manual
{
static juce::var getBoxProperty (const juce::ValueTree& specific,
                                 const juce::ValueTree& base,
                                 const jam::Identifier& key,
                                 const juce::var& defaultValue = {})
{
    return specific.getProperty (key.toJuceIdentifier(), base.getProperty (key.toJuceIdentifier(), defaultValue));
}

static jam::Array<int> getChapterStarts (const jam::Document::Element& root,
                                         const jam::TextEditor& body,
                                         const juce::ValueTree& elementStyle)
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
            const auto text { elementStyle.getChildWithName (jam::Identifier::toType (block->id).toJuceIdentifier()).getProperty (Id::breakBefore.toJuceIdentifier(), Id::none.toString().toJuceString()).toString() };

            if (jam::Identifier { jam::String { text } } == Id::page)
                rows.addIfNotAlreadyThere (body.getRowNumber (*block));
        }

    return rows;
}

static jam::String getHeadingString (const jam::Identifier& tag,
                                     const jam::Array<const jam::Document::Element*>& headings,
                                     const jam::TextEditor& body,
                                     juce::Range<int> rows)
{
    jam::String text;

    for (const auto* heading : headings)
    {
        if (jam::Identifier::toType (heading->id) == tag)
        {
            const auto row { body.getRowNumber (*heading) };

            if (row < rows.getEnd())
                text = *heading->get<jam::String> (Id::id);

            if (row >= rows.getStart())
                break;
        }
    }

    return text;
}

static jam::String getBoxText (const juce::ValueTree& box,
                               int pageNumber,
                               const juce::NamedValueSet& strings)
{
    static const auto contentText {
        []
        {
            jam::Function::Map<jam::Identifier, jam::Function::pointerCapacity, jam::String (const juce::var&, int, const juce::NamedValueSet&)> contentText;

            contentText.add (Id::string, [] (const jam::Identifier&, const juce::var& argument, int, const juce::NamedValueSet& strings)
                             { return jam::String { strings[juce::Identifier { argument.toString() }].toString() }; });
            contentText.add (Id::counter, [] (const jam::Identifier&, const juce::var&, int number, const juce::NamedValueSet&)
                             { return jam::String { number }; });
            return contentText;
        }() };

    const auto content { box.getProperty (Id::content.toJuceIdentifier()) };

    if (content.isArray() and content.size() == 2)
        return contentText.get (jam::Identifier { jam::String { content[0].toString() } }, content[1], pageNumber, strings);

    if (content.toString().isNotEmpty() and jam::Identifier { jam::String { content.toString() } } != Id::none)
        return jam::String { content.toString() };

    return {};
}

static void paintBoxBorder (juce::Graphics& g,
                            const juce::ValueTree& specific,
                            const juce::ValueTree& base,
                            const jam::Identifier& widthKey,
                            const jam::Identifier& colourKey,
                            juce::Rectangle<float> edge)
{
    const auto thickness { static_cast<float> (getBoxProperty (specific, base, widthKey, 0.0f)) };

    if (thickness > 0.0f)
    {
        g.setColour (jam::StyleManager::getInstance()->getColour (jam::Identifier { jam::String { getBoxProperty (specific, base, colourKey).toString() } }));
        g.fillRect (edge.withHeight (thickness));
    }
}

jam::Array<juce::Range<int>> getChapterRows (const jam::Document::Element& root,
                                             const jam::TextEditor& body,
                                             const juce::ValueTree& elementStyle)
{
    auto rows (getChapterStarts (root, body, elementStyle));
    jam::Array<juce::Range<int>> chapters;

    rows.add (body.getNumRows());

    for (int index { 1 }; index < rows.size(); ++index)
    {
        const juce::Range<int> chapter { rows.at (index - 1), rows.at (index) };

        if (not chapter.isEmpty())
            chapters.add (chapter);
    }

    return chapters;
}

juce::NamedValueSet getPageStrings (const juce::NamedValueSet& properties,
                                    const jam::Array<const jam::Document::Element*>& headings,
                                    const jam::TextEditor& body,
                                    const juce::ValueTree& elementStyle,
                                    juce::Range<int> rows)
{
    juce::NamedValueSet strings;

    for (const auto& record : elementStyle)
    {
        if (record.hasProperty (Id::stringSet.toJuceIdentifier()))
        {
            const juce::Identifier name { record.getProperty (Id::stringSet.toJuceIdentifier()).toString() };

            if (record.getType() == jam::Identifier::toType (Id::title).toJuceIdentifier())
                strings.set (name, properties[Id::title.toJuceIdentifier()]);
            else
                strings.set (name, getHeadingString (jam::Identifier { record.getType() }, headings, body, rows).toJuceString());
        }
    }

    return strings;
}

void paintMarginBoxes (juce::Graphics& g,
                       const juce::ValueTree& pageStyle,
                       const jam::Identifier& pageType,
                       juce::Rectangle<float> page,
                       float margin,
                       int pageNumber,
                       const juce::NamedValueSet& strings)
{
    const auto topArea { page.withHeight (margin).reduced (margin, 0.0f) };
    const auto bottomArea { page.withTrimmedTop (page.getHeight() - margin).reduced (margin, 0.0f) };

    for (const auto& [index, name] : map::MarginBoxType::getInstance()->get())
    {
        const auto base { pageStyle.getChildWithName (jam::Identifier::toType (jam::Identifier { name }).toJuceIdentifier()) };
        const auto specific { pageStyle.getChildWithName (jam::Identifier::toType (pageType).toJuceIdentifier()).getChildWithName (jam::Identifier::toType (jam::Identifier { name }).toJuceIdentifier()) };
        const auto box { specific.hasProperty (Id::content.toJuceIdentifier()) ? specific : base };
        const auto text { getBoxText (box, pageNumber, strings) };

        if (text.isNotEmpty())
        {
            const auto area { map::bottomMarginBoxes[index] ? bottomArea : topArea };
            auto display { text };

            if (jam::Identifier { jam::String { getBoxProperty (specific, base, Id::textTransform, Id::none.toString().toJuceString()).toString() } } == Id::uppercase)
                display = display.toUpperCase();

            g.setFont (jam::StyleManager::getInstance()->getFont (jam::Strings::getView (getBoxProperty (specific, base, Id::fontFamily).toString())).withHeight (static_cast<float> (getBoxProperty (specific, base, Id::fontSize))));
            g.setColour (jam::StyleManager::getInstance()->getColour (jam::Identifier { jam::String { getBoxProperty (specific, base, Id::color).toString() } }));
            g.drawText (display.toJuceString(), area, juce::Justification { map::marginBoxJustifications[index] }, false);

            paintBoxBorder (g, specific, base, Id::borderBottomWidth, Id::borderBottomColor, area.withY (area.getBottom()));
            paintBoxBorder (g, specific, base, Id::borderTopWidth, Id::borderTopColor, area);
        }
    }
}
}// namespace manual
