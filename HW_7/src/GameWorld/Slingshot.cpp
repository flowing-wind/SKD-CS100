#include "Framework/LevelView.hpp"
#include "Framework/Resources.hpp"
#include "GameObject/Bird.hpp"
#include "GameWorld/GameWorld.hpp"

#include <raymath.h>

namespace {
constexpr float MAX_PULL = 5.4f * PIXELS_PER_METRE;
constexpr float MIN_PULL = 3;
constexpr float MAX_SPEED = 46.25f;

Vector2 LaunchVelocity(Vector2 pull) { return Vector2Scale(pull, -MAX_SPEED / MAX_PULL); }

void DrawAim(Vector2 start, Vector2 velocity, float gravity) {
    for (int i = 3; i <= 18; ++i) {
        const float t = TicksToSeconds(i * 4);
        auto point = Vector2Add(start, Vector2Scale(velocity, t * PIXELS_PER_METRE));
        point.y += 0.5f * gravity * t * t * PIXELS_PER_METRE;
        DrawCircleV(point, 3.2f, Fade(BLACK, 0.35f));
        DrawCircleV(point, 2.2f, WHITE);
    }
}
} // namespace

void GameWorld::HandleSling() {
    if (GetKeyDown(KeyCode::F3) && !m_queue.empty())
        m_queue.resize(BirdInFlight() ? 0 : 1);
    const bool click =
        GetKeyDown(KeyCode::MOUSE_LEFT) &&
        CheckCollisionPointRec(GetMousePosition(), {0, 0, SCREEN_WIDTH, SCREEN_HEIGHT});
    if (auto bird = m_flying.lock()) {
        if (click)
            bird->Activate();
        return;
    }
    if (m_queue.empty())
        return;

    if (GetKeyDown(KeyCode::F4) && !m_dragging) {
        auto &kind = m_queue.front();
        kind =
            static_cast<BirdKind>((static_cast<int>(kind) + 1) % static_cast<int>(BirdKind::COUNT));
        Resources::Instance().SoundEffect(m_campaign.BirdType(kind).selectSound);
    }
    const auto &type = m_campaign.BirdType(m_queue.front());
    const auto mouse = GetMouseWorldPosition();
    if (click && CheckCollisionPointCircle(mouse, m_level.sling, type.body.size.x / 2 + 6)) {
        m_dragging = true;
        m_grabOffset = Vector2Subtract(m_level.sling, mouse);
        Resources::Instance().SoundEffect("slingshot_stretched");
    }
    if (!m_dragging)
        return;
    const auto center = Vector2Add(mouse, m_grabOffset);
    m_pull = Vector2ClampValue(Vector2Subtract(center, m_level.sling), 0, MAX_PULL);
    if (!GetKeyUp(KeyCode::MOUSE_LEFT))
        return;
    if (Vector2Length(m_pull) > MIN_PULL) {
        auto bird = Bird::Launch(*this, m_queue.front(), type, Vector2Add(m_level.sling, m_pull),
                                 LaunchVelocity(m_pull));
        AddObject(bird);
        m_flying = bird;
        m_follow = true;
        m_queue.pop_front();
        Resources::Instance().SoundEffect(type.launchSound);
    }
    m_dragging = false;
    m_pull = {};
}

void GameWorld::TrackShot() {
    const auto bird = m_flying.lock();
    if (!bird)
        return;
    if (bird->IsDead()) {
        // A blue bird's two copies can outlive the original.
        for (const auto &object : m_objects) {
            if (object->Layer() == LayerID::BIRD && !object->IsDead()) {
                m_flying = std::static_pointer_cast<Bird>(object);
                return;
            }
        }
        m_flying.reset();
        if (!m_queue.empty())
            FocusSling();
        return;
    }
    if (m_follow) {
        const auto target = Vector2Add(bird->Position(), Vector2Scale(bird->Velocity(), 4));
        m_camera.target = Vector2Lerp(m_camera.target, target, 0.16f);
        ClampLevelCamera(m_camera, m_level.bounds);
    }
}

void GameWorld::DrawSling() const {
    auto &gfx = Resources::Instance();
    const auto sling = m_level.sling;
    const auto center = Vector2Add(sling, m_pull);
    const bool flying = BirdInFlight();
    gfx.DrawAnchored("SLING_SHOT_01_BACK", sling);
    if (m_dragging) {
        DrawLineEx({sling.x + 20, sling.y - 3}, center, 9, {67, 31, 16, 255});
        DrawLineEx({sling.x - 23, sling.y - 4}, center, 9, {54, 24, 11, 255});
        gfx.DrawAnchored("SLING_HOLDER",
                         Vector2Add(center, Vector2Scale(Vector2Normalize(m_pull), 16)));
        if (Vector2Length(m_pull) > MIN_PULL)
            DrawAim(center, LaunchVelocity(m_pull), m_level.gravity);
    }
    for (std::size_t i = 0; i < m_queue.size(); ++i) {
        const auto slot = i + (flying ? 1 : 0);
        const auto position = slot == 0 ? center : m_level.birdStarts[slot];
        gfx.DrawAnchored(m_campaign.BirdType(m_queue[i]).sprite, position);
    }
    gfx.DrawAnchored("SLING_SHOT_01_FRONT", sling);
}
