#include "ui.h"

#include <cmath>

#include "font.h"

#include "draw2d.h"

namespace gh {

bool Ui::load(const AssetPack& pack, const std::string& rel) {
    auto j = pack.load_json(rel);
    if (!j) { error_ = pack.error(); return false; }
    try {
        click_sound_ = j->value("click_sound", "");
        for (auto& [name, s] : (*j)["screens"].items()) {
            Screen sc;
            sc.name = name;
            sc.background = s.at("background").get<std::string>();
            sc.up = s.value("up", sc.background);
            sc.dn = s.value("dn", sc.up);
            if (s.contains("view3d")) {
                const auto& v = s["view3d"];
                sc.view3d = SDL_Rect{v.at(0).get<int>(), v.at(1).get<int>(), v.at(2).get<int>(), v.at(3).get<int>()};
            }
            sc.scene = s.value("scene", "");
            sc.sky = s.value("sky", "");
            for (auto& b : s.at("buttons")) {
                Button bt;
                bt.id = b.at("id").get<std::string>();
                bt.label = b.value("label", bt.id);
                bt.action = b.value("action", "");
                bt.group = b.value("group", "");
                bt.sound = b.value("sound", "");
                bt.disabled = b.value("disabled", false);
                if (b.contains("rect")) {
                    const auto& r = b.at("rect");
                    int x1 = r.at(0), y1 = r.at(1), x2 = r.at(2), y2 = r.at(3);
                    bt.rect = SDL_Rect{x1, y1, x2 - x1, y2 - y1};
                } else {
                    bt.hotspot = false;
                    bt.images = b.at("images").get<std::vector<std::string>>();
                    auto img = pack.load_image(bt.images.at(0));
                    if (!img) { error_ = pack.error(); return false; }
                    bt.rect = SDL_Rect{b.at("pos").at(0).get<int>(), b.at("pos").at(1).get<int>(), img->width, img->height};
                }
                sc.buttons.push_back(std::move(bt));
            }
            // In each group the first button starts selected, as the game's tabs do.
            std::map<std::string, bool> seen;
            for (auto& bt : sc.buttons)
                if (!bt.group.empty() && !seen[bt.group]) { bt.selected = true; seen[bt.group] = true; }
            screens_[name] = std::move(sc);
        }
        std::string start = j->value("start", "");
        if (!show(start)) { error_ = "start screen '" + start + "' not found"; return false; }
    } catch (const std::exception& e) {
        error_ = std::string("bad screen data in ") + rel + ": " + e.what();
        return false;
    }
    return true;
}

bool Ui::show(const std::string& screen) {
    if (!screens_.count(screen)) return false;
    current_ = screen;
    pressed_ = -1;
    inside_ = false;
    return true;
}

std::vector<std::string> Ui::screen_names() const {
    std::vector<std::string> out;
    for (auto& [k, v] : screens_) out.push_back(k);
    return out;
}

Button* Ui::find(const std::string& id) {
    for (auto& b : screens_.at(current_).buttons)
        if (b.id == id) return &b;
    return nullptr;
}

Button* Ui::find_in(const std::string& screen, const std::string& id) {
    auto it = screens_.find(screen);
    if (it == screens_.end()) return nullptr;
    for (auto& b : it->second.buttons)
        if (b.id == id) return &b;
    return nullptr;
}

int Ui::hit(float x, float y) const {
    const auto& bs = current().buttons;
    for (int i = int(bs.size()) - 1; i >= 0; --i) {
        if (bs[i].hidden) continue;
        const SDL_Rect& r = bs[i].rect;
        if (x >= r.x && y >= r.y && x < r.x + r.w && y < r.y + r.h) return i;
    }
    return -1;
}

void Ui::mouse_move(float x, float y) {
    if (pressed_ >= 0) inside_ = hit(x, y) == pressed_;
}

void Ui::mouse_down(float x, float y) {
    int i = hit(x, y);
    if (i >= 0 && current().buttons[i].disabled) i = -1;
    pressed_ = i;
    inside_ = i >= 0;
}

std::string Ui::mouse_up(float x, float y) {
    int i = pressed_;
    pressed_ = -1;
    inside_ = false;
    if (i < 0 || hit(x, y) != i) return "";
    auto& bs = screens_.at(current_).buttons;
    Button& b = bs[i];
    if (!b.group.empty()) {
        for (auto& o : bs)
            if (o.group == b.group) o.selected = false;
        b.selected = true;
    }
    return b.action;
}

int Ui::state(const Button& b) const {
    if (b.disabled) return 2;
    if (b.selected) return 1;
    const auto& bs = current().buttons;
    if (pressed_ >= 0 && inside_ && &bs[pressed_] == &b) return 1;
    return 0;
}

void Ui::draw(Draw2D& d) const {
    const Screen& s = current();
    if (!s.background.empty()) d.draw_background(s.background);
    for (const auto& b : s.buttons) {
        if (b.hidden) continue;
        int st = state(b);
        if (b.text && text_skin && text_skin(b, st)) continue;
        if (b.text) {  // like the sign-in screen's own buttons: dark frame on white, pressed = shaded and moved
            SDL_FRect r{float(b.rect.x), float(b.rect.y), float(b.rect.w), float(b.rect.h)};
            d.fill_rect(r, st == 1 ? d.signin_light() : SDL_Color{255, 255, 255, 255});
            d.frame_rect(r, st == 2 ? SDL_Color{160, 160, 170, 255} : SDL_Color{24, 24, 32, 255});
            d.frame_rect({r.x + 2, r.y + 2, r.w - 4, r.h - 4}, st == 2 ? SDL_Color{190, 190, 200, 255} : SDL_Color{24, 24, 32, 255});
            if (text_font_) {
                int w = text_font_->width(b.label);
                float o = st == 1 ? 1.0f : 0.0f;
                text_font_->draw(d, b.label, std::round(r.x + (r.w - float(w)) / 2 + o),
                                 std::round(r.y + (r.h - float(text_font_->height())) / 2 + o));
            }
        } else if (b.hotspot) {
            const std::string& art = st == 1 ? s.dn : st == 2 ? s.background : s.up;
            SDL_FRect src{float(b.rect.x), float(b.rect.y), float(b.rect.w), float(b.rect.h)};
            d.draw_part(art, src, src.x, src.y);
        } else {
            d.draw(b.images.at(size_t(st) < b.images.size() ? size_t(st) : 0), float(b.rect.x), float(b.rect.y));
        }
    }
}

}  // namespace gh
