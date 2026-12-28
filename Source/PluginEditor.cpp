#include "PluginEditor.h"
#include <BinaryData.h>

using namespace juce;

DualDissonanceAudioProcessorEditor::DualDissonanceAudioProcessorEditor (DualDissonanceAudioProcessor& p)
    : AudioProcessorEditor (&p), processor (p)
{
    // La ilustración se incrusta dentro del plugin: no depende de archivos externos al instalarlo.
    background = ImageFileFormat::loadFrom (BinaryData::background_png,
                                             (size_t) BinaryData::background_pngSize);

    setLookAndFeel (&lookAndFeel);
    auto setup = [this](Slider& s) {
        s.setSliderStyle(Slider::RotaryHorizontalVerticalDrag);
        s.setTextBoxStyle(Slider::NoTextBox, false, 0, 0);
        s.setLookAndFeel(&lookAndFeel);
        addAndMakeVisible(s);
    };
    setup(downPitch); setup(downMix); setup(masterMix); setup(upPitch); setup(upMix); setup(rate); setup(amount);

    auto label = [this](Label& l) {
        l.setJustificationType(Justification::centred);
        l.setColour(Label::textColourId, Colour(0xffffd7df));
        l.setColour(Label::backgroundColourId, Colour(0xe9000008));
        l.setFont(Font(17.0f, Font::bold));
        addAndMakeVisible(l);
    };
    label(downPitchValue); label(downMixValue); label(masterValue);
    label(upPitchValue); label(upMixValue); label(rateValue); label(amountValue);

    syncButton.setButtonText("FREE / SYNC");
    syncButton.setColour(ToggleButton::textColourId, Colour(0xffffd7df));
    addAndMakeVisible(syncButton);
    divisionBox.addItemList(StringArray {"1/1","1/2","1/4","1/8","1/16","1/32","1/4D","1/8D","1/16D","1/4T","1/8T","1/16T"}, 1);
    addAndMakeVisible(divisionBox);

    auto& state = processor.parameters;
    aDownPitch = std::make_unique<SliderAttachment>(state, "DOWN_PITCH", downPitch);
    aDownMix = std::make_unique<SliderAttachment>(state, "DOWN_MIX", downMix);
    aMaster = std::make_unique<SliderAttachment>(state, "MASTER_MIX", masterMix);
    aUpPitch = std::make_unique<SliderAttachment>(state, "UP_PITCH", upPitch);
    aUpMix = std::make_unique<SliderAttachment>(state, "UP_MIX", upMix);
    aRate = std::make_unique<SliderAttachment>(state, "RATE", rate);
    aAmount = std::make_unique<SliderAttachment>(state, "AMOUNT", amount);
    aSync = std::make_unique<ButtonAttachment>(state, "SYNC", syncButton);
    aDivision = std::make_unique<ComboAttachment>(state, "SYNC_DIVISION", divisionBox);

    auto addListener = [this](Slider& s) { s.onValueChange = [this] { updateReadouts(); repaint(); }; };
    addListener(downPitch); addListener(downMix); addListener(masterMix);
    addListener(upPitch); addListener(upMix); addListener(rate); addListener(amount);
    updateReadouts();
    setSize(1200, 670);
}

void DualDissonanceAudioProcessorEditor::paint (Graphics& g)
{
    g.fillAll(Colour(0xff10070d));
    if (background.isValid())
    {
        g.drawImage(background, getLocalBounds().toFloat(), RectanglePlacement::stretchToFit);
        // Conserva los aros/púas originales. Los discos centrales se recortan
        // de la propia ilustración y giran con cada control interactivo.
        // bakedAngle: ángulo (radianes) que ya tiene el indicador dibujado en la imagen.
        auto drawDial = [this, &g](float sx, float sy, float sourceR, juce::Slider& sl, float bakedAngle)
        {
            const float sc = (float)getWidth() / (float)background.getWidth();
            const float cx = sx * sc, cy = sy * sc, r = sourceR * sc;
            auto crop = background.getClippedImage(juce::Rectangle<int>((int)(sx-sourceR), (int)(sy-sourceR),
                                                                        (int)(sourceR*2), (int)(sourceR*2)));
            juce::Graphics::ScopedSaveState state(g);
            juce::Path circle;
            circle.addEllipse(cx-r, cy-r, 2*r, 2*r);
            g.reduceClipRegion(circle);   // evita que giren las esquinas del recorte
            const float angle = -2.35f + 4.70f * (float)sl.valueToProportionOfLength(sl.getValue());
            g.addTransform(juce::AffineTransform::rotation(angle - bakedAngle, cx, cy));
            g.drawImage(crop, juce::Rectangle<float>(cx-r, cy-r, 2*r, 2*r));
        };
        drawDial(175,386,40,downPitch,0.0f);  drawDial(364,386,40,downMix,0.96f);
        drawDial(842,570,128,masterMix,0.0f); drawDial(1318,386,40,upPitch,0.0f);
        drawDial(1504,386,40,upMix,0.0f);     drawDial(716,810,34,rate,0.0f);
        drawDial(969,810,34,amount,0.0f);
    }
    else {
        g.setColour(Colours::white);
        g.drawFittedText("No se encontró Resources/background.png", getLocalBounds(), Justification::centred, 1);
    }
}

void DualDissonanceAudioProcessorEditor::styleSlider (Slider&, Label&, const String&) {}

void DualDissonanceAudioProcessorEditor::updateReadouts()
{
    downPitchValue.setText(String((int) std::round(downPitch.getValue())) + " cents", dontSendNotification);
    downMixValue.setText(String((int) std::round(downMix.getValue() * 100.0)) + "%", dontSendNotification);
    masterValue.setText(String((int) std::round(masterMix.getValue() * 100.0)) + "%", dontSendNotification);
    upPitchValue.setText("+" + String((int) std::round(upPitch.getValue())) + " cents", dontSendNotification);
    upMixValue.setText(String((int) std::round(upMix.getValue() * 100.0)) + "%", dontSendNotification);
    rateValue.setText(String(rate.getValue(), 2) + " Hz", dontSendNotification);
    amountValue.setText(String((int) std::round(amount.getValue())) + "%", dontSendNotification);
}

void DualDissonanceAudioProcessorEditor::resized()
{
    // Coordenadas normalizadas aproximadas a partir de la composición original.
    auto place = [this](Component& c, float x, float y, float w, float h) {
        c.setBounds((int)(x * getWidth()), (int)(y * getHeight()),
                    (int)(w * getWidth()), (int)(h * getHeight()));
    };
    // Cada control queda centrado en su perilla (píxeles de la imagen 1678 x 937).
    auto dial = [&place](Component& c, float cx, float cy, float r) {
        place(c, (cx-r)/1678.0f, (cy-r)/937.0f, 2*r/1678.0f, 2*r/937.0f);
    };
    dial(downPitch, 175, 386, 62); dial(downMix, 364, 386, 62);
    dial(masterMix, 842, 570, 140);
    dial(upPitch, 1318, 386, 62);  dial(upMix, 1504, 386, 62);
    dial(rate, 716, 810, 58);      dial(amount, 969, 810, 58);

    place(downPitchValue, .056f, .474f, .096f, .042f);
    place(downMixValue,   .169f, .474f, .096f, .042f);
    place(masterValue,    .447f, .680f, .110f, .040f);
    place(upPitchValue,   .737f, .474f, .096f, .042f);
    place(upMixValue,     .850f, .474f, .096f, .042f);
    place(rateValue,      .395f, .968f, .064f, .032f);
    place(amountValue,    .546f, .968f, .064f, .032f);
    place(syncButton,     .015f, .925f, .105f, .040f);
    place(divisionBox,    .125f, .925f, .105f, .040f);
}

DualDissonanceAudioProcessorEditor::~DualDissonanceAudioProcessorEditor()
{
    for (auto* slider : { &downPitch, &downMix, &masterMix, &upPitch, &upMix, &rate, &amount })
        slider->setLookAndFeel(nullptr);
    setLookAndFeel(nullptr);
}
