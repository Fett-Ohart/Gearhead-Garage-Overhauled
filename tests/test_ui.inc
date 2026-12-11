#include "ui.h"

static bool load_ui(gh::Ui& ui) {
    static gh::AssetPack p;
    if (p.root().empty() && !p.open(assets_dir())) return false;
    return ui.load(p);
}

TEST(ui_loads_all_screens) {
    gh::Ui ui;
    CHECK(load_ui(ui));
    CHECK(ui.current_name() == "signin");
    CHECK(ui.screen_names().size() == 7);
    for (auto& n : ui.screen_names()) {
        CHECK(ui.show(n));
        for (auto& b : ui.current().buttons) CHECK(b.rect.w > 0 && b.rect.h > 0 && b.rect.x + b.rect.w <= 640 && b.rect.y + b.rect.h <= 480);
    }
    CHECK(!ui.show("nowhere"));
}

TEST(ui_click_goes_to_screen) {
    gh::Ui ui;
    if (!load_ui(ui)) { CHECK(false); return; }
    ui.show("workshop");
    // "Go To Car Lot" is the rectangle 522,328 - 640,358 in the game code.
    ui.mouse_down(530, 340);
    CHECK(ui.state(*ui.find("go_carlot")) == 1);   // shows the down art while held
    CHECK(ui.mouse_up(530, 340) == "goto:carlot");
    CHECK(ui.state(*ui.find("go_carlot")) == 0);
}

TEST(ui_release_outside_cancels) {
    gh::Ui ui;
    if (!load_ui(ui)) { CHECK(false); return; }
    ui.show("workshop");
    ui.mouse_down(530, 340);
    ui.mouse_move(300, 300);
    CHECK(ui.state(*ui.find("go_carlot")) == 0);   // dragged off: back to up art
    CHECK(ui.mouse_up(300, 300).empty());
    ui.mouse_down(10, 470);                         // not on a button
    CHECK(ui.mouse_up(10, 470).empty());
}

TEST(ui_disabled_and_groups) {
    gh::Ui ui;
    if (!load_ui(ui)) { CHECK(false); return; }
    // Sign-in: Delete starts disabled, New on the first row asks for a name.
    gh::Button* del = ui.find("delete_mechanic_0");
    CHECK(del && del->disabled && ui.state(*del) == 2);
    if (!del) return;
    ui.mouse_down(float(del->rect.x + 2), float(del->rect.y + 2));
    CHECK(ui.mouse_up(float(del->rect.x + 2), float(del->rect.y + 2)).empty());
    gh::Button* nw = ui.find("new_mechanic_0");
    CHECK(nw != nullptr);
    if (!nw) return;
    ui.mouse_down(float(nw->rect.x + 2), float(nw->rect.y + 2));
    CHECK(ui.mouse_up(float(nw->rect.x + 2), float(nw->rect.y + 2)) == "new_mechanic:0");
    CHECK(ui.find("new_mechanic_9") && ui.find("new_mechanic_9")->rect.y == 162 + 9 * 24);
    // Workshop view tabs: first starts selected; clicking another moves the selection.
    ui.show("workshop");
    CHECK(ui.find("view_complete")->selected);
    ui.mouse_down(150, 60);
    CHECK(ui.mouse_up(150, 60) == "view_engine");
    CHECK(ui.find("view_engine")->selected && !ui.find("view_complete")->selected);
}

TEST(ui_every_screen_reachable_and_back) {
    gh::Ui ui;
    if (!load_ui(ui)) { CHECK(false); return; }
    std::map<std::string, int> reach;
    for (auto& n : ui.screen_names()) {
        ui.show(n);
        for (auto& b : ui.current().buttons)
            if (b.action.rfind("goto:", 0) == 0) { ++reach[b.action.substr(5)]; CHECK(ui.show(b.action.substr(5))); ui.show(n); }
    }
    for (auto& n : ui.screen_names()) CHECK(reach[n] > 0);
}

TEST(ui_3d_views) {
    gh::Ui ui;
    if (!load_ui(ui)) { CHECK(false); return; }
    CHECK(ui.show("workshop") && ui.current().view3d.w == 380 && ui.current().scene.empty());
    CHECK(ui.show("carlot") && ui.current().view3d.w == 465 && ui.current().scene == "carlot");
    CHECK(ui.show("signin") && ui.current().view3d.w == 0);
}
