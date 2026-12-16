#include "dialog.h"

#include <cctype>

#include "draw2d.h"
#include "font.h"

#include <algorithm>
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

const Fonts* Dialog::big_fonts_ = nullptr;
int Dialog::big_gen_ = 0;
float Dialog::fit_w_ = 632, Dialog::fit_h_ = 470;
void Dialog::set_fit(float w, float h) {
    if (w == fit_w_ && h == fit_h_) return;
    fit_w_ = w;
    fit_h_ = h;
    ++big_gen_;  // every open box lays itself out again
}

void Dialog::set_big(const Fonts* fonts, float text_scale) {
    static float last_scale = 1;
    if (fonts == big_fonts_ && text_scale == last_scale) return;
    big_fonts_ = fonts;
    last_scale = text_scale;
    ++big_gen_;  // every box lays itself out again
}

namespace {
// Big boxes (Enhanced): the job box is this much wider and taller than the original 300x300, and every box
// is drawn up to kZoom times bigger, as big as fits the screen.
constexpr float kJobW = 460, kJobH = 330, kMsgW = 300, kZoom = 1.35f;
}  // namespace

float Dialog::zoom() const {
    ensure();
    return zoom_;
}

SDL_FRect Dialog::frame() const {
    ensure();
    return {float(int((640 - fw_) / 2)), float(int((480 - fh_) / 2)), fw_, fh_};
}

SDL_FPoint Dialog::unzoom(float x, float y) const {
    const SDL_FRect f = frame();
    const float cx = f.x + f.w / 2, cy = f.y + f.h / 2;
    return {(x - cx) / zoom_ + cx, (y - cy) / zoom_ + cy};
}

SDL_FRect Dialog::job_text_rect() const {
    const SDL_FRect f = frame();
    return {f.x + 102, f.y + 54, f.w - 118, f.h - 136};  // 182x164 in the original box
}

const BitmapFont& Dialog::job_text(const Fonts& fonts, const std::string& text, float w, float h, std::vector<std::string>& lines) {
    const BitmapFont* font = &fonts.standard;
    lines = Fonts::wrap(*font, text, int(w));
    if (float(lines.size()) * float(font->height() + 1) > h) {
        font = &fonts.tiny_white;
        lines = Fonts::wrap(*font, text, int(w));
    }
    return *font;
}

void Dialog::layout() const {
    if (laid_gen_ != big_gen_) normal_text_ = false;
    laid_gen_ = big_gen_;
    SDL_FPoint sz = frame_size(style_);
    zoom_ = 1;
    if (big_fonts_) {
        if (style_ == Style::job) {
            sz = {kJobW, kJobH};
        } else {  // wider, and as tall as the message needs
            const Fonts& fo = *big_fonts_;
            const BitmapFont& body = style_ == Style::signin ? fo.signin : fo.dialog;
            float need = 0;
            std::optional<BitmapFont::Cap> normal;
            if (normal_text_) normal.emplace(1.0f);
            for (float w : {kMsgW, 380.0f, 460.0f}) {  // a long message gets a wider box before a very tall one
                sz.x = w;
                const float lines = float(Fonts::wrap(body, text_, int(sz.x) - 28).size());
                need = (style_ == Style::signin ? 40 : 38) + lines * float(body.height() + 2) + 8;
                if (input_) need += 6 + float(body.height());
                if (can_skip_) need += 14;
                need += button_size(style_).y + 10;
                if (need <= 300) break;
            }
            if (need > 400 && !normal_text_ && body.scale() > 1.0f) {  // Large text that can't fit: the normal size
                normal_text_ = true;
                layout();
                return;
            }
            sz.y = std::min(400.0f, std::max(sz.y, need));
        }
        zoom_ = std::max(1.0f, std::min({kZoom, fit_h_ / sz.y, fit_w_ / sz.x}));
    }
    fw_ = sz.x;
    fh_ = sz.y;
    const SDL_FRect f = frame();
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
    ensure();
    const SDL_FPoint u = unzoom(x, y);
    x = u.x;
    y = u.y;
    pressed_ = -1;
    skip_down_ = can_skip_ && inside(skip_rect(), x, y);
    for (size_t i = 0; i < buttons_.size(); ++i)
        if (inside(buttons_[i].rect, x, y)) pressed_ = int(i);
}

std::string Dialog::mouse_up(float x, float y) {
    ensure();
    const SDL_FPoint u = unzoom(x, y);
    x = u.x;
    y = u.y;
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
    if (k == SDLK_RETURN || k == SDLK_KP_ENTER) return finish(careful_ ? buttons_.back().id : buttons_.front().id);
    if (k == SDLK_ESCAPE) return finish(buttons_.back().id);
    if (k == SDLK_BACKSPACE && input_ && !typed_.empty()) typed_.pop_back();
    return {};
}

namespace {
// Fills dst with src, repeated (not stretched) so the frame's grain keeps its size.
void tile(Draw2D& d, const std::string& rel, SDL_FRect src, SDL_FRect dst) {
    for (float y = 0; y < dst.h; y += src.h)
        for (float x = 0; x < dst.w; x += src.w) {
            const float w = std::min(src.w, dst.w - x), h = std::min(src.h, dst.h - y);
            d.draw_part_fit(rel, {src.x, src.y, w, h}, {dst.x + x, dst.y + y, w, h});
        }
}
// Draws the part of an image between columns xs[0]..xs[3] and rows ys[0]..ys[3] into dst: the corners and
// edges at their own size, the middle column and row repeated to fill the room.
void grid(Draw2D& d, const std::string& rel, const float xs[4], const float ys[4], SDL_FRect dst) {
    const float dw[3] = {xs[1] - xs[0], dst.w - (xs[1] - xs[0]) - (xs[3] - xs[2]), xs[3] - xs[2]};
    const float dh[3] = {ys[1] - ys[0], dst.h - (ys[1] - ys[0]) - (ys[3] - ys[2]), ys[3] - ys[2]};
    float y = dst.y;
    for (int r = 0; r < 3; ++r) {
        float x = dst.x;
        for (int c = 0; c < 3; ++c) {
            if (dw[c] > 0 && dh[r] > 0)
                tile(d, rel, {xs[c], ys[r], xs[c + 1] - xs[c], ys[r + 1] - ys[r]}, {x, y, dw[c], dh[r]});
            x += dw[c];
        }
        y += dh[r];
    }
}
}  // namespace

void Dialog::draw(Draw2D& d, const Fonts& fonts) const {
    if (!open_) return;
    ensure();
    const std::string base = dir(style_);
    SDL_FRect f = frame();
    BitmapFont::audit_cover(f);
    const bool zoomed = zoom_ != 1.0f;
    if (zoomed) d.layout.push_zoom(zoom_, f.x + f.w / 2, f.y + f.h / 2);
    struct Pop { Draw2D& d; bool on; ~Pop() { if (on) d.layout.pop(); } } pop{d, zoomed};
    const SDL_FPoint orig = frame_size(style_);
    const bool grown = f.w != orig.x || f.h != orig.y;
    if (style_ == Style::job) {
        const std::string art = "gfx/Gfx24/overlays/job/jobframe.png";
        if (!grown) {
            d.draw(art, f.x, f.y);
        } else {  // the left column keeps its places (room goes in under the fee); the message box grows
            const float lx[4] = {0, 0, 97, 97}, ly[4] = {0, 226, 236, 300};
            grid(d, art, lx, ly, {f.x, f.y, 97, f.h});
            const float rx[4] = {97, 150, 250, 300}, ry[4] = {0, 100, 180, 300};
            grid(d, art, rx, ry, {f.x + 97, f.y, f.w - 97, f.h});
        }
        fonts.dialog_title.draw(d, fonts.dialog_title.fit(title_, int(f.w) - 60), f.x + 40, f.y + 6);
        if (!image_.empty()) d.draw_fit(image_, f.x + 12, f.y + 36, 75, 75);  // job pictures are 75x75; customers' faces bigger
        auto center = [&](const std::string& s, float cx, float y) {
            std::string t = fonts.standard.fit(s, 70);
            fonts.standard.draw(d, t, cx - float(fonts.standard.width(t)) / 2, y);
        };
        if (!caption_.empty()) {  // Enhanced: the customer's name, small, under the face
            const std::string t = fonts.tiny_white.fit(caption_, 76);
            fonts.tiny_white.draw(d, t, f.x + 50 - float(fonts.tiny_white.width(t)) / 2, f.y + 113);
        }
        // a box with no difficulty or fee (a trade offer, a goodbye, a note) hides that label and plate under plain frame
        if (difficulty_.empty()) tile(d, art, {8, 236, 84, 52}, {f.x + 8, f.y + 117, 84, 52});
        if (fee_.empty()) tile(d, art, {8, 236, 84, 52}, {f.x + 8, f.y + 178, 84, 52});
        if (!difficulty_.empty()) center(difficulty_, f.x + 51, f.y + 146);
        if (!fee_.empty()) center(fee_, f.x + 50, f.y + 202);
        // The message fills the big box; smaller letters only when it is long.
        const SDL_FRect tr = job_text_rect();
        std::vector<std::string> lines;
        // Large text that runs out of room goes back to the normal size before the small letters
        std::optional<BitmapFont::Cap> normal;
        const BitmapFont* font = &job_text(fonts, text_, tr.w, tr.h, lines);
        if (font != &fonts.standard && fonts.standard.scale() > 1.0f) {
            normal.emplace(1.0f);
            font = &job_text(fonts, text_, tr.w, tr.h, lines);
            if (font != &fonts.standard) normal.reset();
        }
        float y = tr.y;
        for (const auto& l : lines) {
            if (y + float(font->height()) > tr.y + tr.h) break;
            font->draw(d, l, tr.x, y);
            y += float(font->height()) + 1;
        }
        for (size_t i = 0; i < buttons_.size(); ++i) {
            const Btn& b = buttons_[i];
            d.draw(base + b.id + (int(i) == pressed_ ? "dn.png" : "up.png"), b.rect.x, b.rect.y);
        }
        return;
    }
    if (!grown) {
        d.draw(base + "frame.png", f.x, f.y);
    } else {
        const float xs[4] = {0, 100, 140, orig.x}, ys[4] = {0, 60, 120, orig.y};
        grid(d, base + "frame.png", xs, ys, f);
    }
    std::optional<BitmapFont::Cap> normal;
    if (normal_text_) normal.emplace(1.0f);
    const bool signin = style_ == Style::signin;
    const BitmapFont& title_font = signin ? fonts.signin : fonts.dialog_title;
    const BitmapFont& body = signin ? fonts.signin : fonts.dialog;
    // Title in the band along the top (after the "!" badge on the in-game frame).
    float tx = signin ? f.x + 26 : f.x + 42, ty = signin ? f.y + 7 : f.y + 9;
    float tw = grown ? f.w - 57 : 190;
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
