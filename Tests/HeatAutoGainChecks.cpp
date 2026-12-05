#include "PluginProcessor.h"
#include <cmath>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <stdexcept>
#include <vector>
#include <chrono>

namespace {
void check(bool ok, const char* message) { if (!ok) throw std::runtime_error(message); }
void set(ConsoleLinkAudioProcessor& p, const char* id, float v)
{
    auto* a = p.apvts.getParameter(id); check(a != nullptr, "parameter exists");
    a->setValueNotifyingHost(a->convertTo0to1(v));
}
struct Energy {
    double xx = 0, sum = 0; int count = 0;
    void add(float x) { xx += static_cast<double>(x) * x; sum += x; ++count; }
    double power() const { return (xx - sum * sum / count) / count; }
};
std::vector<float> render(int blockSize, bool compensate)
{
    flheat::NativeHeat h; h.prepare(48000);
    std::vector<float> out(48000 * 3);
    for (size_t pos = 0; pos < out.size();)
    {
        h.beginBlock(-10, 7, false, compensate);
        const auto end = juce::jmin(out.size(), pos + static_cast<size_t>(blockSize));
        for (; pos < end; ++pos)
        {
            h.beginSample();
            const float x = 0.1f * static_cast<float>(std::sin(0.13 * static_cast<double>(pos)));
            out[pos] = h.tick(0, x);
            (void) h.tick(1, x * 0.25f);
        }
    }
    return out;
}
void safety()
{
    const auto reference = render(256, true);
    for (int block : {1, 17, 64, 1024, 8192})
        check(render(block, true) == reference, "Auto Gain independent of block partition");
    flheat::NativeHeat stereoRaw, stereoAuto;
    stereoRaw.prepare(48000); stereoAuto.prepare(48000);
    stereoRaw.beginBlock(10, -5, false); stereoAuto.beginBlock(10, -5, false, true);
    for (int n = 0; n < 96000; ++n)
    {
        stereoRaw.beginSample(); stereoAuto.beginSample();
        const float x = 0.1f * static_cast<float>(std::sin(0.13 * n));
        const float l = stereoRaw.tick(0, x), r = stereoRaw.tick(1, x * 0.25f);
        const float a = stereoAuto.tick(0, x), b = stereoAuto.tick(1, x * 0.25f);
        if (n > 1000) check(std::abs(a * r - b * l) < 1.0e-8f, "unequal stereo lanes receive the same correction");
    }
    flheat::NativeHeat h; h.prepare(48000); h.beginBlock(10, -10, false, true);
    for (int n = 0; n < 96000; ++n)
    {
        h.beginSample();
        check(std::isfinite(h.tick(0, 1.0e-8f)), "low-level finite");
        (void) h.tick(1, 0);
    }
    check(std::abs(h.autoGainDb()) < 0.001f, "silence gate never lifts noise floor");
    h.prepare(48000); h.beginBlock(-10, 10, false, true);
    for (int n = 0; n < 240000; ++n)
    {
        h.beginSample(); const float x = 0.1f * static_cast<float>(std::sin(0.13 * n));
        const float l = h.tick(0, x), r = h.tick(1, x);
        check(l == r, "common stereo gain preserves identical L/R");
        check(std::abs(h.autoGainDb()) <= 12.001f, "bounded correction");
    }
    h.beginBlock(-10, 10, true, true);
    for (int n = 0; n < 512; ++n)
    {
        h.beginSample(); const float y = h.tick(0, 0.1f); (void) h.tick(1, 0.1f);
        if (n > 240) check(y == 0.1f, "bypass removes HEAT and compensation exactly");
    }
    h.beginBlock(0, 10, false, true);
    for (int n = 0; n < 2048; ++n)
    {
        h.beginSample(); const float y = h.tick(0, 0.1f); (void) h.tick(1, 0.1f);
        if (n > 1000) check(y == 0.1f, "Drive zero is unity after parameter ramp");
    }
}
void integration()
{
    juce::SharedResourcePointer<GlobalVcaState> global;
    ConsoleLinkAudioProcessor master, channel;
    set(master, "mode", 1); set(master, "vcaGroup", 8); set(master, "heatDrive", -10); set(master, "heatTone", 10);
    set(channel, "vcaGroup", 8); set(channel, "followTolerance", 0); set(channel, "tolerance", 0);
    check(global->groupHeatAutoGain[7].load(), "Auto Gain published before Buss processes");
    channel.prepareToPlay(48000, 256);
    juce::AudioBuffer<float> b(2, 256); juce::MidiBuffer midi;
    for (int block = 0; block < 1000; ++block)
    {
        for (int n = 0; n < 256; ++n)
            for (int c = 0; c < 2; ++c)
                b.setSample(c, n, 0.1f * static_cast<float>(std::sin(0.13 * (block * 256 + n))));
        channel.processBlock(b, midi);
    }
    check(std::abs(channel.getHeatAutoGainDb()) > 0.1f, "Channel displays applied compensation");
    check(channel.apvts.getRawParameterValue("localTrim")->load() == 0, "Auto Gain leaves Trim unchanged");
    check(channel.getLatencySamples() == 0, "no added latency");
    juce::MemoryBlock state; master.getStateInformation(state);
    set(master, "heatAutoGain", 0);
    check(!global->groupHeatAutoGain[7].load(), "automation immediately publishes OFF");
    master.setStateInformation(state.getData(), static_cast<int>(state.getSize()));
    check(global->groupHeatAutoGain[7].load(), "state restore immediately publishes ON");
    auto tree = master.apvts.copyState(); tree.removeChild(tree.getChildWithProperty("id", "heatAutoGain"), nullptr);
    juce::MemoryBlock legacy; auto xml = tree.createXml(); juce::AudioProcessor::copyXmlToBinary(*xml, legacy);
    master.setStateInformation(legacy.getData(), static_cast<int>(legacy.getSize()));
    check(!global->groupHeatAutoGain[7].load(), "legacy sessions keep original HEAT level");
    set(master, "vcaGroup", 0);
    check(!global->groupHeatAutoGain[7].load(), "owner cleanup clears Auto Gain");
}
void broadband()
{
    flheat::NativeHeat h; h.prepare(48000); h.beginBlock(10, -7, false, true);
    Energy input, output; uint32_t seed = 42;
    for (int n = 0; n < 288000; ++n)
    {
        seed = seed * 1664525u + 1013904223u;
        const float noise = static_cast<float>(static_cast<double>(seed) / 4294967296.0 - 0.5);
        const float x = 0.05f * noise + 0.08f * static_cast<float>(std::sin(0.013 * n));
        h.beginSample(); const float y = h.tick(0, x); (void) h.tick(1, x);
        if (n >= 240000) { input.add(x); output.add(y); }
    }
    check(std::abs(10 * std::log10(output.power() / input.power())) < 0.10, "broadband RMS compensation");
    // Disabling only Auto Gain must withdraw the gain smoothly, while HEAT remains on.
    const float oldDb = h.autoGainDb(); h.beginBlock(10, -7, false, false);
    h.beginSample(); (void) h.tick(0, 0.1f); (void) h.tick(1, 0.1f);
    check(std::abs(h.autoGainDb() - oldDb) < 0.10f, "toggle begins with a smooth gain ramp");
    for (int n = 0; n < 512; ++n) { h.beginSample(); (void) h.tick(0, 0.1f); (void) h.tick(1, 0.1f); }
    check(h.autoGainDb() == 0, "Auto Gain OFF is unity correction");
}
void benchmark()
{
    float data[256];
    for (int n = 0; n < 256; ++n) data[n] = 0.1f * static_cast<float>(std::sin(0.13 * n));
    volatile double sink = 0;
    for (int pass = 0; pass < 3; ++pass)
        for (bool enabled : {false, true})
        {
            flheat::NativeHeat h; h.prepare(48000);
            const auto start = std::chrono::steady_clock::now();
            for (int block = 0; block < 6000; ++block)
            {
                h.beginBlock(6, 2, false, enabled);
                for (int n = 0; n < 256; ++n) { h.beginSample(); sink += h.tick(0, data[n]); sink += h.tick(1, data[n]); }
            }
            const double seconds = std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count();
            std::cout << "benchmark," << pass << ',' << enabled << ',' << seconds << '\n';
        }
    check(std::isfinite(sink), "benchmark finite");
}
}
int main(int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI gui;
    try {
        if (argc > 1 && juce::String(argv[1]) == "--bench") { benchmark(); return 0; }
        safety(); integration(); broadband();
        std::ofstream csv;
        if (argc > 1) { csv.open(argv[1]); check(csv.good(), "open CSV"); }
        if (csv.is_open()) csv << "sample_rate,drive,tone,input_peak_dbfs,frequency_hz,raw_rms_change_db,compensated_rms_change_db,applied_gain_db\n";
        double lowest = 100, highest = -100, worst = 0; int cases = 0;
        for (double rate : {44100.0, 48000.0, 96000.0})
            for (float drive : {-10.0f, -6.0f, 0.0f, 6.0f, 10.0f})
                for (float tone : {-10.0f, 0.0f, 10.0f})
                    for (float db : {-36.0f, -18.0f, -6.0f})
                        for (double freq : {100.0, 1000.0, 10000.0})
                        {
                            flheat::NativeHeat raw, ag; raw.prepare(rate); ag.prepare(rate);
                            Energy input, before, after;
                            const float amplitude = juce::Decibels::decibelsToGain(db);
                            const int length = static_cast<int>(rate * 6);
                            for (int n = 0; n < length; ++n)
                            {
                                if (n % 256 == 0) { raw.beginBlock(drive, tone, false); ag.beginBlock(drive, tone, false, true); }
                                raw.beginSample(); ag.beginSample();
                                const float x = amplitude * static_cast<float>(std::sin(juce::MathConstants<double>::twoPi * freq * n / rate));
                                const float r = raw.tick(0, x), y = ag.tick(0, x);
                                (void) raw.tick(1, x); (void) ag.tick(1, x);
                                check(std::isfinite(y), "finite grid output");
                                // Measure the total stereo AC RMS, not only the fundamental.
                                if (n >= length - static_cast<int>(rate))
                                {
                                    input.add(x); before.add(r); after.add(y);
                                }
                            }
                            const double rdb = 10 * std::log10(before.power() / input.power());
                            const double adb = 10 * std::log10(after.power() / input.power());
                            lowest = juce::jmin(lowest, rdb); highest = juce::jmax(highest, rdb); worst = juce::jmax(worst, std::abs(adb)); ++cases;
                            if (csv.is_open()) csv << std::setprecision(10) << rate << ',' << drive << ',' << tone << ',' << db << ',' << freq << ',' << rdb << ',' << adb << ',' << ag.autoGainDb() << '\n';
                        }
        std::cout << "Raw HEAT RMS range: " << lowest << " to " << highest << " dB\n"
                  << cases << " cases; worst settled RMS difference: " << worst << " dB\n";
        check(worst < 0.10, "settled RMS within 0.10 dB across grid");
        std::cout << "PASS: stereo, silence gate, bypass, zero Drive, block invariance, state and group publication\n";
        return 0;
    } catch (const std::exception& e) { std::cerr << "FAIL: " << e.what() << '\n'; return 1; }
}

