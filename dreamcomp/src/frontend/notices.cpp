#include "notices.h"

#include <algorithm>
#include <string>

namespace dreamcomp::frontend {

namespace {

constexpr std::size_t kMost = 3;  // at a time; the oldest goes first

constexpr const char* kDocument = R"RML(
<rml><head><style>
body { position: absolute; left: 0; top: 0; width: 100%; height: 100%; font-family: Inter; font-size: 16dp;
       line-height: 1.3; color: #ffffff; background-color: transparent; pointer-events: none; z-index: 10; }
div { display: block; }
#cards { position: absolute; left: 50%; bottom: 26dp; width: 460dp; margin-left: -230dp; }
.card { margin-top: 8dp; padding: 10dp 18dp 12dp 15dp; background-color: rgba(14, 16, 22, 235);
        border-left: 5dp #ffce3a; border-radius: 8dp; }
.head { font-size: 12dp; font-weight: 600; letter-spacing: 1dp; color: #ffce3a; }
.title { font-size: 19dp; font-weight: bold; }
.text { font-size: 15dp; color: #c9d0dc; }
</style></head><body><div id="cards"></div></body></rml>)RML";

std::string esc(const std::string& s) {
    std::string out;
    for (char c : s) {
        if (c == '&') out += "&amp;";
        else if (c == '<') out += "&lt;";
        else if (c == '>') out += "&gt;";
        else out += c;
    }
    return out;
}

}  // namespace

bool Notices::load(Rml::Context* ctx) {
    doc_ = ctx->LoadDocumentFromMemory(kDocument, "notices.rml");
    if (doc_) doc_->Hide();
    return doc_ != nullptr;
}

void Notices::add(const Notice& n, std::uint64_t now_ms) {
    if (!n.key.empty())
        cards_.erase(std::remove_if(cards_.begin(), cards_.end(), [&](const Card& c) { return c.n.key == n.key; }),
                     cards_.end());
    if (!n.title.empty()) cards_.push_back({n, now_ms + static_cast<std::uint64_t>(n.seconds * 1000.0f)});
    if (cards_.size() > kMost) cards_.erase(cards_.begin());
    dirty_ = true;
}

bool Notices::tick(std::uint64_t now_ms) {
    const auto old = std::remove_if(cards_.begin(), cards_.end(), [&](const Card& c) { return now_ms >= c.until; });
    if (old != cards_.end()) {
        cards_.erase(old, cards_.end());
        dirty_ = true;
    }
    if (!dirty_ || !doc_) return false;
    dirty_ = false;
    std::string s;
    for (const Card& c : cards_) {
        s += "<div class=\"card\">";
        if (!c.n.heading.empty()) s += "<div class=\"head\">" + esc(c.n.heading) + "</div>";
        s += "<div class=\"title\">" + esc(c.n.title) + "</div>";
        if (!c.n.text.empty()) s += "<div class=\"text\">" + esc(c.n.text) + "</div>";
        s += "</div>";
    }
    if (auto* e = doc_->GetElementById("cards")) e->SetInnerRML(s);
    if (cards_.empty()) doc_->Hide();
    else doc_->Show(Rml::ModalFlag::None, Rml::FocusFlag::None);
    return true;
}

}  // namespace dreamcomp::frontend
