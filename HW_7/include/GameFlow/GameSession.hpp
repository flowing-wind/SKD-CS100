#pragma once

#include "Framework/LevelData.hpp"

class Obstacle;

enum class GamePhase { Playing, Victory, Defeat };

// The teammate-owned part of the game flow: score, stars, win/lose settlement
// and the result screen. GameWorld calls Evaluate() once per tick with the
// world state (alive pigs, birds left in the queue, bird in flight, settled).
class GameSession {
public:
    void Begin(const LevelData &level);
    void Award(const Obstacle &obstacle);
    void Evaluate(int alivePigs, int remainingBirds, bool birdInFlight, bool stable);

    GamePhase Phase() const { return m_phase; }
    bool Playing() const { return m_phase == GamePhase::Playing; }
    // True once the level is decided but debris is still settling: the sling
    // stops accepting input while the score is finalised.
    bool InputLocked() const { return m_phase != GamePhase::Playing || m_victoryPending; }
    int Score() const { return m_score; }
    int Stars() const { return m_stars; }
    int RemainingBirds() const { return m_birdsLeft; }
    int DestroyedBlocks() const { return m_destroyedBlocks; }
    int DefeatedPigs() const { return m_defeatedPigs; }

    void DrawHud(const LevelData &level) const;
    void DrawResult(const LevelData &level) const;

private:
    void FinishVictory();
    void FinishDefeat();
    void DrawStars(int stars, Vector2 center) const;

    const LevelData *m_level = nullptr;
    GamePhase m_phase = GamePhase::Playing;
    int m_score = 0;
    int m_stars = 0;
    int m_birdsLeft = 0;
    int m_destroyedBlocks = 0;
    int m_defeatedPigs = 0;
    int m_victoryTicks = 0;
    int m_stableTicks = 0;
    bool m_victoryPending = false;
};
