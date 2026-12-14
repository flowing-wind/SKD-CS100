#pragma once

#include "Framework/LevelData.hpp"
#include "GameObject/GameObject.hpp"

// A block or a pig. Material, health, defence, sprites and sounds all come from
// the level data (ObjectType), so a new material needs data rather than a class.
class Obstacle : public GameObject {
public:
    Obstacle(GameWorld &world, const ObjectType &type, LayerID layer, Vector2 position,
             float angle);

    bool IsDead() const override { return m_dead; }
    bool IsPig() const { return m_type.material == BlockMaterial::PIG; }
    bool IsDestructible() const;
    BlockMaterial Material() const { return m_type.material; }
    float Health() const { return m_health; }
    float MaxHealth() const { return m_maxHealth; }
    // Score awarded when this object is removed from the world.
    int ScorePoints() const;

    void Update() override {}
    void Draw() const override;
    void OnImpact(const Impact &impact, const GameObject *other) override;

    // F2: drop a pig to a low health without killing it.
    void LowerHealth();

private:
    const std::string &CurrentSprite() const;
    void ApplyDamage(float damage);

    const ObjectType &m_type;
    float m_maxHealth;
    float m_health;
    bool m_dead = false;
};
