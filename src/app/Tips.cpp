#include "app/Tips.hpp"

#include <algorithm>
#include <cmath>
#include <filesystem>
#include <fstream>

#include "app/Achievements.hpp"
#include "app/Icons.hpp"
#include "app/PixelBuildings.hpp"
#include "imgui_internal.h"
#include "app/PxDraw.hpp"

namespace dm {
namespace {

struct Tip { const char* window; const char* title; const char* text; };
const Tip kTips[] = {
    {"palette", "Pick a tab", "Terrain shapes the land. Creatures, Peoples, Powers, Disasters and Sorcery fill it with life and drama. Genes rewrites whole species; World holds laws, saving and the new-world dials."},
    {"palette", "Use a tool", "Click a tool, then click or drag on the map. The Brush slider (or [ and ]) sets its size. Click the active tool again to put it away. Ctrl+K finds any tool by name."},
    {"top", "Time and menu", "Space pauses and 1 to 5 set the speed (5 is Max). Menu (F10) saves, loads and starts scenarios. Laws switches whole rules of the world on and off."},
    {"minimap", "The minimap", "Click it to jump the camera. The wheel zooms, right-drag or WASD pans, F fits the map. Under it: Achievements and the other windows."},
    {"realms", "Realms", "Every kingdom is listed here. Click one for its details; click a ruler's name to follow them with the camera."},
    {"history", "What happened", "The latest events. Click one to fly to where it happened, or open the full chronicle."},
    {"palette", "Look closer", "Esc picks the Inspect tool: click anyone to see who they are, edit their traits and kit, or follow them. Earn medals as you play; Scenarios in the menu give you goals."},
};
constexpr int kCount = int(sizeof kTips / sizeof kTips[0]);
int step = -1;
std::string flagFile;
bool pending = false;

void finish(bool done) {
    if (done) medals().noteStat(SK_TIPS, 1);
    step = -1;
    if (!flagFile.empty()) std::ofstream(flagFile) << "seen\n";
}

} // namespace

void tipsInit(const std::string& dir, int forceStep, bool firstRun) {
    flagFile = dir + "tips.txt";
    pending = firstRun && !std::filesystem::exists(flagFile);
    if (forceStep >= 0) step = std::min(forceStep, kCount - 1), pending = false;
}
void tipsMaybeStart() {
    if (pending) pending = false, step = 0;
}
void tipsStart() { step = 0; }
bool tipsActive() { return step >= 0; }

void drawTips(float scale) {
    if (step < 0) return;
    const Tip& t = kTips[step];
    const ImVec2 disp = ImGui::GetIO().DisplaySize;
    ImRect target({disp.x * 0.5f - 60 * scale, disp.y * 0.5f - 40 * scale}, {disp.x * 0.5f + 60 * scale, disp.y * 0.5f + 40 * scale});
    if (const ImGuiWindow* win = ImGui::FindWindowByName(t.window))
        if (win->Active && !win->Hidden) target = ImRect(win->Pos, {win->Pos.x + win->Size.x, win->Pos.y + win->Size.y});
    ImDrawList* dl = ImGui::GetForegroundDrawList();
    const float pulse = 0.5f + 0.5f * std::sin(float(ImGui::GetTime()) * 4.f);
    dl->AddRect({target.Min.x - 3, target.Min.y - 3}, {target.Max.x + 3, target.Max.y + 3}, IM_COL32(255, 214, 96, int(120 + 135 * pulse)), 0.f, 0, 3.f);
    // the card goes above the target if the target is low on the screen, below it otherwise
    const float cw = 360 * scale, ch = 150 * scale;
    const bool above = (target.Min.y + target.Max.y) * 0.5f > disp.y * 0.5f;
    ImVec2 pos((target.Min.x + target.Max.x) * 0.5f - cw * 0.5f, above ? target.Min.y - ch - 56 * scale : target.Max.y + 56 * scale);
    pos.x = std::clamp(pos.x, 10.f * scale, disp.x - cw - 10 * scale), pos.y = std::clamp(pos.y, 10.f * scale, disp.y - ch - 10 * scale);
    const ImVec2 from(pos.x + cw * 0.5f, above ? pos.y + ch : pos.y);
    const ImVec2 to(std::clamp(from.x, target.Min.x, target.Max.x), above ? target.Min.y - 4 : target.Max.y + 4);
    const ImVec2 dir((to.x - from.x), (to.y - from.y));
    const float len = std::max(1.f, std::hypot(dir.x, dir.y));
    const ImVec2 u(dir.x / len, dir.y / len), n(-u.y, u.x);
    const float hx = 12 * scale;
    px::line(dl, from, {to.x - u.x * hx, to.y - u.y * hx}, IM_COL32(255, 214, 96, 255), 3.f);
    px::tri(dl, to, {to.x - u.x * hx * 1.6f + n.x * hx, to.y - u.y * hx * 1.6f + n.y * hx}, {to.x - u.x * hx * 1.6f - n.x * hx, to.y - u.y * hx * 1.6f - n.y * hx}, IM_COL32(255, 214, 96, 255));
    ImGui::SetNextWindowPos(pos);
    ImGui::SetNextWindowSize({cw, 0});
    ImGui::PushStyleColor(ImGuiCol_WindowBg, IM_COL32(24, 28, 42, 245));
    ImGui::PushStyleColor(ImGuiCol_Border, IM_COL32(255, 214, 96, 255));
    ImGui::Begin("##tips", nullptr, ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_AlwaysAutoResize);
    ImGui::PopStyleColor(2);
    const ImVec2 o = ImGui::GetCursorScreenPos();
    PixelBuildings::instance().drawIcon(ImGui::GetWindowDrawList(), "i_tip_bulb", {o.x + 14 * scale, o.y + 14 * scale}, 28 * scale);
    ImGui::SetCursorScreenPos({o.x + 36 * scale, o.y});
    ImGui::TextColored({1.f, 0.85f, 0.4f, 1}, "%s", t.title);
    ImGui::SameLine(cw - 60 * scale);
    ImGui::TextDisabled("%d / %d", step + 1, kCount);
    ImGui::PushTextWrapPos(cw - 14 * scale);
    ImGui::SetCursorScreenPos({o.x, o.y + 32 * scale});
    ImGui::TextWrapped("%s", t.text);
    ImGui::PopTextWrapPos();
    ImGui::Dummy({0, 4 * scale});
    const bool last = step == kCount - 1;
    if (ImGui::Button(last ? "Done" : "Next", {90 * scale, 26 * scale}) || ImGui::IsKeyPressed(ImGuiKey_Enter, false)) {
        if (last) finish(true);
        else ++step;
    }
    ImGui::SameLine();
    if (ImGui::Button("Skip tips", {90 * scale, 26 * scale})) finish(false);
    ImGui::End();
}

} // namespace dm
