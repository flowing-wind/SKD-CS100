#include "GameObject/Bird.hpp"
#include "Framework/Resources.hpp"
#include "GameWorld/GameWorld.hpp"

namespace {
BodySpec FlyingBody(const ObjectType &type, Vector2 position) {
    auto body = type.body;
    body.position = position;
    body.bird = true;
    body.bullet = true;
    return body;
}
} // namespace

Bird::Bird(GameWorld &world, const ObjectType &type, Vector2 position, Vector2 velocity)
    : GameObject(world, LayerID::BIRD, FlyingBody(type, position)), m_type(type) {
    SetVelocity(velocity);
}

void Bird::OnImpact(const Impact &, const GameObject *) {
    if (m_sinceImpact == 0) {
        m_sinceImpact = 1;
        Resources::Instance().SoundEffect(m_type.hitSound);
    }
}

void Bird::Update() {
    const auto p = Position();
    const auto bounds = m_world.Level().bounds;
    ++m_age;
    if (m_sinceImpact > 0)
        ++m_sinceImpact;
    m_rest = Physics::Moving(Body()) ? 0 : m_rest + 1;
    // A high shot can re-enter from above. Allow time for bounces, then retire rolling birds.
    m_dead = p.x < bounds.x || p.x > bounds.x + bounds.width || p.y > bounds.y + bounds.height ||
             m_rest >= SecondsToTicks(0.45f) || m_sinceImpact >= SecondsToTicks(2) ||
             m_age >= SecondsToTicks(8);
}

void Bird::Draw() const {
    const auto &sprite = m_sinceImpact && !m_type.damagedSprites.empty()
                             ? m_type.damagedSprites.front()
                             : m_type.flyingSprite;
    Resources::Instance().DrawAnchored(sprite, Position(), Angle());
}
