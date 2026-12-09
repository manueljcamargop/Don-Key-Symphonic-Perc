#include "AboutPanel.h"
#include "BinaryData.h"
#include "SymLookAndFeel.h"

namespace donkey
{

namespace
{
const char* findBrandingResource(const char* origFilename, int& outSize)
{
    for (int i = 0; i < DonKeySamples::namedResourceListSize; ++i)
    {
        if (juce::String(DonKeySamples::originalFilenames[i]) == origFilename)
            return DonKeySamples::getNamedResource(DonKeySamples::namedResourceList[i], outSize);
    }
    outSize = 0;
    return nullptr;
}
} // namespace

AboutPanel::AboutPanel()
{
    sourceButton.setColour(juce::TextButton::buttonColourId, palette::brassGold);
    sourceButton.setColour(juce::TextButton::textColourOffId, palette::bgDark);
    sourceButton.onClick = [] {
        juce::URL("https://github.com/manueljcamargop/Don-Key-Symphonic-Perc").launchInDefaultBrowser();
    };

    licenseButton.onClick = [] {
        juce::URL("https://github.com/manueljcamargop/Don-Key-Symphonic-Perc/blob/main/LICENSE").launchInDefaultBrowser();
    };

    closeButton.onClick = [this] { setVisible(false); };

    body.setMultiLine(true, true);
    body.setReadOnly(true);
    body.setCaretVisible(false);
    body.setScrollbarsShown(true);
    body.setWantsKeyboardFocus(false);
    body.setFont(juce::Font(juce::FontOptions(12.5f)));
    body.setColour(juce::TextEditor::backgroundColourId, palette::bgDark.withAlpha(0.75f));
    body.setColour(juce::TextEditor::outlineColourId, palette::borderSubtle);
    body.setColour(juce::TextEditor::focusedOutlineColourId, palette::borderSubtle);
    body.setColour(juce::TextEditor::textColourId, palette::textPrimary);

    int creditsSize = 0;
    if (const char* creditsData = findBrandingResource("CREDITS.txt", creditsSize))
        body.setText(juce::String::fromUTF8(creditsData, creditsSize), false);

    addAndMakeVisible(body);
    addAndMakeVisible(sourceButton);
    addAndMakeVisible(licenseButton);
    addAndMakeVisible(closeButton);
}

juce::Rectangle<int> AboutPanel::cardBounds() const
{
    return getLocalBounds().withSizeKeepingCentre(
        juce::jmin(getWidth() - 40, 620),
        juce::jmin(getHeight() - 32, 490));
}

void AboutPanel::paint(juce::Graphics& g)
{
    g.fillAll(juce::Colours::black.withAlpha(0.70f));

    const auto card = cardBounds();
    g.setColour(palette::panelBg);
    g.fillRoundedRectangle(card.toFloat(), 12.0f);
    g.setColour(palette::brassGold.withAlpha(0.65f));
    g.drawRoundedRectangle(card.toFloat(), 12.0f, 1.5f);

    auto head = card.reduced(20, 16).removeFromTop(52);
    int iconSize = 0;
    if (const char* iconData = findBrandingResource("don-key-icon-256.png", iconSize))
    {
        const auto icon = juce::ImageCache::getFromMemory(iconData, static_cast<size_t>(iconSize));
        g.drawImage(icon, head.removeFromLeft(50).toFloat(), juce::RectanglePlacement::centred);
        head.removeFromLeft(12);
    }

    g.setColour(palette::textPrimary);
    g.setFont(juce::Font(juce::FontOptions(20.0f, juce::Font::bold)));
    g.drawText("Don-Key Symphonic Perc", head.removeFromTop(26), juce::Justification::bottomLeft, false);

    g.setColour(palette::brassGold);
    g.setFont(juce::Font(juce::FontOptions(12.5f, juce::Font::bold)));
    g.drawText("by Manuel Camargo  •  Don-Key Plugins  •  v" + juce::String(JucePlugin_VersionString),
               head, juce::Justification::topLeft, false);
}

void AboutPanel::resized()
{
    auto card = cardBounds().reduced(20, 16);
    card.removeFromTop(64);
    auto buttons = card.removeFromBottom(32);
    closeButton.setBounds(buttons.removeFromRight(92));
    buttons.removeFromRight(8);
    licenseButton.setBounds(buttons.removeFromRight(140));
    buttons.removeFromRight(8);
    sourceButton.setBounds(buttons.removeFromRight(180));
    card.removeFromBottom(12);
    body.setBounds(card);
}

void AboutPanel::mouseDown(const juce::MouseEvent& e)
{
    if (!cardBounds().contains(e.getPosition()))
        setVisible(false);
}

} // namespace donkey
