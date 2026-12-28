#include "Packs.h"

using juce::File;
using juce::String;

namespace wn::packs
{
    namespace
    {
        constexpr int maxPresets = 1000, maxEntries = 5000;
        constexpr juce::int64 maxPresetBytes = 512 * 1024, maxInfoBytes = 16 * 1024, maxPackChars = 64 * 1024 * 1024;

        /** Presets sind flach (ein WALNUT-Element). Fremde Dateien mit DTD oder tiefer Verschachtelung gar nicht erst parsen. */
        bool isFlatXml (const String& text)
        {
            int depth = 0; juce::juce_wchar quote = 0, last = 0; bool inTag = false, closing = false;
            for (auto p = text.getCharPointer(); ! p.isEmpty();)
            {
                const auto c = p.getAndAdvance();
                if (quote != 0) { if (c == quote) quote = 0; }
                else if (inTag)
                {
                    if (c == '"' || c == '\'') quote = c;
                    else if (last == '<' && c == '!') return false;
                    else if (last == '<' && (c == '/' || c == '?')) closing = true;
                    else if (c == '>')
                    {
                        if (! closing && last != '/' && ++depth > 4) return false;
                        if (closing && last != '?') --depth;
                        inTag = closing = false;
                    }
                }
                else if (c == '<') inTag = true;
                last = c;
            }
            return true;
        }

        String cleanId (const String& s)
        {
            const auto t = s.trim().toLowerCase();
            return t.length() <= 40 && t.containsOnly ("abcdefghijklmnopqrstuvwxyz0123456789-") ? t : String();
        }

        using Read = std::function<String (juce::int64 maxBytes)>;                 // leer = zu groß oder nicht lesbar
        using Files = std::vector<std::pair<String, Read>>;                        // Pfad mit "/" und Inhalt

        std::shared_ptr<const Pack> build (const File& source, Files files)
        {
            // pack.json darf in einem Unterordner liegen (von Hand gepackter Ordner); die oberste zählt
            const std::pair<String, Read>* json = nullptr;
            const auto depth = [] (const String& s) { return s.length() - s.removeCharacters ("/").length(); };
            for (auto& f : files)
                if ((f.first == "pack.json" || f.first.endsWith ("/pack.json")) && ! f.first.startsWith ("__MACOSX") && (json == nullptr || depth (f.first) < depth (json->first))) json = &f;
            if (json == nullptr) return {};

            const auto text = json->second (maxInfoBytes);
            if (text.length() - text.removeCharacters ("[{").length() > 64) return {};
            const auto v = juce::JSON::parse (text);
            auto pack = std::make_shared<Pack>();
            auto& i = pack->info;
            const auto field = [&v] (const char* name, int max) { return v.getProperty (name, {}).toString().trim().substring (0, max); };
            if (v.getDynamicObject() == nullptr || (field ("product", 40).isNotEmpty() && field ("product", 40) != "fh-walnut")) return {};
            i.id = cleanId (field ("id", 80)); i.name = field ("name", 40); i.author = field ("author", 40); i.description = field ("description", 300);
            i.version = field ("version", 20); i.needs = field ("requires", 20); i.file = source;
            i.code = field ("code", 5).toUpperCase().retainCharacters ("ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789");
            if (i.id.isEmpty() || i.name.isEmpty()) return {};
            if (i.code.isEmpty()) i.code = i.id.removeCharacters ("-").substring (0, 4).toUpperCase();

            const auto root = json->first.upToLastOccurrenceOf ("pack.json", false, false);
            std::sort (files.begin(), files.end(), [] (auto& a, auto& b) { return a.first.compareNatural (b.first) < 0; });
            juce::int64 total = 0;
            for (auto& f : files)
            {
                if ((int) pack->presets.size() >= maxPresets || total > maxPackChars) break;
                const auto file = f.first.fromLastOccurrenceOf ("/", false, false);
                if (! f.first.startsWith (root) || ! file.endsWithIgnoreCase (".pbpreset") || file.startsWith (".")) continue;
                const auto body = f.second (maxPresetBytes);
                const auto xml = parsePreset (body);
                total += body.length();
                if (xml == nullptr) continue;
                Preset p;
                p.name = file.dropLastCharacters (9).trim(); p.pack = i.id; p.v = valuesFromXml (*xml);
                p.category = xml->getStringAttribute ("category"); if (! categories().contains (p.category)) p.category = categories()[0];
                pack->presets.push_back (std::move (p));
            }
            return pack->presets.empty() ? nullptr : pack;
        }

        struct Cache
        {
            struct Entry { String stamp; std::shared_ptr<const Pack> pack; };
            juce::CriticalSection lock;
            std::map<String, Entry> entries;
        };

        String stampOf (const File& f)
        {
            const auto one = [] (const File& x) { return x.getFileName() + "|" + String (x.getSize()) + "|" + String (x.getLastModificationTime().toMilliseconds()) + "\n"; };
            if (! f.isDirectory()) return one (f);
            String s; int n = 0;
            for (const auto& e : juce::RangedDirectoryIterator (f, true, "*.pbpreset;pack.json", File::findFiles)) { if (++n > maxEntries) break; s << e.getFile().getParentDirectory().getFileName() << "/" << one (e.getFile()); }
            return s;
        }

        juce::Array<File> candidates (const File& folder)
        {
            auto a = folder.findChildFiles (File::findFiles, false, "*.fhpack;*.zip");
            for (auto& d : folder.findChildFiles (File::findDirectories, false)) if (d.getChildFile ("pack.json").existsAsFile()) a.add (d);
            a.sort();
            return a;
        }
    }

    std::unique_ptr<juce::XmlElement> parsePreset (const String& text)
    {
        if (text.isEmpty() || ! isFlatXml (text)) return {};
        auto xml = juce::parseXML (text);
        return xml != nullptr && xml->hasTagName ("WALNUT") ? std::move (xml) : nullptr;
    }

    std::shared_ptr<const Pack> read (const File& source)
    {
        Files files;
        if (source.isDirectory())
        {
            for (const auto& e : juce::RangedDirectoryIterator (source, true, "*.pbpreset;pack.json", File::findFiles))
            {
                if ((int) files.size() >= maxEntries) break;
                const auto f = e.getFile();
                files.push_back ({ f.getRelativePathFrom (source).replaceCharacter ('\\', '/'), [f] (juce::int64 max) { return f.getSize() <= max ? f.loadFileAsString() : String(); } });
            }
            return build (source, std::move (files));
        }
        juce::ZipFile zip (source);
        for (int i = 0; i < juce::jmin (maxEntries, zip.getNumEntries()); ++i)
        {
            const auto* e = zip.getEntry (i);
            if (e == nullptr || e->isSymbolicLink) continue;
            files.push_back ({ e->filename.replaceCharacter ('\\', '/'), [&zip, i] (juce::int64 max)
            {
                // Die Größenangabe im Archiv kann falsch sein, deshalb begrenzt lesen
                const std::unique_ptr<juce::InputStream> in (zip.createStreamForEntry (i));
                juce::MemoryBlock m;
                if (in == nullptr) return String();
                in->readIntoMemoryBlock (m, (int) max + 1);
                return (juce::int64) m.getSize() <= max ? String::createStringFromData (m.getData(), (int) m.getSize()) : String();
            } });
        }
        return build (source, std::move (files));
    }

    std::vector<std::shared_ptr<const Pack>> scan (const File& folder)
    {
        const juce::SharedResourcePointer<Cache> cache;
        const juce::ScopedLock sl (cache->lock);
        std::vector<std::shared_ptr<const Pack>> all;
        for (auto& f : candidates (folder))
        {
            auto& e = cache->entries[f.getFullPathName()];
            if (const auto stamp = stampOf (f); stamp != e.stamp) e = { stamp, read (f) };
            if (e.pack == nullptr) continue;
            const auto same = std::find_if (all.begin(), all.end(), [&] (auto& p) { return p->info.id == e.pack->info.id; });
            if (same == all.end()) all.push_back (e.pack);
            else if (compareVersions (e.pack->info.version, (*same)->info.version) > 0) *same = e.pack;
        }
        std::sort (all.begin(), all.end(), [] (auto& a, auto& b) { const int c = a->info.name.compareNatural (b->info.name); return c != 0 ? c < 0 : a->info.id < b->info.id; });
        return all;
    }

    std::shared_ptr<void> hold()                 { return std::make_shared<juce::SharedResourcePointer<Cache>>(); }

    String signature (const File& userFolder)
    {
        String s;
        auto files = userFolder.findChildFiles (File::findFiles, false, "*.pbpreset"); files.sort();
        for (auto& f : files) s << stampOf (f);
        for (auto& f : candidates (userFolder.getChildFile ("Packs"))) s << stampOf (f);
        return s;
    }

    int compareVersions (const String& a, const String& b)
    {
        juce::StringArray x, y; x.addTokens (a, ".", ""); y.addTokens (b, ".", "");
        for (int i = 0; i < juce::jmax (x.size(), y.size()); ++i)
            if (const int d = x[i].getIntValue() - y[i].getIntValue(); d != 0) return d;
        return 0;
    }
}
