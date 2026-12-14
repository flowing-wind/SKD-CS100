#include "Framework/LevelView.hpp"
#include "Framework/Resources.hpp"
#include "GameObject/GameObject.hpp"
#include "GameWorld/GameWorld.hpp"

#include <algorithm>
#include <cmath>
#include <raymath.h>

namespace {
constexpr Vector2 MENU{37, 37}, RESTART{99, 37};

Vector2 LevelButton(std::size_t index, std::size_t count) {
    return {SCREEN_WIDTH / 2 + (index - (count - 1) * 0.5f) * 150, 286};
}

void DrawLabel(const char *text, Vector2 center, int size) {
    const int x = center.x - MeasureText(text, size) / 2, y = center.y - size / 2;
    DrawText(text, x + 2, y + 3, size, {44, 52, 71, 255});
    DrawText(text, x, y, size, WHITE);
}
} // namespace

bool GameWorld::HandleLevelControls() {
    auto &manager = GameManager::Instance();
    const auto mouse = GetMousePosition();
    const bool click = GetKeyDown(KeyCode::MOUSE_LEFT);
    if (m_selecting) {
        const auto &levels = m_campaign.Levels();
        if (GetKeyDown(KeyCode::ESCAPE))
            manager.RequestExit();
        if (GetKeyDown(KeyCode::LEFT))
            m_selected = (m_selected + levels.size() - 1) % levels.size();
        if (GetKeyDown(KeyCode::RIGHT))
            m_selected = (m_selected + 1) % levels.size();
        bool start = GetKeyDown(KeyCode::ENTER);
        if (click || Vector2LengthSqr(manager.GetMouseDelta()) > 0) {
            for (std::size_t i = 0; i < levels.size(); ++i) {
                const auto p = LevelButton(i, levels.size());
                if (CheckCollisionPointRec(mouse, {p.x - 58, p.y - 58, 116, 116})) {
                    m_selected = i;
                    start |= click;
                }
            }
        }
        if (start) {
            Resources::Instance().SoundEffect("menu_confirm");
            Open(levels[m_selected]);
        }
        return true;
    }
    if (GetKeyDown(KeyCode::ESCAPE) || (click && CheckCollisionPointCircle(mouse, MENU, 27))) {
        CleanUp();
        return true;
    }
    if (GetKeyDown(KeyCode::RESTART) || (click && CheckCollisionPointCircle(mouse, RESTART, 27))) {
        Open(m_level.id);
        return true;
    }
    return false;
}

void GameWorld::DrawLevelControls() const {
    auto &gfx = Resources::Instance();
    if (!m_selecting) {
        gfx.Draw("BUTTON_MENU", MENU, {58, 58});
        gfx.Draw("BUTTON_RESTART", RESTART, {58, 60});
        DrawLabel(m_level.title.c_str(), {173, 35}, 28);
        return;
    }
    gfx.Draw("LS_BACKGROUND", {512, 0}, {1024, 1280});
    gfx.DrawAnchored("LS_THEME_1_LEFT", {0, SCREEN_HEIGHT});
    gfx.DrawAnchored("LS_THEME_1_RIGHT", {SCREEN_WIDTH, SCREEN_HEIGHT});
    gfx.Draw("SELECT_LEVEL", {512, 112}, {320, 59});
    const auto &levels = m_campaign.Levels();
    for (std::size_t i = 0; i < levels.size(); ++i) {
        const auto center = LevelButton(i, levels.size());
        const bool selected = i == m_selected;
        const float width = selected ? 138 : 112;
        gfx.Draw("LS_LEVEL_BG_NORMAL_OPEN_HD_1", {center.x, center.y + width * 0.09f},
                 {width, width * 1.2f}, 0, selected ? WHITE : LIGHTGRAY);
        DrawLabel(levels[i].c_str(), center, selected ? 36 : 30);
    }
}

void GameWorld::FocusSling() {
    const float y =
        std::min(m_level.ground - 248 / m_camera.zoom, m_level.sling.y + 100 / m_camera.zoom);
    m_camera.target = {m_level.sling.x + 235 / m_camera.zoom, y};
    ClampLevelCamera(m_camera, m_level.bounds);
}

void GameWorld::UpdateCamera() {
    if (GetKeyDown(KeyCode::F1)) {
        m_follow = false;
        if (m_camera.target.x < (m_level.sling.x + m_level.castle.x) / 2) {
            Vector2 sum{};
            int pigs = 0;
            for (const auto &object : m_objects) {
                if (object->Layer() == LayerID::PIG && !object->IsDead()) {
                    sum = Vector2Add(sum, object->Position());
                    ++pigs;
                }
            }
            m_camera.target = pigs ? Vector2Scale(sum, 1.0f / pigs) : m_level.castle;
        } else
            FocusSling();
    }
    const auto mouse = GetMousePosition();
    const float wheel = CheckCollisionPointRec(mouse, {0, 0, SCREEN_WIDTH, SCREEN_HEIGHT})
                            ? GameManager::Instance().GetMouseWheel()
                            : 0;
    const float zoom = wheel + GetKeyDown(KeyCode::ZOOM_IN) - GetKeyDown(KeyCode::ZOOM_OUT);
    if (zoom != 0) {
        const auto anchor = wheel != 0 ? mouse : m_camera.offset;
        const auto before = ScreenToWorld(anchor);
        m_camera.zoom = std::clamp(m_camera.zoom * std::pow(1.15f, zoom), 0.84f, 2.95f);
        m_camera.target =
            Vector2Add(m_camera.target, Vector2Subtract(before, ScreenToWorld(anchor)));
    }
    const int dx = GetKey(KeyCode::RIGHT) - GetKey(KeyCode::LEFT);
    const int dy = GetKey(KeyCode::DOWN) - GetKey(KeyCode::UP);
    if (dx || dy)
        m_follow = false;
    m_camera.target.x += dx * 8 / m_camera.zoom;
    m_camera.target.y += dy * 8 / m_camera.zoom;
    ClampLevelCamera(m_camera, m_level.bounds);
}
