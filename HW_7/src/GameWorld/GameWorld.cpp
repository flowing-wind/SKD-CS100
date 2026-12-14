#include "GameWorld/GameWorld.hpp"
#include "Framework/LevelView.hpp"
#include "Framework/Resources.hpp"
#include "GameObject/GameObject.hpp"

#include <algorithm>
#include <stdexcept>
#include <utility>

namespace {
// The starter presents the authored positions. Only bodies with gameplay implemented should move.
class PreviewObject final : public GameObject {
public:
    PreviewObject(GameWorld &world, const ObjectType &type, LayerID layer, Vector2 position,
                  float angle)
        : GameObject(world, layer, PreviewBody(type, position, angle)), m_sprite(type.sprite) {}
    void Update() override {}
    bool IsDead() const override { return false; }
    void Draw() const override {
        Resources::Instance().DrawAnchored(m_sprite, Position(), Angle());
    }

private:
    static BodySpec PreviewBody(const ObjectType &type, Vector2 position, float angle) {
        auto spec = type.body;
        spec.position = position;
        spec.angle = angle;
        // Preview only. For gameplay preserve type.body.dynamic; enabled is a separate flag.
        spec.dynamic = false;
        return spec;
    }
    std::string_view m_sprite;
};
} // namespace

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
    for (const auto &entry : m_level.objects) {
        const auto layer =
            entry.type->material == BlockMaterial::PIG ? LayerID::PIG : LayerID::STRUCTURE;
        AddObject(std::make_shared<PreviewObject>(*this, *entry.type, layer, entry.position,
                                                  entry.angle));
    }
    for (std::size_t i = 0; i < m_level.birds.size(); ++i) {
        const auto &type = m_campaign.BirdType(m_level.birds[i]);
        AddObject(std::make_shared<PreviewObject>(
            *this, type, LayerID::BIRD, i == 0 ? m_level.sling : m_level.birdStarts[i], 0));
    }
}

void GameWorld::AddObject(std::shared_ptr<GameObject> object) {
    m_byBody.emplace(Physics::Key(object->Body()), object->weak_from_this());
    (m_updating ? m_pending : m_objects).push_back(std::move(object));
}

std::weak_ptr<GameObject> GameWorld::FindBody(BodyId id) const {
    const auto it = m_byBody.find(Physics::Key(id));
    return it == m_byBody.end() ? std::weak_ptr<GameObject>{} : it->second;
}

LevelStatus GameWorld::Update() {
    if (HandleLevelControls())
        return LevelStatus::ONGOING;
    UpdateCamera();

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
    m_objects.remove_if([this](const auto &object) {
        if (!object->IsDead())
            return false;
        m_byBody.erase(Physics::Key(object->Body()));
        return true;
    });
    // GameManager keeps ticking regardless of the result. Store scene state in GameWorld.
    return LevelStatus::ONGOING;
}

void GameWorld::CleanUp() {
    // GameObject destructors destroy their bodies, so release both lists before Clear().
    m_byBody.clear();
    m_pending.clear();
    m_objects.clear();
    m_physics.Clear();
    m_level = {};
    m_selecting = true;
    m_updating = false;
}

void GameWorld::DrawBackground() const {
    if (m_selecting)
        return;
    DrawLevelBackdrop(m_level, m_camera);
    Resources::Instance().DrawAnchored("SLING_SHOT_01_BACK", m_level.sling);
}

void GameWorld::DrawForeground() const {
    if (!m_selecting) {
        BeginMode2D(m_camera);
        Resources::Instance().DrawAnchored("SLING_SHOT_01_FRONT", m_level.sling);
        EndMode2D();
    }
    DrawLevelControls();
}
