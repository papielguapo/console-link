#include "PluginEditor.h"
#include "PersonalSignature.h"
using namespace consoleSkin;
void ConsoleLinkAudioProcessorEditor::OutputMeter::paint(juce::Graphics& g)
{
    const auto r = getLocalBounds().toFloat();
    g.setColour(recess); g.fillRoundedRectangle(r, 4);
    g.setColour(edge.withAlpha(0.65f)); g.drawRoundedRectangle(r.reduced(0.5f), 4, 1);
    const float x = 26, width = r.getWidth() - 99;
    const auto pos = [=](float db) { return x + juce::jlimit(0.0f, 1.0f, (db + 60) / 66) * width; };
    for (int section = 0; section < 2; ++section)
    {
        const int base = section == 0 ? 0 : 33;
        g.setColour(muted); g.setFont(font(8, true));
        g.drawText(section == 0 ? "PEAK dBFS" : "RMS / REF -18", 5, base + 1, 150, 10, juce::Justification::centredLeft);
        for (int c = 0; c < 2; ++c)
        {
            const float y = static_cast<float>(base + 14 + c * 12);
            const float db = (section == 0 ? displayPeak : displayRms)[static_cast<size_t>(c)];
            g.setColour(text); g.setFont(font(10, true));
            g.drawText(c == 0 ? "L" : "R", 5, static_cast<int>(y) - 4, 14, 12, juce::Justification::centred);
            g.setColour(juce::Colour(0xff050607)); g.fillRect(x - 1, y - 1, width + 2, 7.0f);
            const float stops[] {-60, -18, -6, 6};
            const juce::Colour colours[] {juce::Colour(0xff79be81), orange, juce::Colour(0xffef6a60)};
            for (int i = 0; i < 3; ++i)
            {
                const float left = pos(stops[i]), right = juce::jmin(pos(db), pos(stops[i + 1]));
                if (right > left) { g.setColour(colours[i]); g.fillRect(left, y, right - left, 5.0f); }
            }
            g.setColour(text.withAlpha(0.5f)); g.fillRect(pos(-18), y - 1, 1.0f, 7.0f);
            g.setColour(text); g.drawText(db <= -60 ? "-inf" : juce::String(db, 1), getWidth() - 70, static_cast<int>(y) - 4, 44, 13, juce::Justification::centredRight);
            if (section == 0)
            {
                g.setColour(processor.hasOutputClipped(c) ? juce::Colour(0xffff635b) : juce::Colour(0xff452927));
                g.fillEllipse(r.getRight() - 17, y - 0.5f, 6, 6);
            }
        }
    }
    g.setFont(font(8, true)); g.setColour(muted);
    for (int tick : {-48, -18, -6, 0})
        g.drawText(juce::String(tick), juce::roundToInt(pos(static_cast<float>(tick))) - 9, 70, 18, 10, juce::Justification::centred);
    g.drawText("CLIP", getWidth() - 27, 1, 25, 10, juce::Justification::centred);
    const float cx = 45, cw = r.getWidth() - 91, cy = 91;
    const float centre = cx + cw * 0.5f, marker = centre + correlation * cw * 0.5f;
    g.drawText("CORR", 5, 85, 32, 13, juce::Justification::centredLeft);
    g.setColour(juce::Colour(0xff050607)); g.fillRoundedRectangle(cx, cy - 3, cw, 6, 2);
    g.setColour(correlation < 0 ? juce::Colour(0xffdf6c62) : juce::Colour(0xff79be81));
    g.fillRect(juce::jmin(centre, marker), cy - 2, juce::jmax(1.0f, std::abs(marker - centre)), 4.0f);
    g.setColour(text); g.fillRect(marker - 1, cy - 4, 2.0f, 8.0f);
    g.setColour(muted); g.fillRect(centre, cy - 4, 1.0f, 8.0f);
    g.drawText("-1", static_cast<int>(cx) - 5, 97, 15, 8, juce::Justification::centred);
    g.drawText("0", static_cast<int>(centre) - 7, 97, 15, 8, juce::Justification::centred);
    g.drawText("+1", static_cast<int>(cx + cw) - 10, 97, 18, 8, juce::Justification::centred);
    g.setFont(font(9, true)); g.drawText(juce::String(correlation, 2), getWidth() - 42, 84, 38, 15, juce::Justification::centredRight);
}
void ConsoleLinkAudioProcessorEditor::HeatDensityMeter::paint(juce::Graphics& g)
{
    const auto frame = getLocalBounds().toFloat().reduced(0.5f);
    g.setColour(juce::Colour(0xff08090a)); g.fillRoundedRectangle(frame, 3);
    g.setColour(edge.withAlpha(0.75f)); g.drawRoundedRectangle(frame, 3, 1);
    const auto bar = frame.reduced(4, 3);
    const float centre = bar.getCentreX();
    const float extent = (bar.getWidth() - 2) * 0.5f;
    constexpr int segments = 16;
    const float step = extent / segments;
    const float amount = juce::jlimit(0.0f, 1.0f, activity);
    for (int i = 0; i < segments; ++i)
    {
        const float illumination = juce::jlimit(0.0f, 1.0f, amount * segments - static_cast<float>(i));
        const auto lit = juce::Colour(0xffffd18a).interpolatedWith(orange, static_cast<float>(i) / segments);
        g.setColour(juce::Colour(0xff27241e).interpolatedWith(lit, illumination));
        const float distance = 1 + static_cast<float>(i) * step;
        const float width = juce::jmax(0.5f, step - 0.8f);
        g.fillRect(centre + distance, bar.getY(), width, bar.getHeight());
        g.fillRect(centre - distance - width, bar.getY(), width, bar.getHeight());
    }
    g.setColour(amount > 0 ? juce::Colour(0xffffdfaa) : muted.withAlpha(0.35f));
    g.fillRect(centre - 0.5f, bar.getY(), 1.0f, bar.getHeight());
}
void ConsoleLinkAudioProcessorEditor::OutputMeter::tick()
{
    const auto sequence = processor.getMeterSequence();
    const auto now = juce::Time::getMillisecondCounter();
    if (sequence != lastSequence)
    {
        lastSequence = sequence; lastActivity = now;
        displayRms = {processor.getOutputRmsDb(0), processor.getOutputRmsDb(1)};
        displayPeak = {processor.getOutputPeakDb(0), processor.getOutputPeakDb(1)};
        correlation = processor.getOutputRmsDb() > -60 ? processor.getStereoCorrelation() : 0;
    }
    else if (now - lastActivity > processor.getMeterIdleThresholdMs())
    {
        for (auto& db : displayRms) db = juce::jmax(-60.0f, db - 1.0f);
        for (auto& db : displayPeak) db = juce::jmax(-60.0f, db - 1.0f);
        correlation *= 0.9f;
    }
    repaint();
}
void ConsoleLinkAudioProcessorEditor::OutputMeter::mouseDown(const juce::MouseEvent& event)
{
    if (event.position.x >= static_cast<float>(getWidth() - 27)) processor.resetOutputClip(event.position.y < 24 ? 0 : 1);
    repaint();
}
ConsoleLinkAudioProcessorEditor::ConsoleLinkAudioProcessorEditor(ConsoleLinkAudioProcessor& p)
    : AudioProcessorEditor(&p), meter(p), processor(p)
{
    const int savedWidth = processor.getEditorWidth();
    setLookAndFeel(&look);
    canvas.setInterceptsMouseClicks(false, true); addAndMakeVisible(canvas);
    mode.addItemList({ "Channel", "Buss" }, 1);
    channelId.setComponentID("channelId");
    for (int i = 1; i <= 32; ++i) channelId.addItem(juce::String(i).paddedLeft('0', 2), i);
    group.addItem("Off", 1);
    for (int i = 1; i <= 8; ++i) group.addItem(juce::String(i), i + 1);
    quality.addItemList({ "Off / Native", "2-point linear", "6-point Hermite", "16-point sinc", "24-point sinc", "32-point sinc", "64-point sinc", "128-point sinc", "256-point sinc", "512-point sinc" }, 1);
    for (auto* combo : { &mode, &channelId, &group, &quality })
    {
        combo->setScrollWheelEnabled(true);
        combo->setJustificationType(juce::Justification::centred); canvas.addAndMakeVisible(combo);
    }
    for (auto* knob : { &trim, &tolerance, &heatDrive, &heatTone })
    {
        knob->setLookAndFeel(&look);
        knob->setColour(juce::Slider::textBoxBackgroundColourId, recess);
        knob->setColour(juce::Slider::textBoxOutlineColourId, recess);
        knob->setColour(juce::Slider::textBoxTextColourId, text);
        knob->setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
        knob->setTextBoxStyle(juce::Slider::TextBoxBelow, false, 88, 20);
        knob->setTextValueSuffix(knob == &tolerance ? " %" : (knob == &heatDrive || knob == &heatTone ? "" : " dB"));
        knob->setDoubleClickReturnValue(true, knob == &tolerance ? 100.0 : 0.0);
        knob->setNumDecimalPlacesToDisplay(1);
        knob->setVelocityModeParameters(0.35, 1, 0, true,
            static_cast<juce::ModifierKeys::Flags>(juce::ModifierKeys::shiftModifier | juce::ModifierKeys::ctrlModifier));
        knob->setRotaryParameters(juce::MathConstants<float>::pi * 1.25f, juce::MathConstants<float>::pi * 2.75f, true);
        canvas.addAndMakeVisible(knob);
    }
    const auto label = [this](juce::Label& l, const char* v) {
        l.setText(v, juce::dontSendNotification); l.setFont(font(12, true));
        l.setColour(juce::Label::textColourId, muted); l.setJustificationType(juce::Justification::centred); canvas.addAndMakeVisible(l);
    };
    label(modeLabel, "MODE"); label(idLabel, "CHANNEL ID"); label(groupLabel, "VCA GROUP");
    label(heatDriveLabel, "DRIVE"); label(heatToneLabel, "TONE");
    heatAutoGain.setComponentID("heatAutoGain");
    label(trimLabel, "TRIM");
    label(toleranceLabel, "TOLERANCE"); label(qualityLabel, "RESAMPLING");
    const std::array<juce::ToggleButton*, 12> buttons { &bypassAll, &lrLink, &phase, &delta, &hpf, &slew, &cross, &mono, &follow, &heatBypass, &heatExclude, &heatAutoGain };
    constexpr std::array<const char*, 12> keys { "bypassAll", "lrLink", "phaseInvert", "delta", "hpf22", "slew", "crosstalk", "mono", "followTolerance", "heatBypass", "heatExclude", "heatAutoGain" };
    for (size_t i = 0; i < buttons.size(); ++i)
    {
        canvas.addAndMakeVisible(buttons[i]); buttonAttachments[i] = std::make_unique<ButtonAttachment>(processor.apvts, keys[i], *buttons[i]);
    }
    randomise.setColour(juce::TextButton::buttonColourId, panel);
    randomise.setColour(juce::TextButton::textColourOffId, muted);
    randomise.onClick = [this] { processor.randomiseChannelId(); };
    canvas.addAndMakeVisible(randomise); canvas.addAndMakeVisible(meter);
    canvas.addAndMakeVisible(globalTolerance); canvas.addAndMakeVisible(effectiveLabel);
    label(globalToleranceLabel, "TOLERANCE LINKED");
    globalTolerance.setLookAndFeel(&look); globalTolerance.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    globalTolerance.setRotaryParameters(juce::MathConstants<float>::pi * 1.25f, juce::MathConstants<float>::pi * 2.75f, true);
    globalTolerance.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 88, 20);
    globalTolerance.setTextValueSuffix(" %"); globalTolerance.setNumDecimalPlacesToDisplay(1);
    globalTolerance.setDoubleClickReturnValue(true, 100);
    globalTolerance.setColour(juce::Slider::trackColourId, orange);
    globalTolerance.setColour(juce::Slider::thumbColourId, text);
    globalTolerance.setVelocityModeParameters(0.35, 1, 0, true, static_cast<juce::ModifierKeys::Flags>(juce::ModifierKeys::shiftModifier | juce::ModifierKeys::ctrlModifier));
    effectiveLabel.setFont(font(14, true)); effectiveLabel.setJustificationType(juce::Justification::centred);
    effectiveLabel.setColour(juce::Label::backgroundColourId, recess); effectiveLabel.setColour(juce::Label::textColourId, orange);
    effectiveLabel.setInterceptsMouseClicks(false, false);
    canvas.addAndMakeVisible(heatMeter);
    label(heatGainLabel, "AG 0.0 dB"); heatGainLabel.setFont(font(9, true));
    heatGainLabel.setTooltip("Compensacion RMS de HEAT, comun para L/R. No modifica Trim ni garantiza igualdad LUFS.");
    heatAutoGain.setTooltip("Compensa el RMS de HEAT en cada Channel: detector 400 ms, ajuste suave, limite +/-12 dB. No cambia Trim ni el balance L/R.");
    heatMeter.setTooltip("Actividad HEAT: residual sin ganancia limpia ni DC, escala logaritmica. Tono/fase tambien pueden contribuir. No es THD.");
    heatExclude.setTooltip("Excluye solo HEAT de esta pista; mantiene VCA, Tolerance y utilidades.");
    heatBypass.setTooltip("Bypass HEAT en todos los Channel del grupo. HEAT es 1x / cero latencia.");
    auto& state = processor.apvts;
    heatDriveAttachment = std::make_unique<SliderAttachment>(state, "heatDrive", heatDrive);
    heatToneAttachment = std::make_unique<SliderAttachment>(state, "heatTone", heatTone);
    modeAttachment = std::make_unique<ComboAttachment>(state, "mode", mode);
    idAttachment = std::make_unique<ComboAttachment>(state, "channelId", channelId);
    groupAttachment = std::make_unique<ComboAttachment>(state, "vcaGroup", group);
    qualityAttachment = std::make_unique<ComboAttachment>(state, "resamplingQuality", quality);
    trimAttachment = std::make_unique<SliderAttachment>(state, "localTrim", trim);
    globalToleranceAttachment = std::make_unique<SliderAttachment>(state, "globalTolerance", globalTolerance);
    toleranceAttachment = std::make_unique<SliderAttachment>(state, "tolerance", tolerance);
    mode.onChange = [this] { updateMode(); }; group.onChange = [this] { repaint(); };
    mode.setTooltip("Channel antes del saturador de pista; Buss al principio del Master.");
    group.setTooltip("Mismo grupo en las pistas y un solo Buss controlador.");
    trim.setTooltip("Ganancia limpia. Doble clic: 0 dB. Shift/Ctrl: ajuste fino.");
    tolerance.setTooltip("0-200%: microganancia y dos etapas RC de fase minima, sin all-pass decorrelador. Doble clic: 100%.");
    lrLink.setTooltip("ON: misma firma L/R. OFF: semilla R = ID + 32.");
    phase.setTooltip("Invierte la polaridad con rampa de 5 ms.");
    delta.setTooltip("Escucha wet - dry. El dry es la entrada original de esta instancia.");
    bypassAll.setTooltip("A/B de todas las instancias CONSOLE LINK del grupo. No controla el saturador externo.");
    randomise.setTooltip("Asigna un ID libre en el grupo.");
    follow.setTooltip("ON sigue Tolerance del Buss. Sin Buss usa el ajuste local. OFF recupera el porcentaje local guardado.");
    globalTolerance.setTooltip("Tolerance global 0-200%. Solo modifica los Channel en FOLLOW no bloqueados. Doble clic: 100%.");
    randomise.setTooltip("Busca un ID diferente y libre dentro del grupo. No cambia si todos estan ocupados.");
    setResizable(true, true); setResizeLimits(118, 240, 900, 2530);
    getConstrainer()->setFixedAspectRatio(260.0 / 488.0);
    const int width = savedWidth;
    setSize(width, juce::roundToInt(static_cast<double>(width) * 488.0 / 260.0));
    quality.setTooltip("Tu FL Resampling Quality: Off = 0 muestras; activo = 553 muestras. Cambia Off/On con el transporte parado.");
    updateMode(); timerCallback(); startTimerHz(30);
}
ConsoleLinkAudioProcessorEditor::~ConsoleLinkAudioProcessorEditor()
{
    stopTimer(); setLookAndFeel(nullptr);
}

void ConsoleLinkAudioProcessorEditor::updateMode()
{
    buss = processor.apvts.getRawParameterValue("mode")->load() > 0.5f;
    const auto visible = [](bool show, std::initializer_list<juce::Component*> components) {
        for (auto* component : components) component->setVisible(show);
    };
    visible(!buss, { &channelId, &idLabel, &randomise, &lrLink, &tolerance, &toleranceLabel, &phase, &follow, &heatExclude, &heatGainLabel });
    visible(buss, { &bypassAll, &hpf, &slew, &cross, &mono, &quality, &qualityLabel, &globalTolerance, &globalToleranceLabel, &heatDrive, &heatTone, &heatDriveLabel, &heatToneLabel, &heatBypass, &heatAutoGain });
    idLabel.setColour(juce::Label::textColourId, orange);
    const bool conflict = buss && processor.hasMasterConflict();
    bypassAll.setEnabled(!conflict);
    trim.setVisible(!buss); trimLabel.setVisible(!buss);
    getConstrainer()->setFixedAspectRatio(260.0 / designHeight());
    setSize(getWidth(), juce::roundToInt(getWidth() * static_cast<double>(designHeight()) / 260));
    resized(); repaint();
}
void ConsoleLinkAudioProcessorEditor::timerCallback()
{
    useSoftwareRenderer();
    if (buss != (processor.apvts.getRawParameterValue("mode")->load() > 0.5f)) updateMode();
    const bool conflict = buss && processor.hasMasterConflict();
    bypassAll.setEnabled(!conflict);
    const bool frozen = processor.apvts.getRawParameterValue("channelLock")->load() > 0.5f;
    const bool remote = processor.isFollowingTolerance();
    tolerance.setEnabled(!frozen && !remote);
    follow.setEnabled(!frozen); randomise.setEnabled(!frozen); channelId.setEnabled(!frozen); lrLink.setEnabled(!frozen);
    tolerance.getProperties().set("effectiveValue", processor.getEffectiveTolerance());
    tolerance.getProperties().set("remote", remote || frozen);
    tolerance.repaint(); // Follow the effective Buss value even while locally disabled.
    effectiveLabel.setVisible(!buss && (remote || frozen));
    effectiveLabel.setText(juce::String(processor.getEffectiveTolerance(), 1) + " %", juce::dontSendNotification);
    qualityLabel.setText("QUALITY", juce::dontSendNotification);
    globalTolerance.setEnabled(!conflict && group.getSelectedId() > 1);
    heatDrive.setEnabled(!conflict && group.getSelectedId() > 1); heatTone.setEnabled(!conflict && group.getSelectedId() > 1);
    heatBypass.setEnabled(!conflict && group.getSelectedId() > 1);
    heatAutoGain.setEnabled(!conflict && group.getSelectedId() > 1);
    const float gainDb = processor.getHeatAutoGainDb();
    heatGainLabel.setText("AG " + juce::String(gainDb > 0.05f ? "+" : "") + juce::String(gainDb, 1) + " dB", juce::dontSendNotification);
    heatGainLabel.setColour(juce::Label::textColourId, std::abs(gainDb) > 0.05f ? orange : muted);
    heatMeter.activity = processor.getHeatActivity();
    if (!buss && processor.getOutputRmsDb() <= -60) heatMeter.activity = 0;
    heatMeter.repaint();
    meter.tick();
    const auto status = processor.getLinkStatus();
    if (status != lastStatus) { lastStatus = status; repaint(); }
}
void ConsoleLinkAudioProcessorEditor::useSoftwareRenderer()
{
   #if JUCE_WINDOWS
    if (auto* peer = getPeer())
        if (peer->getCurrentRenderingEngine() != 0) peer->setCurrentRenderingEngine(0);
   #endif
}
void ConsoleLinkAudioProcessorEditor::parentHierarchyChanged()
{
    useSoftwareRenderer();
}
void ConsoleLinkAudioProcessorEditor::mouseDown(const juce::MouseEvent& event)
{
    if (event.mods.isPopupMenu()) showSetupMenu();
}
void ConsoleLinkAudioProcessorEditor::setParameter(const char* id, float value)
{
    auto* p = processor.apvts.getParameter(id); p->beginChangeGesture(); p->setValueNotifyingHost(p->convertTo0to1(value)); p->endChangeGesture();
}
void ConsoleLinkAudioProcessorEditor::showSetupMenu()
{
    juce::PopupMenu menu;
    const bool locked = processor.apvts.getRawParameterValue("channelLock")->load() > 0.5f;
    if (buss)
    {
        menu.addSectionHeader("GROUP SETUP");
        menu.addItem(1, "Preparar grupo: IDs libres + FOLLOW", !processor.hasMasterConflict() && group.getSelectedId() > 1);
        menu.addItem(2, "Redistribuir IDs (respetar bloqueados)", !processor.hasMasterConflict() && group.getSelectedId() > 1);
        menu.addItem(3, "Deshacer ultimo ajuste de grupo", processor.canUndoGroupSetup());
        const float legacyTrim = processor.apvts.getRawParameterValue("localTrim")->load();
        if (std::abs(legacyTrim) > 0.01f) menu.addItem(30, "Restablecer Trim heredado (" + juce::String(legacyTrim, 1) + " dB) a 0 dB");
    }
    menu.addSectionHeader(buss ? "GLOBAL TOLERANCE" : "LOCAL TOLERANCE");
    menu.addItem(10, "0%: sin microtolerancias", buss || !locked);
    menu.addItem(11, "50%", buss || !locked); menu.addItem(12, "100%", buss || !locked);
    menu.addItem(13, "A/B solo Tolerance (bypass)", true, processor.apvts.getRawParameterValue("toleranceBypass")->load() > 0.5f);
    menu.addItem(14, "Compensar nivel de comparacion (+/-3 dB)", true, processor.apvts.getRawParameterValue("autoLevel")->load() > 0.5f);
    if (!buss)
    {
        menu.addItem(15, "Bloquear pista / congelar Tolerance", true, locked);
        menu.addSectionHeader("DIFERENCIA L/R");
        for (int i = 0; i < 4; ++i)
        {
            constexpr int amounts[] {0, 25, 50, 100};
            menu.addItem(20 + i, juce::String(amounts[i]) + "%", !locked, static_cast<int>(processor.apvts.getRawParameterValue("stereoDifference")->load()) == amounts[i]);
        }
    }
    else menu.addSectionHeader("CORRELACION L/R: " + juce::String(processor.getStereoCorrelation(), 2));
    juce::PopupMenu zoom;
    constexpr int widths[] {130, 168, 260, 360, 540};
    for (int i = 0; i < 5; ++i)
        zoom.addItem(100 + i, juce::String(widths[i]) + " x " + juce::String(juce::roundToInt(widths[i] * static_cast<double>(designHeight()) / 260.0)), true, std::abs(getWidth() - widths[i]) < 3);
    menu.addSeparator(); menu.addSubMenu("Tamano / Zoom", zoom);
    juce::Component::SafePointer<ConsoleLinkAudioProcessorEditor> safe(this);
    menu.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(this).withMousePosition(), [safe](int action) {
        if (safe == nullptr || action == 0) return;
        if (action >= 100 && action <= 104)
        {
            constexpr int sizes[] {130, 168, 260, 360, 540};
            safe->setSize(sizes[action - 100], juce::roundToInt(sizes[action - 100] * static_cast<double>(safe->designHeight()) / 260.0));
            return;
        }
        if (action == 1 || action == 2) safe->processor.prepareGroup(action == 1);
        if (action == 3) safe->processor.undoGroupSetup();
        if (action == 30) safe->setParameter("localTrim", 0);
        if (action >= 10 && action <= 12)
        {
            constexpr float amounts[] {0, 50, 100};
            if (!safe->buss) safe->setParameter("followTolerance", 0);
            safe->setParameter(safe->buss ? "globalTolerance" : "tolerance", amounts[action - 10]);
        }
        if (action == 13) safe->setParameter("toleranceBypass", safe->processor.apvts.getRawParameterValue("toleranceBypass")->load() > 0.5f ? 0.0f : 1.0f);
        if (action == 15) safe->setParameter("channelLock", safe->processor.apvts.getRawParameterValue("channelLock")->load() > 0.5f ? 0.0f : 1.0f);
        if (action == 14) safe->setParameter("autoLevel", safe->processor.apvts.getRawParameterValue("autoLevel")->load() > 0.5f ? 0.0f : 1.0f);
        if (action >= 20 && action <= 23) { constexpr float amounts[] {0, 25, 50, 100}; safe->setParameter("stereoDifference", amounts[action - 20]); }
        safe->timerCallback();
    });
}
void ConsoleLinkAudioProcessorEditor::paint(juce::Graphics& g)
{
    const float factor = static_cast<float>(getWidth()) / 260;
    g.addTransform(juce::AffineTransform::scale(factor));
    const float height = static_cast<float>(designHeight());
    metalPanel(g, { 0, 0, 260, height });
    g.setGradientFill(juce::ColourGradient(juce::Colour(0xffa4a7aa), 0, 0, juce::Colour(0xff36383c), 260, height, false));
    g.drawRoundedRectangle(2, 2, 256, height - 4, 10, 2);
    for (const auto& point : { juce::Point<float>(9, 9), {251, 9}, {9, height - 9}, {251, height - 9} })
        g.drawImage(artwork().getClippedImage({40, 40, 80, 80}), {point.x - 5, point.y - 5, 10, 10});
    g.setColour(juce::Colours::black.withAlpha(0.8f)); g.setFont(font(21, true));
    g.drawText("CONSOLE LINK", 17, 15, 226, 27, juce::Justification::centred);
    g.setColour(text); g.drawText("CONSOLE LINK", 17, 14, 226, 27, juce::Justification::centred);
    g.setColour(groupColour(group.getSelectedId() - 1)); g.fillRoundedRectangle(163, 50, 3, 16, 1);
    g.setColour(muted); g.setFont(font(11, true)); g.drawText("VCA", 132, 50, 29, 17, juce::Justification::centred);
    const auto status = processor.getLinkStatus();
    g.setColour(processor.hasMasterConflict() || processor.hasDuplicateChannelId() ? orange : muted); g.setFont(font(10, true));
    g.drawText(status, 15, 72, 230, 14, juce::Justification::centred);
    if (buss)
    {
        metalPanel(g, {12, 90, 236, 156});
        metalPanel(g, {12, 254, 236, 184});
        metalPanel(g, {12, 446, 236, 58});
        g.setColour(orange); g.setFont(font(11, true));
        g.drawText("HEAT", 22, 259, 216, 16, juce::Justification::centred);

    }
    else
    {
        metalPanel(g, {12, 90, 236, 128});
        metalPanel(g, {12, 226, 236, 212});
        metalPanel(g, {12, 446, 236, 58});
        g.setColour(orange); g.setFont(font(11, true));
        g.drawText("HEAT", 22, 394, 216, 16, juce::Justification::centred);
        g.setColour(muted);
        g.setFont(font(10, true));
        g.drawText("1X NATIVE / 0 LATENCY", 20, 632, 220, 16, juce::Justification::centred);
    }
    sv::drawPersonalSignature(g, {72, height - 24, 116, 15}, text.withAlpha(0.85f));
}
void ConsoleLinkAudioProcessorEditor::resized()
{
    const float factor = static_cast<float>(getWidth()) / 260;
    canvas.setBounds(0, 0, 260, designHeight()); canvas.setTransform(juce::AffineTransform::scale(factor));
    processor.setEditorWidth(getWidth());
    modeLabel.setVisible(false); groupLabel.setVisible(false);
    mode.setBounds(16, 47, 111, 23); group.setBounds(173, 47, 71, 23);
    constexpr int buttonWidth = 72, buttonHeight = 24;
    idLabel.setBounds(18, 104, 125, 17); channelId.setBounds(22, 127, 110, 81); randomise.setBounds(156, 135, buttonWidth, buttonHeight);
    lrLink.setBounds(156, 184, buttonWidth, buttonHeight);
    toleranceLabel.setBounds(18, 234, 106, 19); trimLabel.setBounds(136, 234, 106, 19);
    tolerance.setBounds(19, 258, 104, 114); trim.setBounds(137, 258, 104, 114);
    phase.setBounds(18, 463, buttonWidth, buttonHeight); delta.setBounds(94, 463, buttonWidth, buttonHeight); heatExclude.setBounds(170, 463, buttonWidth, buttonHeight);
    heatExclude.setButtonText("BYPASS");
    meter.setBounds(14, 512, 232, 108);
    effectiveLabel.setBounds(27, 352, 88, 20);
    follow.setBounds(14, 656, 232, 26);
    heatMeter.setBounds(22, 416, 216, 14);
    heatGainLabel.setBounds(158, 394, 80, 16);
    if (buss)
    {
        qualityLabel.setBounds(14, 629, 76, 18); quality.setBounds(92, 626, 152, 24);
        heatAutoGain.setBounds(170, 256, buttonWidth, buttonHeight);
        heatDriveLabel.setBounds(18, 282, 106, 16); heatToneLabel.setBounds(136, 282, 106, 16);
        heatDrive.setBounds(19, 298, 104, 114); heatTone.setBounds(137, 298, 104, 114);
        globalToleranceLabel.setBounds(22, 96, 216, 19);
        globalToleranceLabel.setFont(font(12, true));
        globalTolerance.setBounds(78, 118, 104, 114);
        hpf.setBounds(18, 451, buttonWidth, buttonHeight); slew.setBounds(94, 451, buttonWidth, buttonHeight); cross.setBounds(170, 451, buttonWidth, buttonHeight);
        cross.setButtonText("X-TALK");
        mono.setBounds(18, 477, buttonWidth, buttonHeight); delta.setBounds(94, 477, buttonWidth, buttonHeight); heatBypass.setBounds(170, 477, buttonWidth, buttonHeight);
        bypassAll.setBounds(14, 656, 232, 26);
    }
}
