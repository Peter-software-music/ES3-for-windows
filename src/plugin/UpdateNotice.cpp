#include "UpdateNotice.h"

namespace
{
constexpr juce::int64 kHour = 60 * 60 * 1000, kDay = 24 * kHour;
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

UpdateNotice::UpdateNotice() : juce::Thread ("ES3 versao nova"), state (read()) {}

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
    state = read();                                          // outro programa com o ES3 pode ter perguntado hoje
    ready.store (true, std::memory_order_release);
    if (now() < nextTry || recent (state.checked, kDay)) return;
    nextTry = now() + kHour;                                 // sem internet, tenta de novo mais tarde
    startThread (juce::Thread::Priority::low);
}

void UpdateNotice::run()
{
    const auto version = cleanVersion (juce::JSON::parse (source() ? source()() : ask()).getProperty ("tag_name", {}).toString());
    if (threadShouldExit() || version.isEmpty()) return;
    const juce::ScopedLock l (lock);
    state.latest = version;
    state.checked = now();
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
    const auto version = newer();
    const juce::ScopedLock l (lock);
    if (version.isEmpty() || version == state.ignored || recent (state.shown, kDay)) return {};
    state.shown = now();
    write();
    return version;
}

void UpdateNotice::ignore (const juce::String& version)
{
    const juce::ScopedLock l (lock);
    state.ignored = version;
    write();
}

UpdateNotice::State UpdateNotice::read()
{
    State s;
    if (const auto xml = juce::parseXMLIfTagMatches (file(), "ES3Versao"))
    {
        s.checked = xml->getStringAttribute ("checked").getLargeIntValue();
        s.shown = xml->getStringAttribute ("shown").getLargeIntValue();
        s.latest = cleanVersion (xml->getStringAttribute ("latest"));
        s.ignored = cleanVersion (xml->getStringAttribute ("ignored"));
    }
    return s;
}

void UpdateNotice::write() const
{
    juce::XmlElement xml ("ES3Versao");
    xml.setAttribute ("checked", juce::String (state.checked));
    xml.setAttribute ("shown", juce::String (state.shown));
    xml.setAttribute ("latest", state.latest);
    xml.setAttribute ("ignored", state.ignored);
    if (const auto f = file(); f.getParentDirectory().createDirectory().wasOk()) xml.writeTo (f);
}
