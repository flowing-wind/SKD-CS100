#pragma once

#include "Framework/LevelData.hpp"
#include "GameObject/GameObject.hpp"

class Bird : public GameObject {
public:
    Bird(GameWorld &world, const ObjectType &type, Vector2 position, Vector2 velocity);
    static std::shared_ptr<Bird> Launch(GameWorld &world, BirdKind kind, const ObjectType &type,
                                        Vector2 position, Vector2 velocity);
    void Activate();
    void Update() override;
    void Draw() const override;
    void OnImpact(const Impact &impact, const GameObject *other) override;
    bool IsDead() const override { return m_dead; }
    float DamageFactor(BlockMaterial material) const {
        return m_type.damageFactors[static_cast<std::size_t>(material)];
    }

protected:
    virtual void UseAbility() { m_sprite = "BIRD_RED_YELL"; }
    const ObjectType &m_type;
    std::string_view m_sprite;
    int m_sinceImpact = 0;
    bool m_dead = false, m_used = false;

private:
    int m_age = 0, m_rest = 0;
};
