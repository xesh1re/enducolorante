// Pruebas de la Fase 1 (fundación). Usan el PluginProcessor REAL de JUCE (sin ventana ni dispositivo de audio).
//   - bus estéreo, parámetros (ids, rangos, valores por defecto, textos), automatización durante el audio
//   - paso de audio intacto, ganancia OUTPUT suavizada, varios sample rates y tamaños de bloque
//   - sin reservas de memoria en processBlock, sin NaN, denormals
//   - guardar / restaurar estado, estado dañado o ajeno
#include <atomic>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <new>
#include <random>
#include "PluginProcessor.h"

// --- contador de reservas de memoria (solo cuenta cuando se activa; sirve para verificar processBlock)
static std::atomic<bool> g_count { false };
static std::atomic<long> g_allocs { 0 };
void* operator new (std::size_t n)   { if (g_count.load()) ++g_allocs; if (auto* p = std::malloc (n ? n : 1)) return p; throw std::bad_alloc(); }
void* operator new[] (std::size_t n) { if (g_count.load()) ++g_allocs; if (auto* p = std::malloc (n ? n : 1)) return p; throw std::bad_alloc(); }
void operator delete (void* p) noexcept { std::free (p); }
void operator delete[] (void* p) noexcept { std::free (p); }
void operator delete (void* p, std::size_t) noexcept { std::free (p); }
void operator delete[] (void* p, std::size_t) noexcept { std::free (p); }

static int failures = 0;
#define CHECK(c) do { if (! (c)) { std::printf ("FALLO %s:%d  %s\n", __FILE__, __LINE__, #c); ++failures; } } while (0)

using enducolorante::PluginProcessor;
namespace P = enducolorante::params;

static void setParam (PluginProcessor& p, const char* id, float plainValue)
{
    auto* prm = p.apvts.getParameter (id);
    prm->setValueNotifyingHost (prm->convertTo0to1 (plainValue));
}
static float getParam (PluginProcessor& p, const char* id) { return p.apvts.getRawParameterValue (id)->load(); }

static juce::AudioBuffer<float> makeSine (int n, double sr, float amp, double f = 440.0)
{
    juce::AudioBuffer<float> b (2, n);
    for (int c = 0; c < 2; ++c)
        for (int i = 0; i < n; ++i)
            b.setSample (c, i, amp * (float) std::sin (6.283185307179586 * f * (c == 0 ? 1.0 : 1.5) * i / sr));
    return b;
}

static void prepare (PluginProcessor& p, double sr, int block)
{
    p.setRateAndBufferSizeDetails (sr, block);
    p.prepareToPlay (sr, block);
}

// Procesa b con bloques de tamaño variable
static void run (PluginProcessor& p, juce::AudioBuffer<float>& b, const std::vector<int>& pattern)
{
    juce::MidiBuffer midi;
    int pos = 0; size_t k = 0;
    while (pos < b.getNumSamples())
    {
        const int len = std::min (pattern[k++ % pattern.size()], b.getNumSamples() - pos);
        juce::AudioBuffer<float> view (b.getArrayOfWritePointers(), 2, pos, len);
        p.processBlock (view, midi);
        pos += len;
    }
}

static void testBusesAndMetadata()
{
    PluginProcessor p;
    CHECK (p.getName() == "ENDUCOLORANTE");
    CHECK (! p.acceptsMidi() && ! p.producesMidi());
    CHECK (p.getTotalNumInputChannels() == 2 && p.getTotalNumOutputChannels() == 2);
    CHECK (p.getTailLengthSeconds() == 0.0 && p.getLatencySamples() == 0);

    using Layout = juce::AudioProcessor::BusesLayout;
    Layout st; st.inputBuses.add (juce::AudioChannelSet::stereo()); st.outputBuses.add (juce::AudioChannelSet::stereo());
    Layout mono; mono.inputBuses.add (juce::AudioChannelSet::mono()); mono.outputBuses.add (juce::AudioChannelSet::mono());
    Layout mixed; mixed.inputBuses.add (juce::AudioChannelSet::mono()); mixed.outputBuses.add (juce::AudioChannelSet::stereo());
    CHECK (p.checkBusesLayoutSupported (st));
    CHECK (! p.checkBusesLayoutSupported (mono));
    CHECK (! p.checkBusesLayoutSupported (mixed));
    CHECK (p.hasEditor());
}

static void testParameters()
{
    PluginProcessor p;
    const auto& all = p.getParameters();
    CHECK (all.size() == 6);                                   // exactamente seis controles
    struct Row { const char* id; const char* name; float lo, hi, def; };
    const Row rows[] = { { P::character, "CHARACTER", 0, 100, 60 }, { P::glow, "GLOW", 0, 100, 50 }, { P::body, "BODY", 0, 100, 50 },
                         { P::grain, "GRAIN", 0, 100, 25 }, { P::mix, "MIX", 0, 100, 100 }, { P::output, "OUTPUT", -12, 12, 0 } };
    for (const auto& r : rows)
    {
        auto* prm = p.apvts.getParameter (r.id);
        CHECK (prm != nullptr);
        if (prm == nullptr) continue;
        CHECK (prm->getName (64) == r.name);
        const auto range = p.apvts.getParameterRange (r.id);
        CHECK (std::abs (range.start - r.lo) < 1e-6f && std::abs (range.end - r.hi) < 1e-6f);
        CHECK (std::abs (getParam (p, r.id) - r.def) < 1e-4f);
        // fuera de rango se recorta
        prm->setValueNotifyingHost (5.0f);   CHECK (std::abs (getParam (p, r.id) - r.hi) < 1e-4f);
        prm->setValueNotifyingHost (-5.0f);  CHECK (std::abs (getParam (p, r.id) - r.lo) < 1e-4f);
    }
    CHECK (p.apvts.getParameter (P::mix)->getText (p.apvts.getParameter (P::mix)->convertTo0to1 (50.0f), 10) == "50 %");
    CHECK (p.apvts.getParameter (P::output)->getText (p.apvts.getParameter (P::output)->convertTo0to1 (6.0f), 10) == "+6.0 dB");
    CHECK (std::abs (p.apvts.getParameter (P::output)->getValueForText ("-3.5 dB") - p.apvts.getParameter (P::output)->convertTo0to1 (-3.5f)) < 1e-4f);
    CHECK (p.apvts.getParameter ("detector_attack") == nullptr);   // los parámetros del detector no se exponen
}

static void testPassThroughAndGain()
{
    for (double sr : { 22050.0, 44100.0, 48000.0, 88200.0, 96000.0, 192000.0 })
        for (const auto& pat : std::vector<std::vector<int>> { { 1 }, { 7, 64 }, { 32 }, { 128, 1, 509 }, { 512 }, { 4096 } })
        {
            if (pat[0] == 1 && sr > 100000.0) continue;
            PluginProcessor p;
            prepare (p, sr, 512);
            const auto in = makeSine ((int) (sr * 0.2), sr, 0.5f);
            auto out = in;
            run (p, out, pat);
            float maxDiff = 0.0f;
            for (int c = 0; c < 2; ++c)
                for (int i = 0; i < in.getNumSamples(); ++i)
                    maxDiff = std::max (maxDiff, std::abs (out.getSample (c, i) - in.getSample (c, i)));
            CHECK (maxDiff == 0.0f);                           // OUTPUT = 0 dB: salida idéntica bit a bit
        }

    // ganancia OUTPUT: +6 dB, -12 dB; valor final exacto tras la rampa
    for (float db : { 6.0f, -12.0f, 12.0f, -3.0f })
    {
        const double sr = 48000.0;
        PluginProcessor p;
        setParam (p, P::output, db);
        prepare (p, sr, 480);                                  // prepare toma el valor inicial: sin rampa
        const auto in = makeSine (4800, sr, 0.25f);
        auto out = in;
        run (p, out, { 480 });
        const float g = juce::Decibels::decibelsToGain (db);
        float maxErr = 0.0f;
        for (int i = 0; i < 4800; ++i) maxErr = std::max (maxErr, std::abs (out.getSample (0, i) - in.getSample (0, i) * g));
        CHECK (maxErr < 1e-5f);
    }
}

static void testAutomationDuringAudio()
{
    const double sr = 48000.0;
    PluginProcessor p;
    prepare (p, sr, 256);
    auto b = makeSine ((int) sr, sr, 0.3f);
    const auto ref = b;
    juce::MidiBuffer midi;
    float worstJump = 0.0f, last = 0.0f;
    std::mt19937 rng (3);
    for (int pos = 0; pos + 256 <= b.getNumSamples(); pos += 256)
    {
        // el DAW automatiza OUTPUT bruscamente entre bloques (-12 <-> +12 dB) y mueve los demás parámetros
        setParam (p, P::output, (pos / 256) % 2 ? 12.0f : -12.0f);
        for (const char* id : { P::character, P::glow, P::body, P::grain, P::mix })
            setParam (p, id, std::uniform_real_distribution<float> (0.0f, 100.0f) (rng));
        juce::AudioBuffer<float> view (b.getArrayOfWritePointers(), 2, pos, 256);
        p.processBlock (view, midi);
        for (int i = 0; i < 256; ++i)
        {
            const float v = view.getSample (0, i);
            CHECK (std::isfinite (v));
            worstJump = std::max (worstJump, std::abs (v - last));
            last = v;
        }
    }
    // Con +/-12 dB (x4 y x0.25) a seno 0.3: un cambio brusco daría saltos de hasta ~0.9; la rampa de 20 ms los mantiene pequeños
    std::printf ("  automatización de OUTPUT -12<->+12 dB cada 256 muestras: salto máximo entre muestras = %.4f\n", worstJump);
    CHECK (worstJump < 0.08f);
}

static void testNoAllocationsAndDenormals()
{
    const double sr = 48000.0;
    PluginProcessor p;
    prepare (p, sr, 512);
    auto b = makeSine (512, sr, 0.4f);
    juce::MidiBuffer midi;
    p.processBlock (b, midi);                                  // calentamiento
    g_allocs = 0; g_count = true;
    for (int i = 0; i < 200; ++i)
    {
        setParam (p, P::output, (i % 2) ? 5.0f : -5.0f);
        p.processBlock (b, midi);
    }
    g_count = false;
    // setParam (APVTS/listeners del host) puede reservar fuera del hilo de audio; se mide solo processBlock
    g_allocs = 0; g_count = true;
    for (int i = 0; i < 200; ++i) p.processBlock (b, midi);
    g_count = false;
    CHECK (g_allocs.load() == 0);
    std::printf ("  reservas de memoria en 200 llamadas a processBlock: %ld\n", g_allocs.load());

    // señal denormal / silencio: sin NaN
    juce::AudioBuffer<float> den (2, 512);
    for (int c = 0; c < 2; ++c) for (int i = 0; i < 512; ++i) den.setSample (c, i, 1.0e-40f);
    p.processBlock (den, midi);
    bool ok = true;
    for (int c = 0; c < 2; ++c) for (int i = 0; i < 512; ++i) ok = ok && std::isfinite (den.getSample (c, i));
    CHECK (ok);
}

static void testState()
{
    PluginProcessor a;
    setParam (a, P::character, 83.0f); setParam (a, P::glow, 12.5f); setParam (a, P::body, 71.0f);
    setParam (a, P::grain, 5.0f); setParam (a, P::mix, 37.5f); setParam (a, P::output, -4.5f);
    juce::MemoryBlock blob;
    a.getStateInformation (blob);
    CHECK (blob.getSize() > 0);

    PluginProcessor b;
    b.setStateInformation (blob.getData(), (int) blob.getSize());
    for (const char* id : { P::character, P::glow, P::body, P::grain, P::mix, P::output })
        CHECK (std::abs (getParam (a, id) - getParam (b, id)) < 1e-3f);

    // el estado guardado se aplica de verdad al audio: OUTPUT -4.5 dB tras restaurar
    prepare (b, 48000.0, 480);
    auto buf = makeSine (480, 48000.0, 0.5f);
    const auto ref = buf;
    juce::MidiBuffer midi;
    b.processBlock (buf, midi);
    // (restaurar después de prepare no hace rampa instantánea: se comprueba que llega a -4.5 dB al final de varios bloques)
    for (int i = 0; i < 10; ++i) { buf = ref; b.processBlock (buf, midi); }
    CHECK (std::abs (buf.getSample (0, 400) / ref.getSample (0, 400) - juce::Decibels::decibelsToGain (-4.5f)) < 1e-3f);

    // estado dañado / vacío / ajeno: no cambia nada ni se cae
    PluginProcessor c;
    const float before = getParam (c, P::mix);
    c.setStateInformation (nullptr, 0);
    const char junk[] = "esto no es un estado valido";
    c.setStateInformation (junk, (int) sizeof (junk));
    juce::XmlElement foreign ("OtroPlugin");
    juce::MemoryBlock fb; juce::AudioProcessor::copyXmlToBinary (foreign, fb);
    c.setStateInformation (fb.getData(), (int) fb.getSize());
    CHECK (getParam (c, P::mix) == before);

    // estado de una versión sin algún parámetro: el resto se conserva
    juce::XmlElement partial ("ENDUCOLORANTE_STATE");
    auto* e = partial.createNewChildElement ("PARAM");
    e->setAttribute ("id", P::glow); e->setAttribute ("value", 77.0);
    juce::MemoryBlock pb; juce::AudioProcessor::copyXmlToBinary (partial, pb);
    PluginProcessor d;
    d.setStateInformation (pb.getData(), (int) pb.getSize());
    CHECK (std::abs (getParam (d, P::glow) - 77.0f) < 1e-3f);
}

int main()
{
    juce::ScopedJuceInitialiser_GUI init;
    std::printf ("ENDUCOLORANTE - pruebas de la Fase 1\n");
    testBusesAndMetadata();
    testParameters();
    testPassThroughAndGain();
    testAutomationDuringAudio();
    testNoAllocationsAndDenormals();
    testState();
    if (failures == 0) { std::printf ("Todas las pruebas de la Fase 1 pasaron\n"); return 0; }
    std::printf ("%d fallo(s)\n", failures);
    return 1;
}
