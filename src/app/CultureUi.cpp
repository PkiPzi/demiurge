#include "app/CultureUi.hpp"
#include "app/BannerW1.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>

#include "app/Icons.hpp"

namespace dm {

namespace {

uint32_t mixBits(uint32_t x) {
    x ^= x >> 16, x *= 0x7feb352dU, x ^= x >> 15, x *= 0x846ca68bU, x ^= x >> 16;
    return x;
}

ImU32 rgb(float r, float g, float b, float m = 1.f) { return IM_COL32(int(std::min(255.f, r * m)), int(std::min(255.f, g * m)), int(std::min(255.f, b * m)), 255); }

void hsv(float h, float s, float v, float& r, float& g, float& b) { ImGui::ColorConvertHSVtoRGB(h, s, v, r, g, b); r *= 255.f, g *= 255.f, b *= 255.f; }

const ImVec4 kCreedCol[CREEDS] = {{0.86f, 0.68f, 0.24f, 1}, {0.80f, 0.30f, 0.26f, 1}, {0.30f, 0.52f, 0.86f, 1}, {0.60f, 0.42f, 0.86f, 1}, {0.42f, 0.78f, 0.56f, 1}};
const ImU32 kTopicCol[BKT_COUNT] = {IM_COL32(120, 190, 90, 255), IM_COL32(220, 100, 90, 255), IM_COL32(120, 210, 190, 255), IM_COL32(90, 150, 230, 255),
                                   IM_COL32(190, 190, 200, 255), IM_COL32(180, 120, 240, 255), IM_COL32(230, 190, 90, 255), IM_COL32(240, 230, 150, 255)};

} // namespace

void drawFaithEmblem(ImDrawList* dl, ImVec2 p, float cell, const Religion& r, uint16_t id) {
    constexpr int N = 12;
    const ImVec4 base = kCreedCol[r.creed % CREEDS];
    const float R = base.x * 255.f, G = base.y * 255.f, B = base.z * 255.f;
    const ImU32 field = rgb(R, G, B, 0.55f), rim = rgb(R, G, B, 1.f), dark = rgb(R, G, B, 0.28f), light = IM_COL32(250, 244, 226, 255);
    uint32_t h = mixBits(uint32_t(id) * 2654435761u + 77u);
    bool glyph[N][N / 2] = {}; // left half; the right is its mirror
    for (int y = 2; y < N - 2; ++y)
        for (int x = 2; x < N / 2; ++x) h = mixBits(h + 1), glyph[y][x] = (h & 3) < 2;
    for (int y = 3; y < N - 3; ++y) glyph[y][N / 2 - 1] = true; // a spine down the middle so every symbol stands
    for (int y = 0; y < N; ++y)
        for (int x = 0; x < N; ++x) {
            const float dx = (float(x) - 5.5f) / 6.f, dy = (float(y) - 5.5f) / 6.f, ax = std::fabs(dx), ay = std::fabs(dy);
            float d; // distance in the creed's shape: 1 is the edge
            switch (r.creed % CREEDS) {
                case 0: d = std::sqrt(dx * dx + dy * dy); break;                      // harvest: a sun disc
                case 1: d = ax + ay; break;                                           // war: a diamond
                case 2: d = std::max(ax, dy > 0 ? ax + dy * 0.75f : ay * 0.9f); break; // tide: a shield
                case 3: d = std::max(std::max(ax, ay), (ax + ay) * 0.72f); break;     // scholars: an octagon
                default: d = std::max(ax * 1.1f, ay * 0.7f + ax * 0.55f); break;      // mercy: a lantern-like hexagon
            }
            if (d > 1.02f) continue;
            ImU32 col = d > 0.86f ? rim : field;
            if (d <= 0.86f && x >= 2 && x < N - 2 && y >= 2 && y < N - 2 && glyph[y][x < N / 2 ? x : N - 1 - x]) col = light;
            if (d > 0.86f && (x + y) % 4 == 0 && (r.traits >> ((x + y) / 4 % FTRAITS) & 1)) col = dark; // a notch in the rim for each blessing
            dl->AddRectFilled({p.x + float(x) * cell, p.y + float(y) * cell}, {p.x + float(x + 1) * cell, p.y + float(y + 1) * cell}, col);
        }
}

void drawCultureEmblem(ImDrawList* dl, ImVec2 p, float cell, const Culture& c, uint16_t id) {
    constexpr int N = 12;
    uint32_t h = mixBits(uint32_t(id) * 40503u + 5u);
    for (char ch : c.name) h = mixBits(h * 31u + uint32_t(static_cast<unsigned char>(ch)));
    float r, g, b;
    hsv(float(h & 255) / 255.f, 0.55f, 0.78f, r, g, b);
    const ImU32 field = rgb(r, g, b, 0.9f), rim = rgb(r, g, b, 0.45f), stripe = rgb(r, g, b, 0.68f), ink = IM_COL32(248, 242, 224, 255);
    const int pattern = int((h >> 9) % 3);
    uint32_t rows[6]; // the culture's "writing": bits from its name, mirrored
    for (int i = 0; i < 6; ++i) rows[i] = mixBits(h + uint32_t(i) * 977u + uint32_t(c.name.size()));
    for (int y = 0; y < N; ++y)
        for (int x = 0; x < N; ++x) {
            if ((x == 0 || x == N - 1) && (y == 0 || y == N - 1)) continue; // cut corners
            ImU32 col = field;
            if (x == 0 || x == N - 1 || y == 0 || y == N - 1) col = rim;
            else if (y == 1) col = stripe;
            else if (pattern == 0 && (x == 1 || x == N - 2)) col = stripe;
            else if (pattern == 1 && y >= N - 3) col = stripe;
            else if (pattern == 2 && (x + y) % 5 == 0) col = stripe;
            if (y >= 3 && y <= 8 && x >= 3 && x <= 8) {
                const int rx = x < 6 ? x - 3 : 8 - x; // 0..2, mirrored
                if (rows[y - 3] >> (rx * 2) & 1 && (x != 3 || y != 3)) col = ink;
            }
            dl->AddRectFilled({p.x + float(x) * cell, p.y + float(y) * cell}, {p.x + float(x + 1) * cell, p.y + float(y + 1) * cell}, col);
        }
    for (int t = 0, n = 0; t < CTRAITS && n < 4; ++t) // a pip along the bottom for each trait
        if (c.traits >> t & 1) dl->AddRectFilled({p.x + float(2 + n * 2) * cell, p.y + float(N - 2) * cell + cell * 0.2f}, {p.x + float(3 + n * 2) * cell, p.y + float(N - 1) * cell}, ink), ++n;
}

bool drawFaithsWindow(const World& w, bool& open, float scale, int& tab, float& fx, float& fy) {
    if (!open) return false;
    bool flew = false;
    const ImVec2 disp = ImGui::GetIO().DisplaySize;
    ImGui::SetNextWindowSize({640 * scale, 500 * scale}, ImGuiCond_Appearing);
    ImGui::SetNextWindowPos({disp.x * 0.5f, disp.y * 0.48f}, ImGuiCond_Appearing, {0.5f, 0.5f});
    bool keep = true;
    ImGui::Begin(ICON_STAR "  Faiths and cultures", &keep, ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_HorizontalScrollbar);
    // live counts straight from the villages
    std::vector<int> fPop(w.religions.size() + 1, 0), fVil(w.religions.size() + 1, 0), cPop(w.cultures.size() + 1, 0), cVil(w.cultures.size() + 1, 0);
    std::vector<const Village*> fBig(w.religions.size() + 1, nullptr), cBig(w.cultures.size() + 1, nullptr);
    for (const Village& v : w.villages) {
        if (!v.alive || v.planned) continue;
        if (v.faith && v.faith <= w.religions.size()) fPop[v.faith] += v.pop, ++fVil[v.faith], fBig[v.faith] = !fBig[v.faith] || v.pop > fBig[v.faith]->pop ? &v : fBig[v.faith];
        if (v.culture && v.culture <= w.cultures.size()) cPop[v.culture] += v.pop, ++cVil[v.culture], cBig[v.culture] = !cBig[v.culture] || v.pop > cBig[v.culture]->pop ? &v : cBig[v.culture];
    }
    // one row: an emblem, then lines of text; returns true if it was clicked
    auto row = [&](const char* id, auto&& emblem, auto&& text) {
        const ImVec2 p = ImGui::GetCursorScreenPos();
        const float h = std::max(46 * scale, 3 * ImGui::GetTextLineHeightWithSpacing() + 4 * scale);
        const bool clicked = ImGui::Selectable(id, false, 0, {0, h});
        const bool hovered = ImGui::IsItemHovered();
        emblem(ImVec2(p.x + 3 * scale, p.y + 3 * scale), h / 15.f);
        ImGui::SetCursorScreenPos({p.x + h * 0.95f, p.y + 1 * scale});
        ImGui::BeginGroup();
        text();
        ImGui::EndGroup();
        ImGui::SetCursorScreenPos({p.x, p.y + h + 2 * scale});
        ImGui::Dummy({0, 0});
        return std::pair<bool, bool>(clicked, hovered);
    };
    auto fly = [&](const Village* v) { if (v) fx = float(v->x), fy = float(v->y), flew = true; };
    if (ImGui::BeginTabBar("##faiths")) {
        auto tabItem = [&](int index, const char* label, auto&& body) { // `tab` is a one-off request to open a tab (-1 = none)
            if (ImGui::BeginTabItem(label, nullptr, tab == index ? ImGuiTabItemFlags_SetSelected : 0)) {
                body();
                ImGui::EndTabItem();
            }
        };
        tabItem(0, "Faiths", [&] {
            ImGui::BeginChild("faiths", {0, 0}, 0, ImGuiWindowFlags_HorizontalScrollbar);
            std::vector<size_t> order;
            for (size_t i = 0; i < w.religions.size(); ++i)
                if (fPop[i + 1] > 0) order.push_back(i);
            std::sort(order.begin(), order.end(), [&](size_t a, size_t b) { return fPop[a + 1] > fPop[b + 1]; });
            if (order.empty()) ImGui::TextDisabled("No faith has followers yet.");
            for (size_t i : order) {
                const Religion& r = w.religions[i];
                char id[24];
                std::snprintf(id, sizeof id, "##f%zu", i);
                auto res = row(id, [&](ImVec2 p, float c) { drawFaithEmblem(ImGui::GetWindowDrawList(), p, c, r, uint16_t(i + 1)); }, [&] {
                    ImGui::TextColored(kCreedCol[r.creed % CREEDS], "%s", r.name.c_str());
                    ImGui::TextDisabled("%s  -  %d followers in %d village%s%s%s", kCreedNames[r.creed % CREEDS], fPop[i + 1], fVil[i + 1], fVil[i + 1] == 1 ? "" : "s",
                                        r.parent ? "  -  schism of " : "", r.parent && r.parent <= w.religions.size() ? w.religions[r.parent - 1].name.c_str() : "");
                    std::string t;
                    for (int b = 0; b < FTRAITS; ++b)
                        if (r.traits >> b & 1) t += (t.empty() ? "" : "  -  ") + std::string(traitInfo(TS_FAITH, b).name);
                    ImGui::Text("%s", t.empty() ? "no blessings" : t.c_str());
                });
                if (res.second) {
                    ImGui::BeginTooltip();
                    { const ImVec2 bp = ImGui::GetCursorScreenPos(); drawFaithBanner(ImGui::GetWindowDrawList(), bp, 2.f * scale, r, uint16_t(i + 1)); ImGui::Dummy({22 * scale, 30 * scale}); ImGui::SameLine(); }
                    ImGui::TextUnformatted(kCreedHelp[r.creed % CREEDS]);
                    for (int b = 0; b < FTRAITS; ++b)
                        if (r.traits >> b & 1) ImGui::Text("%s: %s", traitInfo(TS_FAITH, b).name, traitInfo(TS_FAITH, b).help);
                    ImGui::TextDisabled("Holy day in %s. Temples and shrines carry the faith to neighbouring villages.", kSeasonNames[r.holy % 4]);
                    ImGui::EndTooltip();
                }
                if (res.first) fly(fBig[i + 1]);
            }
            ImGui::EndChild();
        });
        tabItem(1, "Cultures", [&] {
            ImGui::BeginChild("cultures", {0, 0}, 0, ImGuiWindowFlags_HorizontalScrollbar);
            std::vector<size_t> order;
            for (size_t i = 0; i < w.cultures.size(); ++i)
                if (cPop[i + 1] > 0) order.push_back(i);
            std::sort(order.begin(), order.end(), [&](size_t a, size_t b) { return cPop[a + 1] > cPop[b + 1]; });
            if (order.empty()) ImGui::TextDisabled("No culture has people yet.");
            for (size_t i : order) {
                const Culture& c = w.cultures[i];
                char id[24];
                std::snprintf(id, sizeof id, "##c%zu", i);
                auto res = row(id, [&](ImVec2 p, float cs) { drawCultureEmblem(ImGui::GetWindowDrawList(), p, cs, c, uint16_t(i + 1)); }, [&] {
                    ImGui::Text("%s  (%s)", c.name.c_str(), kKinds[c.kind].name);
                    ImGui::TextDisabled("%d people in %d village%s  -  %s in %s%s%s", cPop[i + 1], cVil[i + 1], cVil[i + 1] == 1 ? "" : "s", kFestivalNames[c.festSeason % 4], kSeasonNames[c.festSeason % 4],
                                        c.parent ? "  -  branch of the " : "", c.parent && c.parent <= w.cultures.size() ? w.cultures[c.parent - 1].name.c_str() : "");
                    std::string t;
                    for (int b = 0; b < CTRAITS; ++b)
                        if (c.traits >> b & 1) t += (t.empty() ? "" : "  -  ") + std::string(traitInfo(TS_CULTURE, b).name);
                    ImGui::Text("%s", t.c_str());
                });
                if (res.second) {
                    ImGui::BeginTooltip();
                    { const ImVec2 bp = ImGui::GetCursorScreenPos(); drawCultureBanner(ImGui::GetWindowDrawList(), bp, 2.f * scale, c, uint16_t(i + 1)); ImGui::Dummy({22 * scale, 30 * scale}); ImGui::SameLine(); }
                    ImGui::BeginGroup();
                    ImGui::TextDisabled("Chooses its chiefs and rulers by: %s", kCultureRuleNames[w.cultureRule(uint16_t(i + 1))]);
                    ImGui::TextDisabled("(unless the realm has a succession custom of its own; a dice roll can tip a close call)");
                    ImGui::EndGroup();
                    for (int b = 0; b < CTRAITS; ++b)
                        if (c.traits >> b & 1) ImGui::Text("%s: %s", traitInfo(TS_CULTURE, b).name, traitInfo(TS_CULTURE, b).help);
                    std::string tongue, names;
                    for (int s = 0; s < 8; ++s) tongue += (s ? " . " : "") + std::string(c.eras.back().syl[s]);
                    for (uint32_t s = 0; s < 4; ++s) names += (s ? ", " : "") + w.nameFor(w.nextId + 7 * s, c.kind, uint16_t(i + 1));
                    ImGui::Separator();
                    ImGui::TextDisabled("Tongue: %s", tongue.c_str());
                    ImGui::TextDisabled("Names today: %s", names.c_str());
                    ImGui::TextDisabled("The tongue has drifted %d time%s since it was first spoken.", int(c.eras.size()) - 1, c.eras.size() == 2 ? "" : "s");
                    ImGui::EndTooltip();
                }
                if (res.first) fly(cBig[i + 1]);
            }
            ImGui::EndChild();
        });
        tabItem(2, "Festivals", [&] {
            ImGui::BeginChild("festivals", {0, 0}, 0, ImGuiWindowFlags_HorizontalScrollbar);
            const int now = int(w.season() * 4.f) % 4;
            ImGui::TextDisabled("It is %s. Every culture keeps a festival and every faith a holy day.", kSeasonNames[now]);
            for (int s = 0; s < 4; ++s) {
                ImGui::Separator();
                ImGui::TextColored(s == now ? ImVec4(1.f, 0.85f, 0.4f, 1.f) : ImVec4(0.8f, 0.82f, 0.88f, 1.f), "%s  -  %s", kSeasonNames[s], kFestivalNames[s]);
                ImGui::TextDisabled("%s", s == 0 ? "Everyone eats well: stores swell." : s == 1 ? "Games sharpen the young: fighters gain skill." : s == 2 ? "Stores and stone for the year." : "Lanterns lift spirits and the realm learns.");
                for (size_t i = 0; i < w.cultures.size(); ++i)
                    if (w.cultures[i].festSeason == s && cVil[i + 1] > 0) ImGui::BulletText("The %s  (%d villages)", w.cultures[i].name.c_str(), cVil[i + 1]);
                for (size_t i = 0; i < w.religions.size(); ++i)
                    if (w.religions[i].holy == s && fVil[i + 1] > 0 && w.religions[i].traits) {
                        int first = 0;
                        while (!(w.religions[i].traits >> first & 1)) ++first;
                        ImGui::BulletText("%s: %s  (%d villages)", w.religions[i].name.c_str(), traitInfo(TS_FAITH, first).name, fVil[i + 1]);
                    }
            }
            ImGui::EndChild();
        });
        tabItem(3, "Library", [&] {
            static int topic = -1;
            int shelved = 0, carried = 0, lost = 0, burned = 0;
            for (const Book& b : w.books) ++(b.state == BS_SHELVED ? shelved : b.state == BS_CARRIED ? carried : b.state == BS_LOST ? lost : burned);
            ImGui::TextDisabled("%d shelved, %d on the road, %d lost, %d burned", shelved, carried, lost, burned);
            static const char* names[BKT_COUNT + 1] = {"All topics", "Husbandry", "Warcraft", "Medicine", "Seafaring", "Mechanics", "Sorcery", "History", "Theology"};
            int sel = topic + 1;
            ImGui::SetNextItemWidth(160 * scale);
            if (ImGui::Combo("##topic", &sel, names, BKT_COUNT + 1)) topic = sel - 1;
            ImGui::BeginChild("books", {0, 0}, 0, ImGuiWindowFlags_HorizontalScrollbar);
            int shown = 0;
            for (size_t i = w.books.size(); i-- > 0 && shown < 250;) {
                const Book& b = w.books[i];
                if (topic >= 0 && b.topic != topic) continue;
                ++shown;
                const Village* at = b.at && b.at <= w.villages.size() ? &w.villages[b.at - 1] : nullptr;
                const Village* home = b.home && b.home <= w.villages.size() ? &w.villages[b.home - 1] : nullptr;
                const ImVec2 p = ImGui::GetCursorScreenPos();
                ImGui::PushID(int(i));
                const bool clicked = ImGui::Selectable("##b", false, 0, {0, 34 * scale});
                if (ImGui::IsItemHovered()) ImGui::SetTooltip("%s: %s", kBookTopicNames[b.topic], kBookTopicHelp[b.topic]);
                ImGui::PopID();
                ImDrawList* dl = ImGui::GetWindowDrawList();
                dl->AddRectFilled({p.x + 3 * scale, p.y + 3 * scale}, {p.x + 13 * scale, p.y + 29 * scale}, kTopicCol[b.topic % BKT_COUNT]);
                dl->AddRect({p.x + 3 * scale, p.y + 3 * scale}, {p.x + 13 * scale, p.y + 29 * scale}, IM_COL32(30, 24, 20, 255));
                dl->AddRectFilled({p.x + 5 * scale, p.y + 7 * scale}, {p.x + 11 * scale, p.y + 9 * scale}, IM_COL32(250, 244, 226, 230));
                const bool gone = b.state == BS_LOST || b.state == BS_BURNED;
                const ImU32 tc = gone ? IM_COL32(150, 150, 160, 255) : IM_COL32(236, 236, 242, 255);
                char line[200];
                std::snprintf(line, sizeof line, "\"%s\"  (%s)", b.title.c_str(), kBookTopicNames[b.topic % BKT_COUNT]);
                dl->AddText({p.x + 20 * scale, p.y + 2 * scale}, tc, line);
                const std::string author = b.author ? w.nameFor(b.author, b.kind, b.culture) : "the gods";
                const char* state = b.state == BS_SHELVED ? "shelved in " : b.state == BS_CARRIED ? "on the road to " : b.state == BS_LOST ? "lost near " : "burned in ";
                std::snprintf(line, sizeof line, "by %s of %s, year %lld; %s%s", author.c_str(), home ? home->name.c_str() : "?", (long long)(b.written / YEAR) + 1, state, at ? at->name.c_str() : "?");
                dl->AddText({p.x + 20 * scale, p.y + 17 * scale}, IM_COL32(150, 154, 170, 255), line);
                if (clicked && at) fx = float(at->x), fy = float(at->y), flew = true;
            }
            if (!shown) ImGui::TextDisabled("Towns raise libraries; scholars write books that keep a realm learning.");
            ImGui::EndChild();
        });
        ImGui::EndTabBar();
        tab = -1;
    }
    ImGui::End();
    open = keep;
    return flew;
}

} // namespace dm
