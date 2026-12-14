#include "GameFlow/GameSession.hpp"

#include "Framework/Resources.hpp"
#include "GameObject/Obstacle.hpp"

#include <algorithm>
#include <string>

namespace {
constexpr int kBirdBonus = 10000;
constexpr int kMaxVictorySettleTicks = 120;
constexpr int kDefeatStableTicks = 30;
} // namespace

void GameSession::Begin(const LevelData &level) {
    m_level = &level;
    m_phase = GamePhase::Playing;
    m_score = 0;
    m_stars = 0;
    m_birdsLeft = static_cast<int>(level.birds.size());
    m_destroyedBlocks = 0;
    m_defeatedPigs = 0;
    m_victoryTicks = 0;
    m_stableTicks = 0;
    m_victoryPending = false;
}

void GameSession::Award(const Obstacle &obstacle) {
    const int points = obstacle.ScorePoints();
    if (points <= 0)
        return;
    m_score += points;
    if (obstacle.IsPig())
        ++m_defeatedPigs;
    else
        ++m_destroyedBlocks;
}

void GameSession::Evaluate(int alivePigs, int remainingBirds, bool birdInFlight, bool stable) {
    m_birdsLeft = remainingBirds;
    if (m_phase != GamePhase::Playing)
        return;

    // Pigs are all gone: let the debris settle (or wait a little) before the
    // remaining birds and the final score are counted.
    if (m_victoryPending) {
        ++m_victoryTicks;
        if (stable || m_victoryTicks >= kMaxVictorySettleTicks)
            FinishVictory();
        return;
    }
    if (alivePigs == 0) {
        m_victoryPending = true;
        m_victoryTicks = 0;
        if (stable)
            FinishVictory();
        return;
    }

    // Defeat: no bird is left in the queue or in flight, the scene has
    // settled, and pigs are still alive.
    if (remainingBirds == 0 && !birdInFlight && stable) {
        ++m_stableTicks;
        if (m_stableTicks >= kDefeatStableTicks)
            FinishDefeat();
    } else {
        m_stableTicks = 0;
    }
}

void GameSession::FinishVictory() {
    if (m_level == nullptr)
        return;
    m_score += m_birdsLeft * kBirdBonus;
    m_stars = 1;
    if (m_score >= m_level->starLimits[0])
        ++m_stars;
    if (m_score >= m_level->starLimits[1])
        ++m_stars;
    m_stars = std::min(m_stars, 3);
    m_phase = GamePhase::Victory;
    m_victoryPending = false;
}

void GameSession::FinishDefeat() {
    m_phase = GamePhase::Defeat;
    m_stars = 0;
}

void GameSession::DrawHud(const LevelData &) const {
    // The sky is bright, so every label gets a dark drop shadow.
    const char *score = TextFormat("SCORE %d", m_score);
    const int scoreX = SCREEN_WIDTH - 24 - MeasureText(score, 28);
    DrawText(score, scoreX + 2, 18, 28, Fade(BLACK, 0.55f));
    DrawText(score, scoreX, 16, 28, RAYWHITE);
    const char *birds = TextFormat("BIRDS %d", m_birdsLeft);
    const int birdsX = SCREEN_WIDTH - 24 - MeasureText(birds, 18);
    DrawText(birds, birdsX + 2, 52, 18, Fade(BLACK, 0.55f));
    DrawText(birds, birdsX, 50, 18, RAYWHITE);
}

void GameSession::DrawResult(const LevelData &level) const {
    if (m_phase == GamePhase::Playing)
        return;

    DrawRectangle(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, Fade(Color{24, 22, 18, 255}, 0.78f));
    const bool win = m_phase == GamePhase::Victory;
    const char *title = win ? "LEVEL CLEARED" : "LEVEL FAILED";
    DrawText(title, (SCREEN_WIDTH - MeasureText(title, 56)) / 2, 88, 56, win ? GOLD : RED);

    if (win) {
        DrawStars(m_stars, {SCREEN_WIDTH / 2.0f, 196.0f});
        const char *scoreText = TextFormat("SCORE %d", m_score);
        DrawText(scoreText, (SCREEN_WIDTH - MeasureText(scoreText, 36)) / 2, 252, 36, RAYWHITE);
        const char *detail = TextFormat("Blocks %d   Pigs %d   Birds left %d", m_destroyedBlocks,
                                        m_defeatedPigs, m_birdsLeft);
        DrawText(detail, (SCREEN_WIDTH - MeasureText(detail, 22)) / 2, 306, 22, LIGHTGRAY);
        const char *limits =
            TextFormat("2 stars >= %d     3 stars >= %d", level.starLimits[0], level.starLimits[1]);
        DrawText(limits, (SCREEN_WIDTH - MeasureText(limits, 18)) / 2, 342, 18, GRAY);
    } else {
        const char *message = "The pigs are still standing.";
        DrawText(message, (SCREEN_WIDTH - MeasureText(message, 30)) / 2, 220, 30, RAYWHITE);
        const char *scoreText = TextFormat("SCORE %d", m_score);
        DrawText(scoreText, (SCREEN_WIDTH - MeasureText(scoreText, 30)) / 2, 280, 30, LIGHTGRAY);
    }

    const char *hint = "Press R to restart      Esc for the menu";
    DrawText(hint, (SCREEN_WIDTH - MeasureText(hint, 26)) / 2, 470, 26, LIGHTGRAY);
}

void GameSession::DrawStars(int stars, Vector2 center) const {
    if (stars <= 0)
        return;
    if (stars > 3)
        stars = 3;
    const std::string name = "STARS_BIG_" + std::to_string(stars);
    Resources::Instance().Draw(name, center, {210.0f, 72.0f});
}
