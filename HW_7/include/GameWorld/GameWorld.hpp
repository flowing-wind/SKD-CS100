#pragma once

#include "Framework/LevelData.hpp"
#include "Framework/WorldBase.hpp"
#include "GameFlow/GameSession.hpp"

#include <deque>
#include <list>
#include <memory>
#include <string_view>
#include <unordered_map>
#include <vector>

class Bird;
class GameObject;
class Obstacle;

class GameWorld final : public WorldBase {
public:
    ~GameWorld() override;
    void Init() override;
    LevelStatus Update() override;
    void CleanUp() override;
    void DrawBackground() const override;
    void DrawForeground() const override;
    Camera2D Camera() const override { return m_camera; }
    bool ShowObjects() const override { return !m_selecting; }

    // Screen coordinates are logical pixels, not raw window coordinates.
    Vector2 ScreenToWorld(Vector2 point) const { return GetScreenToWorld2D(point, Camera()); }
    Vector2 WorldToScreen(Vector2 point) const { return GetWorldToScreen2D(point, Camera()); }
    Vector2 GetMouseWorldPosition() const { return ScreenToWorld(GetMousePosition()); }

    const LevelData &Level() const { return m_level; }
    int RemainingBirds() const { return static_cast<int>(m_queue.size()); }
    bool BirdInFlight() const { return !m_flying.expired(); }
    int AlivePigs() const;
    // True when no dynamic body is moving; used for win/lose settlement.
    bool SceneStable() const { return !m_physics.IsMoving(); }
    // Damage is off while the authored layout settles at the start of a level,
    // and turns on once the scene has settled or a bird has been launched.
    bool DamageEnabled() const { return m_ticks >= 8 && (m_settled || m_launchedOnce); }
    Physics &PhysicsWorld() { return m_physics; }
    void AddObject(std::shared_ptr<GameObject> object);
    std::weak_ptr<GameObject> FindBody(BodyId id) const;

private:
    // Call between ticks or at the start of Update, never from an object callback.
    void Open(std::string_view id);
    bool HandleLevelControls();
    void DrawLevelControls() const;
    void FocusSling();
    void UpdateCamera();
    void HandleSling();
    void TrackShot();
    void DrawSling() const;
    void WeakenPigs();

    Campaign m_campaign;
    LevelData m_level;
    Physics m_physics;
    std::list<std::shared_ptr<GameObject>> m_objects, m_pending;
    std::unordered_map<std::uint64_t, std::weak_ptr<GameObject>> m_byBody;
    std::vector<std::weak_ptr<Obstacle>> m_pigs;
    GameSession m_session;
    Camera2D m_camera{{SCREEN_WIDTH / 2.0f, SCREEN_HEIGHT / 2.0f}, {}, 0, 1};
    std::size_t m_selected = 0;
    int m_ticks = 0;
    bool m_settled = false;
    bool m_launchedOnce = false;
    bool m_selecting = true;
    bool m_updating = false;

    std::deque<BirdKind> m_queue;
    std::weak_ptr<Bird> m_flying;
    Vector2 m_grabOffset{}, m_pull{};
    bool m_dragging = false, m_follow = false;
};
