#include "GameObject/Bird.hpp"
#include "Framework/Resources.hpp"
#include "GameWorld/GameWorld.hpp"

#include <raymath.h>

namespace {
BodySpec FlyingBody(const ObjectType &type, Vector2 position) {
    auto body = type.body;
    body.position = position;
    body.bird = true;
    body.bullet = true;
    return body;
}

class BlueBird final : public Bird {
public:
    using Bird::Bird;

    void UseAbility() override {
        const auto v = Velocity();
        const auto normal = Vector2Normalize({-v.y, v.x});
        for (int side : {-1, 1}) {
            const auto p = Vector2Add(Position(), Vector2Scale(normal, side * PIXELS_PER_METRE));
            const auto speed = Vector2Add(v, Vector2Scale(normal, side * 7));
            auto copy = std::make_shared<BlueBird>(m_world, m_type, p, speed);
            copy->m_used = true;
            m_world.AddObject(copy);
        }
    }
};

class YellowBird final : public Bird {
public:
    using Bird::Bird;

    void UseAbility() override {
        m_sprite = "BIRD_YELLOW_SPECIAL";
        const auto v = Velocity();
        SetVelocity(Vector2Add(v, Vector2Scale(Vector2Normalize(v), 46.25f)));
    }
};

class BlackBird final : public Bird {
public:
    using Bird::Bird;

    void Update() override {
        if (m_flash > 0)
            m_dead = --m_flash == 0;
        else if (m_sinceImpact == 0)
            Bird::Update();
        else if (++m_sinceImpact >= SecondsToTicks(1.5f)) {
            Resources::Instance().SoundEffect(m_type.specialSound);
            UseAbility();
        }
    }

    void Draw() const override {
        if (m_flash > 0) {
            const float size = 100 + 140 * (1 - static_cast<float>(m_flash) / FLASH_TICKS);
            Resources::Instance().Draw("EXPLOSION", Position(), {size, size});
        } else
            Bird::Draw();
    }

private:
    static constexpr int FLASH_TICKS = SecondsToTicks(0.25f);
    int m_flash = 0;

    void UseAbility() override {
        constexpr float radius = 15 * PIXELS_PER_METRE;
        const auto center = Position();
        b2Body_Disable(Body());
        m_flash = FLASH_TICKS;
        for (auto id : m_world.PhysicsWorld().QueryCircle(center, radius)) {
            auto other = m_world.FindBody(id).lock();
            if (!other || other->IsDead())
                continue;
            const auto delta = Vector2Subtract(other->Position(), center);
            const float falloff = 1 - Vector2Length(delta) / radius;
            other->ApplyImpulse(
                Vector2Scale(Vector2Normalize(delta), 30 * other->Mass() * falloff));
        }
    }
};
} // namespace

Bird::Bird(GameWorld &world, const ObjectType &type, Vector2 position, Vector2 velocity)
    : GameObject(world, LayerID::BIRD, FlyingBody(type, position)), m_type(type),
      m_sprite(type.flyingSprite) {
    SetVelocity(velocity);
}

std::shared_ptr<Bird> Bird::Launch(GameWorld &world, BirdKind kind, const ObjectType &type,
                                   Vector2 position, Vector2 velocity) {
    switch (kind) {
    case BirdKind::BLUE_BIRD:
        return std::make_shared<BlueBird>(world, type, position, velocity);
    case BirdKind::YELLOW_BIRD:
        return std::make_shared<YellowBird>(world, type, position, velocity);
    case BirdKind::BLACK_BIRD:
        return std::make_shared<BlackBird>(world, type, position, velocity);
    default:
        return std::make_shared<Bird>(world, type, position, velocity);
    }
}

void Bird::Activate() {
    if (m_used || m_sinceImpact > 0)
        return;
    m_used = true;
    Resources::Instance().SoundEffect(m_type.specialSound);
    UseAbility();
}

void Bird::OnImpact(const Impact &, const GameObject *) {
    if (m_sinceImpact == 0) {
        m_sinceImpact = 1;
        if (!m_type.damagedSprites.empty())
            m_sprite = m_type.damagedSprites.front();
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

void Bird::Draw() const { Resources::Instance().DrawAnchored(m_sprite, Position(), Angle()); }
