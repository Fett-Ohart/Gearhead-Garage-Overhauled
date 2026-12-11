#include "check.h"
#include "test_options.inc"
#include "test_assets.inc"
#include "test_draw2d.inc"
#include "test_ui.inc"
#include "test_settings.inc"
#include "test_robustness.inc"
#include "test_model.inc"
#include "test_camera.inc"
#include "test_scene.inc"
#include "test_tags.inc"
#include "test_paint.inc"

int main() { return check::run_all(); }
