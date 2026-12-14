#include "GameObject/Obstacle.hpp"

#include "Framework/Resources.hpp"
#include "GameObject/Bird.hpp"
#include "GameWorld/GameWorld.hpp"

#include <algorithm>
#include <cstddef>

namespace {
// Impulses below this come from resting contacts and should not hurt anything.
constexpr float kMinDamageImpulse = 4.0f;
// A lighter tap still makes a collision sound.
constexpr float kMinCollisionSoundImpulse = 2.0f;

BodySpec PlaceBody(const ObjectType &type, Vector2 position, float angle) {
    auto spec = type.body;
    spec.position = position;
    spec.angle = angle;
    // Keep type.body.dynamic: blocks and pigs are dynamic, the ground and the
    // immovable pieces stay static.
    return spec;
}
} // namespace

Obstacle::Obstacle(GameWorld &world, const ObjectType &type, LayerID layer, Vector2 position,
                   float angle)
    : GameObject(world, layer, PlaceBody(type, position, angle)), m_type{type},
      m_maxHealth{std::max(1.0f, type.health)}, m_health{m_maxHealth} {}

bool Obstacle::IsDestructible() const {
    switch (m_type.material) {
    case BlockMaterial::WOOD:
    case BlockMaterial::GLASS:
    case BlockMaterial::STONE:
    case BlockMaterial::PIG:
    case BlockMaterial::TNT:
        return true;
    case BlockMaterial::GROUND:
    case BlockMaterial::DECORATION:
        return false;
    }
    return false;
}

int Obstacle::ScorePoints() const { return IsDestructible() ? m_type.points : 0; }

void Obstacle::LowerHealth() {
    if (m_dead || m_type.material != BlockMaterial::PIG)
        return;
    // Keep the pig alive; one more hit is enough to defeat it.
    m_health = std::min(m_health, 1.0f);
}

const std::string &Obstacle::CurrentSprite() const {
    if (m_type.damagedSprites.empty())
        return m_type.sprite;
    const float ratio = m_health / m_maxHealth;
    for (std::size_t i = 0; i < m_type.damagedThresholds.size(); ++i) {
        if (i < m_type.damagedSprites.size() && ratio >= m_type.damagedThresholds[i])
            return m_type.damagedSprites[i];
    }
    return m_type.damagedSprites.back();
}

void Obstacle::Draw() const {
    if (m_dead)
        return;
    const std::string &sprite = CurrentSprite();
    if (sprite.empty())
        return;
    Resources::Instance().DrawAnchored(sprite, Position(), Angle());
}

void Obstacle::OnImpact(const Impact &impact, const GameObject *other) {
    if (m_dead)
        return;
    if (!m_world.DamageEnabled())
        return;
    if (impact.impulse >= kMinCollisionSoundImpulse)
        Resources::Instance().SoundEffect(m_type.hitSound, 0.45f);
    if (!IsDestructible() || impact.impulse < kMinDamageImpulse)
        return;

    // Birds are stronger against some materials (wood/glass/stone); a block
    // falling onto another block uses a neutral factor of 1.
    float factor = 1.0f;
    if (const auto *bird = dynamic_cast<const Bird *>(other))
        factor = bird->DamageFactor(m_type.material);
    if (factor <= 0.0f)
        return;

    // Defence is the material's resistance: wood 2.5, glass 2, stone 15, pig 1.
    const float defence = std::max(0.01f, m_type.defence);
    ApplyDamage(impact.impulse * factor / defence);
}

void Obstacle::ApplyDamage(float damage) {
    if (m_dead || !IsDestructible() || damage <= 0.0f)
        return;
    const std::string before = CurrentSprite();
    m_health -= damage;
    if (m_health <= 0.0f) {
        m_health = 0.0f;
        m_dead = true;
        Resources::Instance().SoundEffect(m_type.destroyedSound, 0.8f);
        return;
    }
    if (CurrentSprite() != before)
        Resources::Instance().SoundEffect(m_type.damageSound, 0.6f);
}
