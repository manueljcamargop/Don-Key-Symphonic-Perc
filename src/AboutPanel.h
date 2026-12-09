#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

namespace donkey
{

class AboutPanel : public juce::Component
{
public:
    AboutPanel();

    void paint(juce::Graphics& g) override;
    void resized() override;
    void mouseDown(const juce::MouseEvent& e) override;

private:
    juce::Rectangle<int> cardBounds() const;

    juce::TextEditor body;
    juce::TextButton sourceButton { "Codigo fuente (GitHub)" };
    juce::TextButton licenseButton { "Licencia GPLv3" };
    juce::TextButton closeButton { "Cerrar" };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(AboutPanel)
};

} // namespace donkey
