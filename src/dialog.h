// Pop-up boxes (dialogbox.cpp in the original): a framed message with a title, OK / Cancel / Yes / No
// buttons and, for "Enter your name...", a line to type in. Two looks: the blue sign-in frame and the
// yellow in-game frame.
#pragma once
#include <SDL3/SDL.h>

#include <string>
#include <vector>

namespace gh {

class Draw2D;
struct Fonts;

class Dialog {
public:
    enum class Style { signin, game, job };
    struct Btn {
        std::string id;   // "ok", "cancel", "yes", "no", "restart"
        SDL_FRect rect{};
    };

    // purpose: what the answer is for (the caller's own key, e.g. "delete:3").
    static Dialog message(Style s, std::string title, std::string text, std::string purpose = {});
    static Dialog confirm(Style s, std::string title, std::string text, std::string purpose,
                          const char* yes = "yes", const char* no = "no");
    static Dialog input(Style s, std::string title, std::string prompt, std::string purpose, size_t max_len = 20);
    // The job box (Overlays/Job/JobFrame): customer picture, difficulty, fee and the message.
    static Dialog job(std::string title, std::string text, std::string image, std::string difficulty, std::string fee,
                      std::string purpose, std::vector<std::string> buttons, std::string caption = {});

    bool open() const { return open_; }
    // Enhanced: a "Don't ask again" tick line on a confirm box. skip(): it was ticked.
    void allow_skip() { can_skip_ = true; skip_ = false; }
    bool skip() const { return can_skip_ && skip_; }
    SDL_FRect skip_rect() const;
    const std::string& purpose() const { return purpose_; }
    const std::string& typed() const { return typed_; }
    const std::string& title() const { return title_; }
    const std::string& text() const { return text_; }
    const std::vector<Btn>& buttons() const { return buttons_; }
    SDL_FRect frame() const;

    // Input. Each returns the id of the button chosen ("" while still open); the box then closes.
    void mouse_down(float x, float y);
    std::string mouse_up(float x, float y);
    void type(const std::string& utf8);  // typed text (only characters the font has are kept)
    std::string key(SDL_Keycode k);      // Enter = OK / Yes, Escape = Cancel / No, Backspace edits

    void draw(Draw2D& d, const Fonts& f) const;

private:
    void layout();
    std::string finish(const std::string& id);
    Style style_ = Style::game;
    std::string title_, text_, purpose_, typed_, image_, difficulty_, fee_, caption_;  // caption_: the customer's name under the face (Enhanced)
    bool open_ = false, input_ = false;
    size_t max_len_ = 20;
    std::vector<Btn> buttons_;
    int pressed_ = -1;
    bool can_skip_ = false, skip_ = false, skip_down_ = false;
};

}  // namespace gh
