#include <cstdio>
#include "options.h"
#include <charconv>

namespace gh {

namespace {
bool to_int(const std::string& s, int& out) {
    auto [p, ec] = std::from_chars(s.data(), s.data() + s.size(), out);
    return ec == std::errc() && p == s.data() + s.size();
}
}  // namespace

Options parse_options(const std::vector<std::string>& args) {
    Options o;
    for (size_t i = 0; i < args.size(); ++i) {
        const std::string& a = args[i];
        auto value = [&](std::string& out) {
            if (i + 1 >= args.size()) { o.error = "missing value for " + a; return false; }
            out = args[++i];
            return true;
        };
        std::string v;
        if (a == "--fullscreen") {
            o.fullscreen = true;
            o.fullscreen_set = true;
        } else if (a == "--window") {
            o.fullscreen = false;
            o.fullscreen_set = true;
        } else if (a == "--size") {
            if (!value(v)) break;
            auto x = v.find('x');
            if (x == std::string::npos || !to_int(v.substr(0, x), o.width) || !to_int(v.substr(x + 1), o.height) ||
                o.width < 320 || o.height < 240 || o.width > 16384 || o.height > 16384) {
                o.error = "bad --size '" + v + "' (use e.g. 1920x1080)";
                break;
            }
            o.size_set = true;
        } else if (a == "--frames") {
            if (!value(v)) break;
            if (!to_int(v, o.frames) || o.frames < 0) { o.error = "bad --frames '" + v + "'"; break; }
        } else if (a == "--assets") {
            if (!value(o.assets)) break;
        } else if (a == "--userdir") {
            if (!value(o.userdir)) break;
        } else if (a == "--text-audit") {
            if (!value(o.text_audit)) break;
        } else if (a == "--screenshot") {
            if (!value(o.screenshot)) break;
        } else if (a == "--part-sheets") {
            if (!value(o.part_sheets)) break;
        } else if (a == "--record") {
            // tool helper for the Shop Manual clips: DIR:FROM_MS:EVERY_MS:COUNT (from FROM ms after start, a frame every EVERY ms)
            if (!value(v)) break;
            int nums[3] = {0, 1, 1};
            std::string rest = v;
            bool ok = true;
            for (int i = 2; i >= 0; --i) {
                auto c = rest.rfind(':');
                if (c == std::string::npos || !to_int(rest.substr(c + 1), nums[i])) { ok = false; break; }
                rest = rest.substr(0, c);
            }
            if (!ok || rest.empty() || nums[0] < 0 || nums[1] < 1 || nums[2] < 1 || nums[2] > 999) {
                o.error = "bad --record '" + v + "' (use DIR:FROM_MS:EVERY_MS:COUNT, e.g. clips/x:4000:100:40)";
                break;
            }
            o.record = rest;
            o.record_from = nums[0];
            o.record_every = nums[1];
            o.record_count = nums[2];
        } else if (a == "--screen") {
            if (!value(o.screen)) break;
        } else if (a == "--car") {
            if (!value(o.car)) break;
        } else if (a == "--clicks") {
            if (!value(o.clicks)) break;
        } else if (a == "--type") {
            if (!value(o.type)) break;
        } else if (a == "--pointer") {
            if (!value(v)) break;
            auto c = v.find(',');
            int px = 0, py = 0;
            if (c == std::string::npos || !to_int(v.substr(0, c), px) || !to_int(v.substr(c + 1), py)) {
                o.error = "bad --pointer '" + v + "' (use e.g. 320,240)";
                break;
            }
            o.pointer_x = float(px);
            o.pointer_y = float(py);
        } else if (a == "--camera") {
            // test helper: "dx,dy,wheel" = a right-mouse drag in pixels plus wheel clicks, applied at start
            if (!value(v)) break;
            int d[3] = {0, 0, 0};
            size_t start = 0;
            bool okc = true;
            for (int k = 0; k < 3 && okc; ++k) {
                size_t c = k < 2 ? v.find(',', start) : std::string::npos;
                if (k < 2 && c == std::string::npos) { okc = false; break; }
                okc = to_int(v.substr(start, c == std::string::npos ? std::string::npos : c - start), d[k]);
                start = c + 1;
            }
            if (!okc) { o.error = "bad --camera '" + v + "' (use e.g. 100,-20,2)"; break; }
            o.cam_dx = d[0]; o.cam_dy = d[1]; o.cam_wheel = d[2];
        } else if (a == "--parts") {
            if (!value(o.parts)) break;
        } else if (a == "--look") {
            // test helper: "x,y,z,distance" in car space (x front negative, y up, z left negative)
            if (!value(v)) break;
            if (std::sscanf(v.c_str(), "%f,%f,%f,%f", &o.look[0], &o.look[1], &o.look[2], &o.look[3]) != 4 || o.look[3] <= 0) {
                o.error = "bad --look '" + v + "' (use e.g. -100,0,-4,120)";
                break;
            }
            o.look_set = true;
        } else if (a == "--paint") {
            if (!value(v)) break;
            if (!to_int(v, o.paint) || o.paint < 0) { o.error = "bad --paint '" + v + "' (a color number from 0)"; break; }
        } else if (a == "--scale") {
            if (!value(o.scale)) break;
            if (o.scale != "sharp" && o.scale != "smooth" && o.scale != "pixel") {
                o.error = "bad --scale '" + o.scale + "' (sharp, smooth or pixel)";
                break;
            }
            o.scale_set = true;
        } else if (a == "--help" || a == "-h") {
            o.error = "help";
            break;
        } else {
            o.error = "unknown option '" + a + "'";
            break;
        }
    }
    return o;
}

const char* usage() {
    return "gearhead [--size WxH] [--fullscreen|--window] [--assets DIR] [--userdir DIR] [--screen NAME]\n"
           "         [--scale sharp|smooth|pixel] [--frames N] [--screenshot FILE]\n"
           "Keys: F1/F2/F3 = sharp/smooth/pixel scaling, F11 = fullscreen, Esc = menu\n";
}

}  // namespace gh
