#pragma once

// One clipboard entry as a card in the history list. A plain click copies it;
// Ctrl+click toggles its pin; an inline button expands/collapses long text. Image
// clips show a thumbnail; rich-text clips show their plain text with a small
// badge. The callbacks are how the card talks back to the window — it never
// touches the engine directly, and receives the whole entry so the window can
// reconstruct the right clipboard payload per kind.

#include "core/Models.hpp"
#include "ui/Fuzzy.hpp"

#include <gtkmm/box.h>
#include <gtkmm/button.h>
#include <gtkmm/gestureclick.h>
#include <gtkmm/label.h>
#include <gtkmm/listboxrow.h>

#include <glibmm/refptr.h>

#include <cstddef>
#include <functional>
#include <string>
#include <string_view>
#include <vector>

namespace copyclip::ui {

class ClipCard : public Gtk::ListBoxRow {
public:
    using ActionCallback = std::function<void(const core::ClipboardEntry&)>;

    // `image` holds the PNG bytes for an image entry (empty otherwise); the window
    // fetches them lazily so the card doesn't reach into storage itself.
    ClipCard(const core::ClipboardEntry& entry, std::vector<std::byte> image, std::size_t max_chars,
             ActionCallback on_copy, ActionCallback on_pin);

    // The full entry this card was built from, so the window can reconcile the list
    // incrementally — detecting a pin/timestamp change without rebuilding every card.
    [[nodiscard]] const core::ClipboardEntry& entry() const { return entry_; }

    // How the card answers the window's current search; the list sorts on it before
    // anything else.
    [[nodiscard]] MatchQuality match() const { return match_; }

    // Rate the card against a query from fold_query (empty: no search) and highlight
    // the hits when it matches. An image matches only the empty query: its content
    // is a hash.
    MatchQuality search(std::u32string_view query);

    // `query` folded the way cards fold their text for search.
    [[nodiscard]] static std::u32string fold_query(std::string_view query);

private:
    void render_text();
    // Paint the hits over `shown`, the label's current text.
    void highlight(std::string_view shown);
    void toggle_expand();
    void on_pressed(int n_press, double x, double y);

    core::ClipboardEntry entry_;
    std::size_t max_chars_;
    bool expanded_ = false;
    MatchQuality match_ = MatchQuality::Substring; // no search: every card ranks alike
    std::u32string folded_;                // the text as searched, kept only while a search runs
    std::vector<std::size_t> hits_;        // code points of folded_ that answer the search
    bool highlighted_ = false;             // the label carries highlight attributes
    Gtk::Label* content_label_ = nullptr;  // null for image cards
    Gtk::Button* toggle_button_ = nullptr; // null for image cards
    Glib::RefPtr<Gtk::GestureClick> gesture_;
    ActionCallback on_copy_;
    ActionCallback on_pin_;
};

} // namespace copyclip::ui
