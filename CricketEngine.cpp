#include "CricketEngine.h"
#include <algorithm>
#include <cmath>
#include <cstdlib>

// ============================================================================
// MatchEntity Implementation
// ============================================================================
MatchEntity::MatchEntity(int entityId, const std::string& entityName)
    : id(entityId), name(entityName) {}

// ============================================================================
// Player Implementation
// ============================================================================
Player::Player(int id, const std::string& name, const std::string& role,
               int batSkill, int bowlSkill)
    : MatchEntity(id, name), role(role), battingSkill(batSkill), bowlingSkill(bowlSkill),
      runsScored(0), ballsFaced(0), isOut(false), wicketsTaken(0), runsConceded(0), ballsBowled(0) {}

void Player::addRuns(int runs, bool countBall) {
    runsScored += runs;
    if (countBall) ballsFaced++;
}

void Player::markOut() {
    ballsFaced++;
    isOut = true;
}

void Player::recordBowlingDelivery(int runsGiven, bool wicket, bool legalBall) {
    runsConceded += runsGiven;
    if (wicket) wicketsTaken++;
    if (legalBall) ballsBowled++;
}

void Player::reset() {
    runsScored = 0;
    ballsFaced = 0;
    isOut = false;
    wicketsTaken = 0;
    runsConceded = 0;
    ballsBowled = 0;
}

std::string Player::getSummary() const {
    return std::string(TextFormat("%s - %d(%d) | %d-%d",
        name.c_str(), runsScored, ballsFaced, wicketsTaken, runsConceded));
}

// ============================================================================
// Team Implementation
// ============================================================================
Team::Team(int id, const std::string& name, const std::string& code, Color color)
    : MatchEntity(id, name), shortCode(code), jerseyColor(color),
      totalRuns(0), wicketsLost(0), legalBalls(0),
      strikerIndex(0), nonStrikerIndex(1), nextBatterIndex(2), currentBowlerIndex(4) {}

void Team::clearSquad() {
    squad.clear();
}

void Team::addPlayer(const Player& p) {
    squad.push_back(p);
}

std::string Team::getOversString() const {
    int completedOvers = legalBalls / 6;
    int ballsInOver = legalBalls % 6;
    return std::string(TextFormat("%d.%d", completedOvers, ballsInOver));
}

Player& Team::getStriker() { return squad[strikerIndex]; }
Player& Team::getNonStriker() { return squad[nonStrikerIndex]; }
Player& Team::getCurrentBowler() { return squad[currentBowlerIndex]; }

const Player& Team::getStrikerConst() const { return squad[strikerIndex]; }
const Player& Team::getNonStrikerConst() const { return squad[nonStrikerIndex]; }
const Player& Team::getCurrentBowlerConst() const { return squad[currentBowlerIndex]; }

void Team::swapStrike() {
    std::swap(strikerIndex, nonStrikerIndex);
}

void Team::rotateBowler() {
    // Pick best available bowler who isn't the current bowler
    int bestIdx = (currentBowlerIndex + 1) % (int)squad.size();
    int bestSkill = -1;
    for (int i = 0; i < (int)squad.size(); ++i) {
        if (i != currentBowlerIndex && squad[i].getBowlingSkill() > bestSkill) {
            bestSkill = squad[i].getBowlingSkill();
            bestIdx = i;
        }
    }
    currentBowlerIndex = bestIdx;
}

void Team::recordBattingOutcome(int runs, bool isWicket, bool isExtra) {
    totalRuns += runs;
    if (isExtra) {
        // Wide/No-ball adds 1 extra run without consuming a legal delivery
        return;
    }
    legalBalls++;

    if (isWicket) {
        squad[strikerIndex].markOut();
        wicketsLost++;
        if (nextBatterIndex < (int)squad.size()) {
            strikerIndex = nextBatterIndex;
            nextBatterIndex++;
        }
    } else {
        squad[strikerIndex].addRuns(runs, true);
        if (runs % 2 == 1) {
            swapStrike();
        }
    }

    if (legalBalls % 6 == 0) {
        swapStrike();
    }
}

void Team::recordBowlingOutcome(int runs, bool isWicket, bool isExtra) {
    squad[currentBowlerIndex].recordBowlingDelivery(runs, isWicket, !isExtra);
    if (!isExtra && legalBalls % 6 == 0 && legalBalls > 0) {
        rotateBowler();
    }
}

void Team::reset() {
    totalRuns = 0;
    wicketsLost = 0;
    legalBalls = 0;
    strikerIndex = 0;
    nonStrikerIndex = 1;
    nextBatterIndex = 2;
    currentBowlerIndex = (int)squad.size() > 4 ? 4 : 0;
    for (auto& p : squad) {
        p.reset();
    }
    // Select top bowler initially
    int bestSkill = -1;
    for (int i = 0; i < (int)squad.size(); ++i) {
        if (squad[i].getBowlingSkill() > bestSkill) {
            bestSkill = squad[i].getBowlingSkill();
            currentBowlerIndex = i;
        }
    }
}

std::string Team::getSummary() const {
    return std::string(TextFormat("%s: %d/%d (%s Ov)",
        shortCode.c_str(), totalRuns, wicketsLost, getOversString().c_str()));
}

// ============================================================================
// Ball Implementation
// ============================================================================
Ball::Ball()
    : startPos{550, 470}, bouncePos{550, 315}, batsmanPos{550, 235},
      targetPos{550, 235}, currentPos{550, 470}, progress(0.0f), speed(1.8f),
      phase(BallPhase::READY) {}

void Ball::resetPositions(Vector2 bowler, Vector2 bounce, Vector2 batsman) {
    startPos = bowler;
    bouncePos = bounce;
    batsmanPos = batsman;
    currentPos = bowler;
    progress = 0.0f;
    phase = BallPhase::READY;
    trail.clear();
}

void Ball::startDelivery() {
    currentPos = startPos;
    progress = 0.0f;
    speed = 1.65f;
    phase = BallPhase::BOWLING;
    trail.clear();
}

void Ball::launchHit(Vector2 destination) {
    targetPos = destination;
    progress = 0.0f;
    speed = 2.1f;
    phase = BallPhase::HIT_FLIGHT;
}

void Ball::update(float dt, bool& reachedBatsman, bool& shotFinished) {
    reachedBatsman = false;
    shotFinished = false;

    if (phase == BallPhase::BOWLING) {
        progress += dt * speed;
        if (progress < 0.55f) {
            float t = progress / 0.55f;
            currentPos.x = startPos.x + (bouncePos.x - startPos.x) * t;
            currentPos.y = startPos.y + (bouncePos.y - startPos.y) * t;
        } else {
            float t = std::min(1.0f, (progress - 0.55f) / 0.45f);
            currentPos.x = bouncePos.x + (batsmanPos.x - bouncePos.x) * t;
            currentPos.y = bouncePos.y + (batsmanPos.y - bouncePos.y) * t;
        }
        trail.push_back(currentPos);
        if (trail.size() > 12) trail.erase(trail.begin());

        if (progress >= 1.0f) {
            progress = 1.0f;
            reachedBatsman = true;
        }
    } else if (phase == BallPhase::HIT_FLIGHT) {
        progress += dt * speed;
        float t = std::min(1.0f, progress);
        currentPos.x = batsmanPos.x + (targetPos.x - batsmanPos.x) * t;
        currentPos.y = batsmanPos.y + (targetPos.y - batsmanPos.y) * t;

        trail.push_back(currentPos);
        if (trail.size() > 16) trail.erase(trail.begin());

        if (progress >= 1.0f) {
            phase = BallPhase::RESULT_PAUSE;
            shotFinished = true;
        }
    }
}

void Ball::draw() const {
    for (size_t i = 0; i < trail.size(); ++i) {
        float alpha = (float)(i + 1) / (float)trail.size() * 0.45f;
        DrawCircleV(trail[i], 4.0f + (float)i * 0.2f, Fade(WHITE, alpha));
    }
    // Shadow
    DrawCircle((int)currentPos.x + 3, (int)currentPos.y + 4, 7.0f, Fade(BLACK, 0.35f));
    // Red Leather Ball with White Seam
    DrawCircleV(currentPos, 7.5f, Color{200, 25, 35, 255});
    DrawCircleLines((int)currentPos.x, (int)currentPos.y, 7.5f, MAROON);
    DrawLineEx({currentPos.x - 5, currentPos.y - 2}, {currentPos.x + 5, currentPos.y + 2}, 1.5f, RAYWHITE);
}

// ============================================================================
// Match Implementation
// ============================================================================
Match::Match()
    : userTeam(1, "INDIA BLUE", "IND", Color{24, 92, 214, 255}),
      aiTeam(2, "INDIA GOLD", "GLD", Color{225, 155, 20, 255}),
      maxOvers(2), currentInnings(1), userBattingFirst(true),
      tossCompleted(false), userWonToss(true),
      tossResultText("Call Heads or Tails for the Toss!"),
      lastBallCommentary("Select your shot to face the first delivery."),
      lastOutcomeBadge("READY"), lastOutcomeColor(SKYBLUE),
      pendingShot(ShotType::NONE), pendingRuns(0),
      pendingWicket(false), pendingExtra(false), matchFinished(false) {}

void Match::setupDefaultSquads(const std::vector<Player>& pool) {
    userTeam.clearSquad();
    aiTeam.clearSquad();
    for (int i = 0; i < 5 && i < (int)pool.size(); ++i) {
        userTeam.addPlayer(pool[i]);
    }
    for (int i = 5; i < 10 && i < (int)pool.size(); ++i) {
        aiTeam.addPlayer(pool[i]);
    }
    userTeam.reset();
    aiTeam.reset();
}

Team& Match::getBattingTeam() {
    if (currentInnings == 1) return userBattingFirst ? userTeam : aiTeam;
    return userBattingFirst ? aiTeam : userTeam;
}

Team& Match::getBowlingTeam() {
    if (currentInnings == 1) return userBattingFirst ? aiTeam : userTeam;
    return userBattingFirst ? userTeam : aiTeam;
}

const Team& Match::getBattingTeamConst() const {
    if (currentInnings == 1) return userBattingFirst ? userTeam : aiTeam;
    return userBattingFirst ? aiTeam : userTeam;
}

const Team& Match::getBowlingTeamConst() const {
    if (currentInnings == 1) return userBattingFirst ? aiTeam : userTeam;
    return userBattingFirst ? userTeam : aiTeam;
}

bool Match::isUserBatting() const {
    return (currentInnings == 1 && userBattingFirst) || (currentInnings == 2 && !userBattingFirst);
}

int Match::getTargetScore() const {
    if (currentInnings == 1) return -1;
    return getBowlingTeamConst().getTotalRuns() + 1;
}

void Match::performToss(bool userCalledHeads) {
    bool coinIsHeads = (GetRandomValue(0, 1) == 0);
    userWonToss = (userCalledHeads == coinIsHeads);
    tossCompleted = true;

    std::string coinFace = coinIsHeads ? "HEADS" : "TAILS";
    if (userWonToss) {
        tossResultText = "Coin landed " + coinFace + "! You WON the toss. Choose Bat or Bowl:";
    } else {
        userBattingFirst = (GetRandomValue(0, 1) == 0);
        std::string aiChoice = userBattingFirst ? "BOWL" : "BAT";
        tossResultText = "Coin landed " + coinFace + "! Opponent won toss & chose to " + aiChoice + " first.";
    }
}

void Match::setTossDecision(bool userBatsFirst) {
    userBattingFirst = userBatsFirst;
}

void Match::prepareDelivery(ShotType chosenShot) {
    pendingShot = chosenShot;
    pendingRuns = 0;
    pendingWicket = false;
    pendingExtra = false;

    const Player& batter = getBattingTeamConst().getStrikerConst();
    const Player& bowler = getBowlingTeamConst().getCurrentBowlerConst();

    int skillDiff = (batter.getBattingSkill() - bowler.getBowlingSkill()) / 6;
    int roll = GetRandomValue(1, 100) + skillDiff;

    // 7% chance of Wide / No-ball extra
    int extraCheck = GetRandomValue(1, 100);
    if (extraCheck <= 7) {
        pendingExtra = true;
        pendingRuns = 1;
        return;
    }

    if (chosenShot == ShotType::DEFEND) {
        if (roll <= 6) {
            pendingWicket = true;
        } else if (roll <= 62) {
            pendingRuns = 0;
        } else if (roll <= 90) {
            pendingRuns = 1;
        } else {
            pendingRuns = 2;
        }
    } else if (chosenShot == ShotType::NORMAL) {
        if (roll <= 14) {
            pendingWicket = true;
        } else if (roll <= 32) {
            pendingRuns = 0;
        } else if (roll <= 62) {
            pendingRuns = 1;
        } else if (roll <= 78) {
            pendingRuns = 2;
        } else if (roll <= 82) {
            pendingRuns = 3;
        } else if (roll <= 95) {
            pendingRuns = 4;
        } else {
            pendingRuns = 6;
        }
    } else { // LOFT
        if (roll <= 27) {
            pendingWicket = true;
        } else if (roll <= 40) {
            pendingRuns = 0;
        } else if (roll <= 52) {
            pendingRuns = 1;
        } else if (roll <= 60) {
            pendingRuns = 2;
        } else if (roll <= 80) {
            pendingRuns = 4;
        } else {
            pendingRuns = 6;
        }
    }
}

void Match::resolveDelivery() {
    Team& batTeam = getBattingTeam();
    Team& bowlTeam = getBowlingTeam();
    std::string batterName = batTeam.getStrikerConst().getName();
    std::string bowlerName = bowlTeam.getCurrentBowlerConst().getName();

    batTeam.recordBattingOutcome(pendingRuns, pendingWicket, pendingExtra);
    bowlTeam.recordBowlingOutcome(pendingRuns, pendingWicket, pendingExtra);

    if (pendingExtra) {
        lastOutcomeBadge = "WIDE +1";
        lastOutcomeColor = GOLD;
        lastBallCommentary = bowlerName + " drifts down leg! Wide ball signaled (+1 run).";
    } else if (pendingWicket) {
        lastOutcomeBadge = "OUT! W";
        lastOutcomeColor = RED;
        lastBallCommentary = "WICKET! " + bowlerName + " dismisses " + batterName + "!";
    } else if (pendingRuns == 6) {
        lastOutcomeBadge = "SIX! 6";
        lastOutcomeColor = Color{255, 195, 0, 255};
        lastBallCommentary = "MASSIVE SIX! " + batterName + " launches " + bowlerName + " over the ropes!";
    } else if (pendingRuns == 4) {
        lastOutcomeBadge = "FOUR! 4";
        lastOutcomeColor = Color{50, 220, 110, 255};
        lastBallCommentary = "CRACKING FOUR! " + batterName + " pierces the gap off " + bowlerName + ".";
    } else if (pendingRuns == 0) {
        lastOutcomeBadge = "DOT 0";
        lastOutcomeColor = LIGHTGRAY;
        lastBallCommentary = "Tight delivery by " + bowlerName + ". No run scored.";
    } else {
        lastOutcomeBadge = TextFormat("%d RUN%s", pendingRuns, pendingRuns > 1 ? "S" : "");
        lastOutcomeColor = SKYBLUE;
        lastBallCommentary = batterName + " works it into the gap for " +
                             std::to_string(pendingRuns) + (pendingRuns == 1 ? " run." : " runs.");
    }
}

bool Match::checkInningsOrMatchTransition() {
    Team& batTeam = getBattingTeam();
    int maxBalls = maxOvers * 6;
    int maxWickets = (int)batTeam.getSquad().size() - 1; // 4 wickets for 5-player XI

    if (currentInnings == 1) {
        if (batTeam.getLegalBalls() >= maxBalls || batTeam.getWicketsLost() >= maxWickets) {
            currentInnings = 2;
            lastOutcomeBadge = "INNINGS 2";
            lastOutcomeColor = ORANGE;
            lastBallCommentary = TextFormat("Innings Break! Target set: %d runs in %d overs.",
                                            getTargetScore(), maxOvers);
            return true;
        }
    } else {
        int target = getTargetScore();
        if (batTeam.getTotalRuns() >= target ||
            batTeam.getLegalBalls() >= maxBalls ||
            batTeam.getWicketsLost() >= maxWickets) {
            matchFinished = true;
            return true;
        }
    }
    return false;
}

std::string Match::getWinnerBanner() const {
    int userRuns = userTeam.getTotalRuns();
    int aiRuns = aiTeam.getTotalRuns();

    if (userRuns > aiRuns) {
        if (!userBattingFirst) {
            int wkLeft = ((int)userTeam.getSquad().size() - 1) - userTeam.getWicketsLost();
            return std::string(TextFormat("%s WON BY %d WICKET%s!",
                userTeam.getName().c_str(), wkLeft, wkLeft == 1 ? "" : "S"));
        }
        return std::string(TextFormat("%s WON BY %d RUN%s!",
            userTeam.getName().c_str(), userRuns - aiRuns, (userRuns - aiRuns) == 1 ? "" : "S"));
    } else if (aiRuns > userRuns) {
        if (userBattingFirst) {
            int wkLeft = ((int)aiTeam.getSquad().size() - 1) - aiTeam.getWicketsLost();
            return std::string(TextFormat("%s WON BY %d WICKET%s!",
                aiTeam.getName().c_str(), wkLeft, wkLeft == 1 ? "" : "S"));
        }
        return std::string(TextFormat("%s WON BY %d RUN%s!",
            aiTeam.getName().c_str(), aiRuns - userRuns, (aiRuns - userRuns) == 1 ? "" : "S"));
    }
    return "MATCH TIED!";
}

Player Match::getManOfTheMatch() const {
    Player best = userTeam.getSquad()[0];
    int bestImpact = -1;

    auto evaluateTeam = [&](const Team& t) {
        for (const auto& p : t.getSquad()) {
            int impact = p.getRunsScored() * 2 + p.getWicketsTaken() * 25;
            if (impact > bestImpact) {
                bestImpact = impact;
                best = p;
            }
        }
    };
    evaluateTeam(userTeam);
    evaluateTeam(aiTeam);
    return best;
}

void Match::resetMatch(const std::vector<Player>& pool) {
    currentInnings = 1;
    tossCompleted = false;
    matchFinished = false;
    tossResultText = "Call Heads or Tails for the Toss!";
    lastBallCommentary = "Select your shot to face the first delivery.";
    lastOutcomeBadge = "READY";
    lastOutcomeColor = SKYBLUE;
    setupDefaultSquads(pool);
}

// ============================================================================
// Game Implementation
// ============================================================================
Game::Game()
    : state(GameState::MENU), stateTimer(0.0f), timingCursor(0.5f),
      timingMovingRight(true), autoBowlAI(false) {
    initPlayerPool();
    userSelectedIndices = {0, 1, 2, 3, 4};
    syncSquadsToMatch();
    cricketBall.resetPositions({550, 465}, {550, 315}, {550, 235});
}

void Game::initPlayerPool() {
    playerPool = {
        Player(1, "Virat Kohli",     "BAT",  96, 35),
        Player(2, "Rohit Sharma",    "BAT",  94, 40),
        Player(3, "MS Dhoni",        "WK",   90, 30),
        Player(4, "Ravindra Jadeja", "AR",   82, 86),
        Player(5, "Jasprit Bumrah",  "BOWL", 40, 97),
        Player(6, "Suryakumar Yadav","BAT",  93, 25),
        Player(7, "Hardik Pandya",   "AR",   86, 84),
        Player(8, "KL Rahul",        "WK",   88, 25),
        Player(9, "Shubman Gill",    "BAT",  89, 30),
        Player(10,"Mohammed Shami",  "BOWL", 38, 93),
        Player(11,"Kuldeep Yadav",   "BOWL", 42, 90),
        Player(12,"Rishabh Pant",    "WK",   89, 25)
    };
}

void Game::syncSquadsToMatch() {
    Team& uTeam = match.getUserTeam();
    Team& aTeam = match.getAiTeam();
    uTeam.clearSquad();
    aTeam.clearSquad();

    for (int idx : userSelectedIndices) {
        uTeam.addPlayer(playerPool[idx]);
    }
    for (int i = 0; i < (int)playerPool.size() && (int)aTeam.getSquad().size() < 5; ++i) {
        if (std::find(userSelectedIndices.begin(), userSelectedIndices.end(), i) == userSelectedIndices.end()) {
            aTeam.addPlayer(playerPool[i]);
        }
    }
    uTeam.reset();
    aTeam.reset();
}

bool Game::drawStyledButton(Rectangle rect, const char* text, Color baseColor, Color textColor, int fontSize) {
    Vector2 mouse = GetMousePosition();
    bool hovered = CheckCollisionPointRec(mouse, rect);
    bool clicked = hovered && IsMouseButtonPressed(MOUSE_LEFT_BUTTON);

    Color fill = hovered ? ColorBrightness(baseColor, 0.18f) : baseColor;
    // Drop shadow
    DrawRectangleRounded({rect.x + 3, rect.y + 4, rect.width, rect.height}, 0.25f, 8, Fade(BLACK, 0.45f));
    // Metallic / Sports bevel body
    DrawRectangleRounded(rect, 0.25f, 8, fill);
    DrawRectangleRounded({rect.x + 3, rect.y + 3, rect.width - 6, rect.height * 0.45f}, 0.25f, 8, Fade(WHITE, 0.18f));
    DrawRectangleLinesEx(rect, 2.0f, hovered ? GOLD : Fade(WHITE, 0.75f));

    int textW = MeasureText(text, fontSize);
    DrawText(text, (int)(rect.x + (rect.width - textW) / 2),
             (int)(rect.y + (rect.height - fontSize) / 2), fontSize, textColor);
    return clicked;
}

void Game::drawStadiumBackground() {
    // Sky & Stadium Stands Backdrop
    ClearBackground(Color{18, 35, 65, 255});
    DrawRectangleGradientV(0, 0, screenWidth, 210, Color{24, 62, 120, 255}, Color{45, 95, 155, 255});

    // Stadium Upper Tier & Floodlights
    DrawEllipse(screenWidth / 2, 235, 620, 120, Color{40, 46, 58, 255});
    DrawEllipse(screenWidth / 2, 245, 590, 105, Color{72, 78, 92, 255});

    // Floodlight Towers
    DrawRectangle(115, 55, 10, 125, LIGHTGRAY);
    DrawRectangle(95, 40, 50, 28, RAYWHITE);
    DrawRectangle(975, 55, 10, 125, LIGHTGRAY);
    DrawRectangle(955, 40, 50, 28, RAYWHITE);

    // Striped Lush Green Outfield
    int fieldTop = 185;
    int stripeH = 38;
    for (int y = fieldTop, i = 0; y < screenHeight; y += stripeH, ++i) {
        Color grass = (i % 2 == 0) ? Color{44, 142, 52, 255} : Color{56, 162, 62, 255};
        DrawRectangle(0, y, screenWidth, stripeH, grass);
    }

    // Boundary Rope & 30-Yard Circle
    DrawEllipseLines(screenWidth / 2, 425, 510, 225, Fade(WHITE, 0.85f));
    DrawEllipseLines(screenWidth / 2, 425, 280, 135, Fade(WHITE, 0.45f));
}

void Game::drawMenuScreen() {
    drawStadiumBackground();

    // Central WCC-Inspired Emblem Banner
    DrawCircle(screenWidth / 2, 145, 68, Color{15, 28, 52, 240});
    DrawCircleLines(screenWidth / 2, 145, 68, GOLD);
    DrawCircle(screenWidth / 2, 112, 22, Color{205, 28, 38, 255});
    DrawCircleLines(screenWidth / 2, 112, 22, WHITE);

    const char* title1 = "VIRTUAL CRICKET";
    const char* title2 = "CHAMPIONSHIP";
    DrawText(title1, screenWidth / 2 - MeasureText(title1, 46) / 2 + 2, 142, 46, BLACK);
    DrawText(title1, screenWidth / 2 - MeasureText(title1, 46) / 2, 140, 46, WHITE);
    DrawText(title2, screenWidth / 2 - MeasureText(title2, 34) / 2 + 2, 192, 34, BLACK);
    DrawText(title2, screenWidth / 2 - MeasureText(title2, 34) / 2, 190, 34, GOLD);

    // Sleek Metallic Action Buttons
    if (drawStyledButton({360, 290, 380, 64}, "START MATCH", Color{24, 98, 210, 255}, WHITE, 28)) {
        state = GameState::TEAM_SELECT;
    }
    if (drawStyledButton({360, 375, 380, 60}, "INSTRUCTIONS", Color{42, 54, 74, 255}, WHITE, 24)) {
        state = GameState::INSTRUCTIONS;
    }

    // Footer Subtitle for College Demo
    const char* sub = "2-Over Quick Match Prototype  |  C++ & raylib  |  WebAssembly Ready";
    DrawText(sub, screenWidth / 2 - MeasureText(sub, 18) / 2, 635, 18, Fade(WHITE, 0.9f));
}

void Game::drawInstructionsScreen() {
    drawStadiumBackground();
    DrawRectangleRounded({140, 65, 820, 545}, 0.06f, 8, Color{16, 26, 44, 242});
    DrawRectangleLinesEx({140, 65, 820, 545}, 2.5f, GOLD);

    const char* header = "HOW TO PLAY - VIRTUAL CRICKET CHAMPIONSHIP";
    DrawText(header, screenWidth / 2 - MeasureText(header, 28) / 2, 92, 28, GOLD);

    const char* rules[] = {
        "1. SQUAD SELECTION: Pick 5 Indian cricket stars for MY TEAM; the rest form OPPONENT XI.",
        "2. COIN TOSS: Call Heads or Tails. Toss winner decides whether to Bat or Bowl first.",
        "3. MATCH FORMAT: 2 Innings of 2 Overs (12 legal balls) each. Chase the target in Innings 2!",
        "4. BATTING CONTROLS: Choose your shot before each ball:",
        "   - [1] DEFEND: High safety, low wicket risk, 0-2 runs.",
        "   - [2] NORMAL SHOT: Balanced timing for 1-4 runs and occasional sixes.",
        "   - [3] LOFT: High-risk power hit for 4s and 6s, higher chance of getting caught out!",
        "5. BOWLING & EXTRAS: Opponent bowls automatically; Wides add +1 extra run.",
        "6. SCORECARD: Full batting & bowling summary with Man of the Match at the end."
    };

    int y = 152;
    for (int i = 0; i < 9; ++i) {
        Color c = (i >= 4 && i <= 6) ? SKYBLUE : RAYWHITE;
        DrawText(rules[i], 180, y, 19, c);
        y += 42;
    }

    if (drawStyledButton({420, 535, 260, 50}, "BACK TO MENU", Color{24, 98, 210, 255}, WHITE, 22)) {
        state = GameState::MENU;
    }
}

void Game::drawTeamSelectScreen() {
    ClearBackground(Color{15, 24, 42, 255});

    // Split Blue vs Red/Gold Backdrop
    DrawTriangle({0, 0}, {580, 0}, {480, (float)screenHeight}, Color{18, 52, 115, 255});
    DrawTriangle({580, 0}, {(float)screenWidth, 0}, {(float)screenWidth, (float)screenHeight}, Color{110, 28, 38, 255});
    DrawTriangle({580, 0}, {(float)screenWidth, (float)screenHeight}, {480, (float)screenHeight}, Color{110, 28, 38, 255});

    DrawText("MY TEAM (5 PLAYERS)", 65, 24, 26, SKYBLUE);
    DrawText("OPPONENT XI (AUTO-FILLED)", 675, 24, 26, GOLD);
    DrawText("Click any player card to swap into/out of MY TEAM", 335, 58, 18, LIGHTGRAY);

    // Center VS Badge
    DrawCircle(550, 320, 42, Color{20, 20, 30, 245});
    DrawCircleLines(550, 320, 42, WHITE);
    DrawText("VS", 531, 306, 28, GOLD);

    // Draw all 12 Indian stars in a 2-column grid (Left = User pool / selected, Right = Opponent)
    for (int i = 0; i < (int)playerPool.size(); ++i) {
        bool inUserTeam = std::find(userSelectedIndices.begin(), userSelectedIndices.end(), i) != userSelectedIndices.end();
        int col = i % 2;
        int row = i / 2;

        float cardX = inUserTeam ? (55.0f + col * 215.0f) : (625.0f + col * 215.0f);
        float cardY = 95.0f + row * 82.0f;
        Rectangle cardRect = {cardX, cardY, 200, 70};

        Vector2 mouse = GetMousePosition();
        bool hovered = CheckCollisionPointRec(mouse, cardRect);

        Color cardBg = inUserTeam ? Color{22, 85, 185, 240} : Color{145, 42, 48, 240};
        if (hovered) cardBg = ColorBrightness(cardBg, 0.2f);

        DrawRectangleRounded(cardRect, 0.16f, 6, cardBg);
        DrawRectangleLinesEx(cardRect, 2.0f, inUserTeam ? SKYBLUE : GOLD);

        const Player& p = playerPool[i];
        DrawText(p.getName().c_str(), (int)cardX + 10, (int)cardY + 10, 17, WHITE);
        DrawText(TextFormat("Role: %s | BAT:%d BOWL:%d",
                 p.getRole().c_str(), p.getBattingSkill(), p.getBowlingSkill()),
                 (int)cardX + 10, (int)cardY + 38, 14, Color{230, 235, 245, 255});

        if (hovered && IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
            if (inUserTeam && userSelectedIndices.size() > 1) {
                // Swap with first opponent player
                for (int j = 0; j < (int)playerPool.size(); ++j) {
                    if (std::find(userSelectedIndices.begin(), userSelectedIndices.end(), j) == userSelectedIndices.end()) {
                        auto it = std::find(userSelectedIndices.begin(), userSelectedIndices.end(), i);
                        *it = j;
                        break;
                    }
                }
            } else if (!inUserTeam) {
                // Replace last slot of user team with clicked player
                userSelectedIndices.back() = i;
            }
            syncSquadsToMatch();
        }
    }

    if (drawStyledButton({55, 605, 190, 48}, "MAIN MENU", Color{45, 55, 72, 255}, WHITE, 20)) {
        state = GameState::MENU;
    }
    if (drawStyledButton({775, 605, 265, 48}, "PROCEED TO TOSS >", Color{36, 165, 72, 255}, WHITE, 21)) {
        syncSquadsToMatch();
        match.resetMatch(playerPool);
        syncSquadsToMatch();
        state = GameState::TOSS;
    }
}

void Game::drawTossScreen() {
    drawStadiumBackground();
    DrawRectangleRounded({210, 140, 680, 380}, 0.08f, 8, Color{16, 28, 48, 242});
    DrawRectangleLinesEx({210, 140, 680, 380}, 2.5f, GOLD);

    const char* title = "MATCH COIN TOSS";
    DrawText(title, screenWidth / 2 - MeasureText(title, 32) / 2, 170, 32, GOLD);

    // Animated Coin Graphic
    DrawCircle(screenWidth / 2, 265, 44, Color{235, 185, 30, 255});
    DrawCircleLines(screenWidth / 2, 265, 44, WHITE);
    const char* coinLabel = !match.isTossCompleted() ? "?" : (match.didUserWinToss() ? "WIN" : "LOSS");
    DrawText(coinLabel, screenWidth / 2 - MeasureText(coinLabel, 24) / 2, 253, 24, BLACK);

    std::string msg = match.getTossResultText();
    DrawText(msg.c_str(), screenWidth / 2 - MeasureText(msg.c_str(), 20) / 2, 335, 20, WHITE);

    if (!match.isTossCompleted()) {
        if (drawStyledButton({290, 405, 220, 56}, "CALL HEADS", Color{24, 98, 210, 255}, WHITE, 22)) {
            match.performToss(true);
        }
        if (drawStyledButton({590, 405, 220, 56}, "CALL TAILS", Color{205, 130, 20, 255}, WHITE, 22)) {
            match.performToss(false);
        }
    } else if (match.didUserWinToss()) {
        if (drawStyledButton({290, 405, 220, 56}, "BAT FIRST", Color{36, 165, 72, 255}, WHITE, 22)) {
            match.setTossDecision(true);
            cricketBall.resetPositions({550, 465}, {550, 315}, {550, 235});
            state = GameState::PLAYING;
        }
        if (drawStyledButton({590, 405, 220, 56}, "BOWL FIRST", Color{24, 98, 210, 255}, WHITE, 22)) {
            match.setTossDecision(false);
            cricketBall.resetPositions({550, 465}, {550, 315}, {550, 235});
            state = GameState::PLAYING;
        }
    } else {
        if (drawStyledButton({415, 405, 270, 56}, "START INNINGS >", Color{36, 165, 72, 255}, WHITE, 22)) {
            cricketBall.resetPositions({550, 465}, {550, 315}, {550, 235});
            state = GameState::PLAYING;
        }
    }
}

void Game::drawPitchAndPlayers() {
    // Perspective Rectangular Cricket Pitch in Center
    Vector2 topL = {485, 220};
    Vector2 topR = {615, 220};
    Vector2 botR = {655, 515};
    Vector2 botL = {445, 515};

    DrawTriangle(topL, botL, botR, Color{214, 192, 142, 255});
    DrawTriangle(topL, botR, topR, Color{214, 192, 142, 255});

    // Crease Markings
    DrawLineEx({472, 248}, {628, 248}, 2.5f, WHITE); // Striker batting crease
    DrawLineEx({452, 480}, {648, 480}, 2.5f, WHITE); // Bowler crease

    // Far-End Wickets (Striker End)
    for (int s = -1; s <= 1; ++s) {
        DrawRectangle(548 + s * 8, 212, 4, 26, Color{240, 220, 130, 255});
    }
    DrawRectangle(539, 211, 22, 3, RED); // Bails

    // Near-End Wickets (Bowler End)
    for (int s = -1; s <= 1; ++s) {
        DrawRectangle(547 + s * 10, 484, 5, 34, Color{240, 220, 130, 255});
    }
    DrawRectangle(536, 482, 28, 4, RED);

    Color batColor = match.getBattingTeamConst().getJerseyColor();
    Color bowlColor = match.getBowlingTeamConst().getJerseyColor();

    // Wicketkeeper behind far stumps
    DrawCircle(550, 185, 9, bowlColor);
    DrawRectangleRounded({540, 194, 20, 18}, 0.3f, 4, bowlColor);

    // Striker Batsman at crease
    DrawCircle(526, 222, 10, batColor);
    DrawRectangleRounded({516, 232, 20, 24}, 0.3f, 4, batColor);
    // Cricket Bat
    float batAngle = (cricketBall.getPhase() == BallPhase::HIT_FLIGHT) ? -35.0f : 15.0f;
    DrawRectanglePro({536, 242, 6, 24}, {3, 0}, batAngle, Color{195, 140, 75, 255});

    // Non-Striker Batsman at bowler end
    DrawCircle(618, 455, 11, batColor);
    DrawRectangleRounded({606, 466, 24, 28}, 0.3f, 4, batColor);

    // Bowler
    DrawCircle(518, 458, 11, bowlColor);
    DrawRectangleRounded({506, 469, 24, 30}, 0.3f, 4, bowlColor);

    // Umpire in Red Coat
    DrawCircle(578, 495, 10, RED);
    DrawRectangleRounded({567, 505, 22, 28}, 0.3f, 4, RED);

    // Moving Cricket Ball
    cricketBall.draw();
}

void Game::drawBroadcastHUD() {
    const Team& batTeam = match.getBattingTeamConst();
    const Team& bowlTeam = match.getBowlingTeamConst();

    // Top-Left Innings & Target Pill
    DrawRectangleRounded({18, 16, 310, 68}, 0.18f, 6, Color{15, 24, 42, 235});
    DrawRectangleLinesEx({18, 16, 310, 68}, 2.0f, GOLD);
    DrawText(TextFormat("INNINGS %d  |  %s", match.getCurrentInnings(),
             match.isUserBatting() ? "YOU ARE BATTING" : "YOU ARE BOWLING"),
             30, 26, 16, GOLD);
    if (match.getCurrentInnings() == 1) {
        DrawText("1st Innings - Set a big target!", 30, 50, 17, RAYWHITE);
    } else {
        int needed = std::max(0, match.getTargetScore() - batTeam.getTotalRuns());
        int ballsLeft = match.getMaxOvers() * 6 - batTeam.getLegalBalls();
        DrawText(TextFormat("TARGET: %d  (Need %d off %d balls)",
                 match.getTargetScore(), needed, ballsLeft), 30, 50, 17, SKYBLUE);
    }

    // Top-Right WCC-Style Scoreboard Box
    DrawRectangleRounded({765, 16, 315, 76}, 0.16f, 6, Color{15, 24, 42, 242});
    DrawRectangleLinesEx({765, 16, 315, 76}, 2.0f, WHITE);
    DrawRectangle(775, 26, 44, 26, batTeam.getJerseyColor());
    DrawText(batTeam.getShortCode().c_str(), 782, 31, 16, WHITE);
    DrawText(TextFormat("%d / %d", batTeam.getTotalRuns(), batTeam.getWicketsLost()),
             832, 24, 28, GOLD);
    DrawText(TextFormat("OVERS: %s / %d.0", batTeam.getOversString().c_str(), match.getMaxOvers()),
             775, 62, 18, RAYWHITE);

    // Shot Timing Meter (Inspired by WCC Top-Right Gauge)
    DrawRectangleRounded({830, 102, 250, 22}, 0.3f, 6, Color{20, 20, 25, 220});
    DrawRectangle(836, 107, 75, 12, RED);
    DrawRectangle(911, 107, 88, 12, Color{45, 205, 85, 255});
    DrawRectangle(999, 107, 75, 12, ORANGE);
    int markerX = 836 + (int)(timingCursor * 238.0f);
    DrawRectangle(markerX - 2, 103, 5, 20, WHITE);

    // Outcome Flash Badge & Commentary Banner
    std::string badge = match.getOutcomeBadge();
    int badgeW = MeasureText(badge.c_str(), 26) + 34;
    DrawRectangleRounded({(float)(screenWidth / 2 - badgeW / 2), 95, (float)badgeW, 42},
                         0.25f, 6, Color{15, 22, 38, 235});
    DrawRectangleLinesEx({(float)(screenWidth / 2 - badgeW / 2), 95, (float)badgeW, 42},
                         2.0f, match.getOutcomeColor());
    DrawText(badge.c_str(), screenWidth / 2 - MeasureText(badge.c_str(), 26) / 2, 103, 26, match.getOutcomeColor());

    // Action Controls Panel
    bool readyForInput = (cricketBall.getPhase() == BallPhase::READY);
    if (match.isUserBatting()) {
        if (readyForInput) {
            if (drawStyledButton({40, 495, 175, 58}, "1. DEFEND", Color{42, 115, 185, 255}, WHITE, 20) ||
                IsKeyPressed(KEY_ONE)) {
                match.prepareDelivery(ShotType::DEFEND);
                cricketBall.startDelivery();
            }
            if (drawStyledButton({230, 495, 195, 58}, "2. NORMAL SHOT", Color{36, 165, 72, 255}, WHITE, 20) ||
                IsKeyPressed(KEY_TWO)) {
                match.prepareDelivery(ShotType::NORMAL);
                cricketBall.startDelivery();
            }
            if (drawStyledButton({875, 495, 185, 58}, "3. LOFT (6)", Color{215, 65, 35, 255}, WHITE, 21) ||
                IsKeyPressed(KEY_THREE)) {
                match.prepareDelivery(ShotType::LOFT);
                cricketBall.startDelivery();
            }
        } else {
            DrawRectangleRounded({40, 505, 280, 42}, 0.2f, 6, Fade(BLACK, 0.65f));
            DrawText("Ball in play...", 60, 516, 20, GOLD);
        }
    } else {
        // User is Bowling (Opponent Batting)
        if (readyForInput) {
            if (drawStyledButton({830, 495, 230, 58}, "BOWL BALL [SPACE]", Color{24, 98, 210, 255}, WHITE, 20) ||
                IsKeyPressed(KEY_SPACE)) {
                ShotType aiShot = (ShotType)GetRandomValue(1, 3);
                match.prepareDelivery(aiShot);
                cricketBall.startDelivery();
            }
        }
    }

    // Bottom Broadcast Ticker Bar (Striker, Non-Striker, Bowler & Live Commentary)
    DrawRectangle(0, 570, screenWidth, 110, Color{12, 20, 36, 248});
    DrawLineEx({0, 570}, {(float)screenWidth, 570}, 2.5f, GOLD);

    const Player& striker = batTeam.getStrikerConst();
    const Player& nonStriker = batTeam.getNonStrikerConst();
    const Player& bowler = bowlTeam.getCurrentBowlerConst();

    DrawText(TextFormat("* %s: %d (%d)", striker.getName().c_str(),
             striker.getRunsScored(), striker.getBallsFaced()), 24, 582, 20, GOLD);
    DrawText(TextFormat("  %s: %d (%d)", nonStriker.getName().c_str(),
             nonStriker.getRunsScored(), nonStriker.getBallsFaced()), 24, 610, 19, LIGHTGRAY);

    std::string bowlText = TextFormat("BOWLER: %s  (%d-%d)",
        bowler.getName().c_str(), bowler.getWicketsTaken(), bowler.getRunsConceded());
    DrawText(bowlText.c_str(), screenWidth - MeasureText(bowlText.c_str(), 20) - 24, 582, 20, SKYBLUE);

    std::string comm = match.getCommentary();
    DrawText(comm.c_str(), 24, 644, 19, RAYWHITE);
}

void Game::drawPlayingScreen() {
    drawStadiumBackground();
    drawPitchAndPlayers();
    drawBroadcastHUD();
}

void Game::drawResultScreen() {
    drawStadiumBackground();

    // Main WCC-Style Match Summary Card
    DrawRectangleRounded({90, 45, 920, 535}, 0.05f, 8, Color{18, 26, 42, 246});
    DrawRectangleLinesEx({90, 45, 920, 535}, 2.5f, GOLD);

    // Top Winner Banner
    DrawRectangle(92, 47, 916, 56, Color{24, 92, 214, 255});
    std::string winBanner = match.getWinnerBanner();
    DrawText(winBanner.c_str(), screenWidth / 2 - MeasureText(winBanner.c_str(), 28) / 2, 61, 28, GOLD);

    Player motm = match.getManOfTheMatch();
    std::string motmStr = "MAN OF THE MATCH: " + motm.getName();
    DrawText(motmStr.c_str(), screenWidth / 2 - MeasureText(motmStr.c_str(), 19) / 2, 114, 19, SKYBLUE);

    // Helper Lambda to Draw Each Team's Scorecard Block
    auto drawInningsCard = [](const Team& team, int x, int y) {
        DrawRectangleRounded({(float)x, (float)y, 420, 395}, 0.05f, 6, Color{28, 38, 58, 255});
        DrawRectangleLinesEx({(float)x, (float)y, 420, 395}, 1.5f, team.getJerseyColor());

        DrawRectangle(x + 12, y + 12, 396, 38, team.getJerseyColor());
        DrawText(TextFormat("%s  -  %d/%d (%s Ov)",
                 team.getName().c_str(), team.getTotalRuns(), team.getWicketsLost(),
                 team.getOversString().c_str()), x + 22, y + 21, 20, WHITE);

        DrawText("BATTING", x + 18, y + 60, 16, GOLD);
        DrawText("R (B)", x + 335, y + 60, 16, GOLD);

        int rowY = y + 84;
        for (const auto& p : team.getSquad()) {
            std::string status = p.getIsOut() ? "" : "*";
            DrawText(TextFormat("%s%s", p.getName().c_str(), status.c_str()), x + 18, rowY, 17, RAYWHITE);
            DrawText(TextFormat("%d (%d)", p.getRunsScored(), p.getBallsFaced()), x + 335, rowY, 17, WHITE);
            rowY += 26;
        }

        DrawLineEx({(float)x + 15, (float)rowY + 8}, {(float)x + 405, (float)rowY + 8}, 1.5f, GRAY);
        rowY += 18;
        DrawText("BOWLING", x + 18, rowY, 16, SKYBLUE);
        DrawText("W-R (B)", x + 325, rowY, 16, SKYBLUE);
        rowY += 24;

        for (const auto& p : team.getSquad()) {
            if (p.getBallsBowled() > 0 || p.getRunsConceded() > 0) {
                DrawText(p.getName().c_str(), x + 18, rowY, 17, LIGHTGRAY);
                DrawText(TextFormat("%d-%d (%d)", p.getWicketsTaken(), p.getRunsConceded(), p.getBallsBowled()),
                         x + 325, rowY, 17, WHITE);
                rowY += 25;
            }
        }
    };

    drawInningsCard(match.getUserTeamConst(), 115, 148);
    drawInningsCard(match.getAiTeamConst(), 565, 148);

    if (drawStyledButton({280, 598, 240, 52}, "PLAY REMATCH", Color{36, 165, 72, 255}, WHITE, 22)) {
        match.resetMatch(playerPool);
        syncSquadsToMatch();
        state = GameState::TOSS;
    }
    if (drawStyledButton({580, 598, 240, 52}, "MAIN MENU", Color{24, 98, 210, 255}, WHITE, 22)) {
        match.resetMatch(playerPool);
        syncSquadsToMatch();
        state = GameState::MENU;
    }
}

void Game::update(float dt) {
    if (state == GameState::PLAYING) {
        // Animate Timing Bar
        if (timingMovingRight) {
            timingCursor += dt * 1.1f;
            if (timingCursor >= 1.0f) { timingCursor = 1.0f; timingMovingRight = false; }
        } else {
            timingCursor -= dt * 1.1f;
            if (timingCursor <= 0.0f) { timingCursor = 0.0f; timingMovingRight = true; }
        }

        bool reachedBatsman = false;
        bool shotFinished = false;
        cricketBall.update(dt, reachedBatsman, shotFinished);

        if (reachedBatsman) {
            // Launch ball toward random outfield direction
            float destX = (float)GetRandomValue(160, 940);
            float destY = (float)GetRandomValue(210, 540);
            cricketBall.launchHit({destX, destY});
        }

        if (shotFinished) {
            match.resolveDelivery();
            stateTimer = 0.85f;
        }

        if (cricketBall.getPhase() == BallPhase::RESULT_PAUSE) {
            stateTimer -= dt;
            if (stateTimer <= 0.0f) {
                bool transition = match.checkInningsOrMatchTransition();
                if (match.isMatchFinished()) {
                    state = GameState::RESULT;
                } else {
                    cricketBall.resetPositions({550, 465}, {550, 315}, {550, 235});
                    if (!transition && match.isUserBatting()) {
                        // Ready for next user shot
                    }
                }
            }
        }
    }
}

void Game::draw() {
    BeginDrawing();
    switch (state) {
        case GameState::MENU:         drawMenuScreen(); break;
        case GameState::INSTRUCTIONS: drawInstructionsScreen(); break;
        case GameState::TEAM_SELECT:  drawTeamSelectScreen(); break;
        case GameState::TOSS:         drawTossScreen(); break;
        case GameState::PLAYING:      drawPlayingScreen(); break;
        case GameState::RESULT:       drawResultScreen(); break;
    }
    EndDrawing();
}

void Game::runFrame() {
    float dt = GetFrameTime();
    if (dt > 0.05f) dt = 0.05f;
    update(dt);
    draw();
}
