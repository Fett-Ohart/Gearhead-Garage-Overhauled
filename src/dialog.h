// Pop-up boxes (dialogbox.cpp in the original): a framed message with a title, OK / Cancel / Yes / No
// buttons and, for "Enter your name...", a line to type in. Two looks: the blue sign-in frame and the
// yellow in-game frame.
#pragma once
#include <SDL3/SDL.h>

#include <string>
#include <vector>

namespace gh {

class Draw2D;
class BitmapFont;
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
    void allow_skip() { can_skip_ = true; skip_ = false; laid_gen_ = -1; }
    bool skip() const { return can_skip_ && skip_; }
    // A step that can't be undone: Enter answers like Esc (the last button), so only a click says yes.
    void careful() { careful_ = true; }
    SDL_FRect skip_rect() const;
    const std::string& purpose() const { return purpose_; }
    const std::string& typed() const { return typed_; }
    const std::string& title() const { return title_; }
    const std::string& text() const { return text_; }
    const std::vector<Btn>& buttons() const { return buttons_; }
    SDL_FRect frame() const;
    // For other looks (the New Design draws the box itself, on the same places)
    Style style() const { return style_; }
    const std::string& image() const { return image_; }
    const std::string& caption() const { return caption_; }
    const std::string& difficulty() const { return difficulty_; }
    const std::string& fee() const { return fee_; }
    bool is_input() const { return input_; }
    bool can_skip() const { return can_skip_; }
    int pressed() const { return pressed_; }

    // Input. Each returns the id of the button chosen ("" while still open); the box then closes.
    void mouse_down(float x, float y);
    std::string mouse_up(float x, float y);
    void type(const std::string& utf8);  // typed text (only characters the font has are kept)
    std::string key(SDL_Keycode k);      // Enter = OK / Yes, Escape = Cancel / No, Backspace edits

    void draw(Draw2D& d, const Fonts& f) const;

    // Enhanced big pop-up boxes: wider boxes that grow to fit their text, drawn bigger (zoom) so the letters
    // are easy to read. fonts = nullptr: the original sizes. Call again when the Text Size changes.
    static void set_big(const Fonts* fonts, float text_scale);
    static bool big() { return big_fonts_ != nullptr; }
    // The room a zoomed box may fill (640x480 units): the New Design keeps boxes off its top bar and side columns.
    static void set_fit(float w, float h);
    float zoom() const;  // how much bigger than its 640x480 size the box is drawn
    // The job box's message: the lines and the font they are drawn in (the standard font when they fit,
    // smaller letters only when they don't).
    static const BitmapFont& job_text(const Fonts& f, const std::string& text, float w, float h, std::vector<std::string>& lines);
    SDL_FRect job_text_rect() const;  // where the job box's message goes (640x480, before the zoom)

private:
    static const Fonts* big_fonts_;
    static int big_gen_;
    static float fit_w_, fit_h_;
    void layout() const;
    void ensure() const { if (laid_gen_ != big_gen_) layout(); }
    SDL_FPoint unzoom(float x, float y) const;
    mutable int laid_gen_ = -1;
    mutable float fw_ = 0, fh_ = 0, zoom_ = 1;
    mutable bool normal_text_ = false;  // Large text drawn at the normal size: too long for the box otherwise
    std::string finish(const std::string& id);
    Style style_ = Style::game;
    std::string title_, text_, purpose_, typed_, image_, difficulty_, fee_, caption_;  // caption_: the customer's name under the face (Enhanced)
    bool open_ = false, input_ = false;
    size_t max_len_ = 20;
    mutable std::vector<Btn> buttons_;
    int pressed_ = -1;
    bool can_skip_ = false, skip_ = false, skip_down_ = false;
    bool careful_ = false;  // Enter picks the last button too (a step that can't be undone)
};

}  // namespace gh
