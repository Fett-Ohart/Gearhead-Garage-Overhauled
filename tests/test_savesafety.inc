// Save safety (gap check P4): a damaged save is set aside and the newest good copy is loaded instead.
TEST(save_safety_rescue) {
    auto dir = std::filesystem::temp_directory_path() / "gh_savesafety_test";
    std::filesystem::remove_all(dir);
    {
        gh::Roster r(dir);
        r.load();
        gh::Mechanic* m = r.create(1, "Fett");
        CHECK(m != nullptr);
        m->cash = 111;
        CHECK(r.save(*m));
        m->cash = 222;
        CHECK(r.save(*m));  // the 111 save is now 1.json.prev
        auto prev = r.file(1);
        prev += ".prev";
        CHECK(std::filesystem::exists(prev));
        { std::ofstream(r.file(1), std::ios::trunc) << "{\"name\": \"Fe"; }  // cut off mid-write
        gh::Roster again(dir);
        again.load();
        CHECK(again.at(1) && again.at(1)->name == "Fett" && again.at(1)->cash == 111.0f);
        CHECK(again.recovered().size() == 1);
        auto bad = again.file(1);
        bad += ".damaged";
        CHECK(std::filesystem::exists(bad));
        // The repaired save reads again with nothing to rescue.
        gh::Roster third(dir);
        third.load();
        CHECK(third.at(1) && third.recovered().empty());
    }
    {   // no .prev: falls back to the newest autosave
        gh::Roster r(dir);
        r.load();
        gh::Mechanic* m = r.at(1) ? &*r.at(1) : nullptr;
        CHECK(m != nullptr);
        if (m) {
            m->cash = 333;
            CHECK(r.save(*m));
            CHECK(gh::autosave(gh::u8str(dir), 1, "Dec 13  9:00 PM"));
            auto prev = r.file(1);
            prev += ".prev";
            std::filesystem::remove(prev);
            { std::ofstream(r.file(1), std::ios::trunc) << "garbage"; }
            gh::Roster again(dir);
            again.load();
            CHECK(again.at(1) && again.at(1)->cash == 333.0f);
            CHECK(again.recovered().size() == 1 && again.recovered()[0].find("autosave from Dec 13") != std::string::npos);
        }
    }
    {   // remove() clears the side files too
        gh::Roster r(dir);
        r.load();
        r.remove(1);
        auto bad = r.file(1);
        bad += ".damaged";
        CHECK(!std::filesystem::exists(r.file(1)) && !std::filesystem::exists(bad));
    }
    std::filesystem::remove_all(dir);
}
