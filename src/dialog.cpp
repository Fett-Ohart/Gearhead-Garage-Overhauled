#include "dialog.h"

#include <cctype>

#include "draw2d.h"
#include "font.h"

#include <optional>
#include "mechanic.h"

namespace gh {

namespace {

const char* dir(Dialog::Style s) {
    return s == Dialog::Style::signin ? "gfx/Gfx24/overlays/signin/" : "gfx/Gfx24/overlays/dialog/";
}
SDL_FPoint frame_size(Dialog::Style s) {
    return s == Dialog::Style::signin ? SDL_FPoint{241, 180} : s == Dialog::Style::job ? SDL_FPoint{300, 300} : SDL_FPoint{247, 171};
}
SDL_FPoint button_size(Dialog::Style s) { return s == Dialog::Style::signin ? SDL_FPoint{90, 26} : SDL_FPoint{108, 30}; }

bool inside(const SDL_FRect& r, float x, float y) { return x >= r.x && y >= r.y && x < r.x + r.w && y < r.y + r.h; }

}  // namespace

Dialog Dialog::message(Style s, std::string title, std::string text, std::string purpose) {
    Dialog d;
    d.style_ = s;
    d.title_ = std::move(title);
    d.text_ = std::move(text);
    d.purpose_ = std::move(purpose);
    d.open_ = true;
    d.buttons_ = {{"ok", {}}};
    d.layout();
    return d;
}

Dialog Dialog::confirm(Style s, std::string title, std::string text, std::string purpose, const char* yes, const char* no) {
    Dialog d = message(s, std::move(title), std::move(text), std::move(purpose));
    d.buttons_ = {{yes, {}}, {no, {}}};
    d.layout();
    return d;
}

Dialog Dialog::input(Style s, std::string title, std::string prompt, std::string purpose, size_t max_len) {
    Dialog d = confirm(s, std::move(title), std::move(prompt), std::move(purpose), "ok", "cancel");
    d.input_ = true;
    d.max_len_ = max_len;
    return d;
}

Dialog Dialog::job(std::string title, std::string text, std::string image, std::string difficulty, std::string fee,
                   std::string purpose, std::vector<std::string> buttons, std::string caption) {
    Dialog d = message(Style::job, std::move(title), std::move(text), std::move(purpose));
    d.image_ = std::move(image);
    d.caption_ = std::move(caption);
    d.difficulty_ = std::move(difficulty);
    d.fee_ = std::move(fee);
    d.buttons_.clear();
    for (auto& b : buttons) d.buttons_.push_back({std::move(b), {}});
    if (d.buttons_.empty()) d.buttons_.push_back({"ok", {}});
    d.layout();
    return d;
}

SDL_FRect Dialog::frame() const {
    SDL_FPoint sz = frame_size(style_);
    return {float(int((640 - sz.x) / 2)), float(int((480 - sz.y) / 2)), sz.x, sz.y};
}

void Dialog::layout() {
    SDL_FRect f = frame();
    SDL_FPoint b = button_size(style_);
    float gap = 8, total = float(buttons_.size()) * b.x + float(buttons_.size() - 1) * gap;
    float x = f.x + (f.w - total) / 2, y = f.y + f.h - b.y - 10;
    for (auto& btn : buttons_) {
        btn.rect = {float(int(x)), y, b.x, b.y};
        x += b.x + gap;
    }
}

std::string Dialog::finish(const std::string& id) {
    if (input_ && (id == "ok") && clean_mechanic_name(typed_).empty()) return {};  // nothing typed yet
    open_ = false;
    pressed_ = -1;
    return id;
}

SDL_FRect Dialog::skip_rect() const {
    const SDL_FRect f = frame();
    const float by = buttons_.empty() ? f.y + f.h - 10 : buttons_[0].rect.y;
    return {f.x + 14, by - 13, 110, 11};
}

void Dialog::mouse_down(float x, float y) {
    pressed_ = -1;
    skip_down_ = can_skip_ && inside(skip_rect(), x, y);
    for (size_t i = 0; i < buttons_.size(); ++i)
        if (inside(buttons_[i].rect, x, y)) pressed_ = int(i);
}

std::string Dialog::mouse_up(float x, float y) {
    int p = pressed_;
    pressed_ = -1;
    if (skip_down_) {
        skip_down_ = false;
        if (inside(skip_rect(), x, y)) skip_ = !skip_;
        return {};
    }
    if (!open_ || p < 0 || !inside(buttons_[size_t(p)].rect, x, y)) return {};
    return finish(buttons_[size_t(p)].id);
}

void Dialog::type(const std::string& utf8) {
    if (!input_ || !open_) return;
    for (unsigned char c : utf8) {
        if (typed_.size() >= max_len_) break;
        std::string one(1, char(c));
        if (!clean_mechanic_name(one).empty() && !(typed_.empty() && c == ' ')) typed_ += char(c);
    }
}

std::string Dialog::key(SDL_Keycode k) {
    if (!open_) return {};
    if (k == SDLK_RETURN || k == SDLK_KP_ENTER) return finish(buttons_.front().id);
    if (k == SDLK_ESCAPE) return finish(buttons_.back().id);
    if (k == SDLK_BACKSPACE && input_ && !typed_.empty()) typed_.pop_back();
    return {};
}

void Dialog::draw(Draw2D& d, const Fonts& fonts) const {
    if (!open_) return;
    const std::string base = dir(style_);
    SDL_FRect f = frame();
    BitmapFont::audit_cover(f);
    if (style_ == Style::job) {
        d.draw("gfx/Gfx24/overlays/job/jobframe.png", f.x, f.y);
        fonts.dialog_title.draw(d, fonts.dialog_title.fit(title_, 240), f.x + 40, f.y + 6);
        if (!image_.empty()) d.draw_fit(image_, f.x + 12, f.y + 36, 75, 75);  // job pictures are 75x75; customers' faces bigger
        auto centre = [&](const std::string& s, float cx, float y) {
            std::string t = fonts.standard.fit(s, 70);
            fonts.standard.draw(d, t, cx - float(fonts.standard.width(t)) / 2, y);
        };
        if (!caption_.empty()) {  // Enhanced: the customer's name, small, under the face
            const std::string t = fonts.tiny_white.fit(caption_, 76);
            fonts.tiny_white.draw(d, t, f.x + 50 - float(fonts.tiny_white.width(t)) / 2, f.y + 113);
        }
        if (!difficulty_.empty()) centre(difficulty_, f.x + 51, f.y + 146);
        if (!fee_.empty()) centre(fee_, f.x + 50, f.y + 202);
        // The message fills the big box; smaller letters when it is long.
        const float bx = f.x + 102, by = f.y + 54, bw = 182, bh = 164;
        const BitmapFont* font = &fonts.standard;
        auto lines = Fonts::wrap(*font, text_, int(bw));
        // Large text that runs out of room goes back to the normal size before the small letters
        std::optional<BitmapFont::Cap> normal;
        if (float(lines.size()) * float(font->height() + 1) > bh && font->scale() > 1.0f) {
            normal.emplace(1.0f);
            lines = Fonts::wrap(*font, text_, int(bw));
        }
        if (float(lines.size()) * float(font->height() + 1) > bh) {
            normal.reset();
            font = &fonts.tiny_white;
            lines = Fonts::wrap(*font, text_, int(bw));
        }
        float y = by;
        for (const auto& l : lines) {
            if (y + float(font->height()) > by + bh) break;
            font->draw(d, l, bx, y);
            y += float(font->height()) + 1;
        }
        for (size_t i = 0; i < buttons_.size(); ++i) {
            const Btn& b = buttons_[i];
            d.draw(base + b.id + (int(i) == pressed_ ? "dn.png" : "up.png"), b.rect.x, b.rect.y);
        }
        return;
    }
    d.draw(base + "frame.png", f.x, f.y);
    const bool signin = style_ == Style::signin;
    const BitmapFont& title_font = signin ? fonts.signin : fonts.dialog_title;
    const BitmapFont& body = signin ? fonts.signin : fonts.dialog;
    // Title in the band along the top (after the "!" badge on the in-game frame).
    float tx = signin ? f.x + 26 : f.x + 42, ty = signin ? f.y + 7 : f.y + 9;
    float tw = signin ? 190 : 190;
    title_font.draw(d, title_font.fit(title_, int(tw)), tx, ty);
    float y = f.y + (signin ? 40 : 38);
    if (can_skip_) {  // the tick line above the buttons
        const SDL_FRect r = skip_rect();
        const SDL_Color ink = signin ? d.signin_ink() : SDL_Color{40, 30, 10, 255};
        d.frame_rect({r.x, r.y + 1, 9, 9}, ink);
        if (skip_) d.fill_rect({r.x + 2, r.y + 3, 5, 5}, ink);
        fonts.tiny_black.draw(d, "Don't ask again", r.x + 14, r.y + 2);
    }
    for (const auto& line : Fonts::wrap(body, text_, int(f.w) - 28)) {
        body.draw(d, line, f.x + 14, y);
        y += float(body.height()) + 2;
    }
    if (input_) {
        y += 6;
        std::string shown = typed_ + ((SDL_GetTicks() / 400) % 2 ? "_" : " ");
        body.draw(d, body.fit(shown, int(f.w) - 28), f.x + 14, y);
    }
    for (size_t i = 0; i < buttons_.size(); ++i) {
        const Btn& b = buttons_[i];
        d.draw(base + b.id + (int(i) == pressed_ ? "dn.png" : "up.png"), b.rect.x, b.rect.y);
    }
}

}  // namespace gh
