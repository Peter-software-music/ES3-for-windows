#include "UpdateNotice.h"

namespace
{
constexpr juce::int64 kMinute = 60 * 1000, kDay = 24 * 60 * kMinute;
constexpr juce::int64 kBetweenQuestions = 30 * kMinute, kAfterFailure = 10 * kMinute;       // o GitHub aceita 60 perguntas por hora de cada endereco
constexpr const char* kQuestion = "https://api.github.com/repos/Peter-software-music/ES3-for-windows/releases/latest";

juce::int64 now() { return juce::Time::currentTimeMillis(); }
bool recent (juce::int64 when, juce::int64 span) { return when <= now() && now() - when < span; }        // um relogio atrasado depois nao trava o aviso

// So numeros separados por pontos: o que vier da internet nunca vira outra coisa.
juce::String cleanVersion (const juce::String& tag)
{
    const auto v = tag.trim().trimCharactersAtStart ("vV");
    return v.length() <= 16 && v.isNotEmpty() && v.containsOnly ("0123456789.") && juce::CharacterFunctions::isDigit (v[0]) ? v : juce::String();
}
}

std::function<juce::String()>& UpdateNotice::source() { static std::function<juce::String()> f; return f; }

UpdateNotice::UpdateNotice() : juce::Thread ("ES3 versao nova") { read(); }

UpdateNotice::~UpdateNotice()
{
    signalThreadShouldExit();
    {
        const juce::ScopedLock l (lock);
        if (stream != nullptr) stream->cancel();
    }
    stopThread (10000);
}

bool UpdateNotice::isNewer (const juce::String& candidate, const juce::String& current)
{
    const auto a = juce::StringArray::fromTokens (candidate, ".", ""), b = juce::StringArray::fromTokens (current, ".", "");
    for (int i = 0; i < juce::jmax (a.size(), b.size()); ++i)
        if (const int x = a[i].getIntValue(), y = b[i].getIntValue(); x != y) return x > y;
    return false;
}

void UpdateNotice::look()
{
    if (! settings->get().updates || isThreadRunning()) return;
    const juce::ScopedLock l (lock);
    read();
    ready.store (true, std::memory_order_release);
    if (now() < nextTry || recent (state.checked, kBetweenQuestions)) return;
    nextTry = now() + kAfterFailure;                         // sem internet, tenta de novo mais tarde
    startThread (juce::Thread::Priority::low);
}

void UpdateNotice::run()
{
    const auto version = cleanVersion (juce::JSON::parse (source() ? source()() : ask()).getProperty ("tag_name", {}).toString());
    if (threadShouldExit() || version.isEmpty()) return;
    const juce::ScopedLock l (lock);
    state.latest = version;
    state.checked = now();
    nextTry = 0;
    write();
    ready.store (true, std::memory_order_release);
}

juce::String UpdateNotice::ask()
{
    {
        const juce::ScopedLock l (lock);
        stream = std::make_unique<juce::WebInputStream> (juce::URL (kQuestion), false);
        stream->withConnectionTimeout (8000).withNumRedirectsToFollow (3).withExtraHeaders ("Accept: application/vnd.github+json");
    }
    juce::MemoryOutputStream answer;
    if (! threadShouldExit() && stream->connect (nullptr) && stream->getStatusCode() == 200) answer.writeFromInputStream (*stream, 1 << 20);
    const juce::ScopedLock l (lock);
    stream.reset();
    return answer.toUTF8();
}

juce::String UpdateNotice::newer() const
{
    const juce::ScopedLock l (lock);
    return isNewer (state.latest, JucePlugin_VersionString) ? state.latest : juce::String();
}

juce::String UpdateNotice::take()
{
    if (! ready.exchange (false, std::memory_order_acq_rel) || ! settings->get().updates) return {};
    const juce::ScopedLock l (lock);
    read();
    const auto version = newer();
    if (version.isEmpty() || version == state.ignored || (version == state.told && recent (state.shown, kDay))) return {};
    state.shown = now();
    state.told = version;
    write();
    return version;
}

void UpdateNotice::ignore (const juce::String& version)
{
    const juce::ScopedLock l (lock);
    state.ignored = version;
    write();
}

void UpdateNotice::read()
{
    const auto xml = juce::parseXMLIfTagMatches (file(), "ES3Versao");
    if (xml == nullptr) return;                              // sem o arquivo, vale o que este programa sabe
    state.checked = xml->getStringAttribute ("checked").getLargeIntValue();
    state.shown = xml->getStringAttribute ("shown").getLargeIntValue();
    state.latest = cleanVersion (xml->getStringAttribute ("latest"));
    state.told = cleanVersion (xml->getStringAttribute ("told"));
    state.ignored = cleanVersion (xml->getStringAttribute ("ignored"));
}

void UpdateNotice::write() const
{
    juce::XmlElement xml ("ES3Versao");
    xml.setAttribute ("checked", juce::String (state.checked));
    xml.setAttribute ("shown", juce::String (state.shown));
    xml.setAttribute ("latest", state.latest);
    xml.setAttribute ("told", state.told);
    xml.setAttribute ("ignored", state.ignored);
    if (const auto f = file(); f.getParentDirectory().createDirectory().wasOk()) xml.writeTo (f);
}
