// The cards of dreamcomp/achievements.h over the running game: a page of its own in the overlay's
// context, shown while there is something on it. Lives on the overlay's worker thread.
#pragma once

#include <RmlUi/Core.h>

#include <cstdint>
#include <vector>

#include "dreamcomp/achievements.h"

namespace dreamcomp::frontend {

class Notices {
public:
    bool load(Rml::Context* ctx);
    void add(const Notice& n, std::uint64_t now_ms);
    // Drops what has been up long enough and redraws the page. True: it changed.
    bool tick(std::uint64_t now_ms);
    bool empty() const noexcept { return cards_.empty(); }

private:
    struct Card {
        Notice n;
        std::uint64_t until = 0;
    };
    Rml::ElementDocument* doc_ = nullptr;
    std::vector<Card> cards_;
    bool dirty_ = false;
};

}  // namespace dreamcomp::frontend
