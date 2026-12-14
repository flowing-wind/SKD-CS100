#include "GameWorld/GameWorld.hpp"
#include "Framework/LevelView.hpp"
#include "Framework/Resources.hpp"
#include "GameObject/GameObject.hpp"
#include "GameObject/Obstacle.hpp"

#include <algorithm>
#include <stdexcept>
#include <utility>

GameWorld::~GameWorld() { CleanUp(); }

void GameWorld::Init() {
    const auto &manager = GameManager::Instance();
    if (manager.Demo() || !manager.PlanFile().empty())
        throw std::runtime_error("replays belong to the solution");
    // Reloading the campaign invalidates placement types and sprite names.
    CleanUp();
    m_campaign.Load(manager.AssetRoot());
    const auto &id = manager.StartLevel();
    if (id.empty())
        return;
    const auto &levels = m_campaign.Levels();
    const auto it = std::find(levels.begin(), levels.end(), id);
    if (it == levels.end())
        throw std::runtime_error("unknown campaign level: " + id);
    m_selected = it - levels.begin();
    Open(id);
}

void GameWorld::Open(std::string_view id) {
    if (m_updating)
        throw std::logic_error("cannot change levels during object callbacks");
    auto next = m_campaign.Read(id); // id may refer to m_level.id.
    CleanUp();
    m_level = std::move(next);
    m_physics.Reset(m_level.gravity);
    m_selecting = false;
    m_camera.zoom = 1.58f;
    FocusSling();
    m_session.Begin(m_level);
    m_ticks = 0;
    m_settled = false;
    m_launchedOnce = false;
    // Pigs and blocks are real obstacles now; the ground and immovable pieces
    // keep their static bodies. The authored layout gets a few ticks to settle
    // before contacts can deal damage.
    for (const auto &entry : m_level.objects) {
        const auto layer =
            entry.type->material == BlockMaterial::PIG ? LayerID::PIG : LayerID::STRUCTURE;
        auto object =
            std::make_shared<Obstacle>(*this, *entry.type, layer, entry.position, entry.angle);
        if (layer == LayerID::PIG)
            m_pigs.emplace_back(object);
        AddObject(object);
    }
    m_queue.assign(m_level.birds.begin(), m_level.birds.end());
}

void GameWorld::AddObject(std::shared_ptr<GameObject> object) {
    m_byBody.emplace(Physics::Key(object->Body()), object->weak_from_this());
    (m_updating ? m_pending : m_objects).push_back(std::move(object));
}

std::weak_ptr<GameObject> GameWorld::FindBody(BodyId id) const {
    const auto it = m_byBody.find(Physics::Key(id));
    return it == m_byBody.end() ? std::weak_ptr<GameObject>{} : it->second;
}

int GameWorld::AlivePigs() const {
    int count = 0;
    for (const auto &weak : m_pigs) {
        if (const auto pig = weak.lock(); pig != nullptr && !pig->IsDead())
            ++count;
    }
    return count;
}

void GameWorld::WeakenPigs() {
    for (const auto &weak : m_pigs) {
        if (const auto pig = weak.lock(); pig != nullptr && !pig->IsDead())
            pig->LowerHealth();
    }
}

LevelStatus GameWorld::Update() {
    if (HandleLevelControls())
        return LevelStatus::ONGOING;
    UpdateCamera();
    // The sling stops accepting input once the level is decided.
    if (m_session.Playing() && !m_session.InputLocked())
        HandleSling();
    if (m_session.Playing() && GetKeyDown(KeyCode::F2))
        WeakenPigs();

    if (m_session.Playing()) {
        m_updating = true;
        m_physics.Step();
        for (const auto &impact : m_physics.Impacts()) {
            const auto a = FindBody(impact.first).lock(), b = FindBody(impact.second).lock();
            const bool liveA = a && !a->IsDead(), liveB = b && !b->IsDead();
            if (liveA)
                a->OnImpact(impact, liveB ? b.get() : nullptr);
            if (liveB)
                b->OnImpact(impact, liveA ? a.get() : nullptr);
        }
        for (const auto &object : m_objects)
            if (!object->IsDead())
                object->Update();
        m_updating = false;
        m_objects.splice(m_objects.end(), m_pending);
        TrackShot();
        m_objects.remove_if([this](const auto &object) {
            if (!object->IsDead())
                return false;
            // Award points before the object (and its physics body) is destroyed.
            if (const auto *obstacle = dynamic_cast<const Obstacle *>(object.get()))
                m_session.Award(*obstacle);
            m_byBody.erase(Physics::Key(object->Body()));
            return true;
        });
        ++m_ticks;
        if (BirdInFlight())
            m_launchedOnce = true;
        if (SceneStable())
            m_settled = true;
        m_session.Evaluate(AlivePigs(), RemainingBirds(), BirdInFlight(), SceneStable());
    }
    // GameManager keeps ticking regardless of the result. Store scene state in GameWorld.
    if (m_session.Phase() == GamePhase::Victory)
        return LevelStatus::VICTORY;
    if (m_session.Phase() == GamePhase::Defeat)
        return LevelStatus::DEFEAT;
    return LevelStatus::ONGOING;
}

void GameWorld::CleanUp() {
    // GameObject destructors destroy their bodies, so release both lists before Clear().
    m_byBody.clear();
    m_flying.reset();
    m_queue.clear();
    m_dragging = m_follow = false;
    m_pull = {};
    m_pending.clear();
    m_objects.clear();
    m_pigs.clear();
    m_session = GameSession{};
    m_physics.Clear();
    m_level = {};
    m_selecting = true;
    m_ticks = 0;
    m_settled = false;
    m_launchedOnce = false;
    m_updating = false;
}

void GameWorld::DrawBackground() const {
    if (m_selecting)
        return;
    DrawLevelBackdrop(m_level, m_camera);
}

void GameWorld::DrawForeground() const {
    if (!m_selecting) {
        BeginMode2D(m_camera);
        DrawSling();
        EndMode2D();
        m_session.DrawHud(m_level);
        m_session.DrawResult(m_level);
    }
    DrawLevelControls();
}
