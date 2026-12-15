#ifndef CRICKET_ENGINE_H
#define CRICKET_ENGINE_H

#include "raylib.h"
#include <string>
#include <vector>

// Game Screen States
enum class GameState {
    MENU,
    INSTRUCTIONS,
    TEAM_SELECT,
    TOSS,
    PLAYING,
    RESULT
};

// Batting Shot Choices
enum class ShotType {
    NONE = 0,
    DEFEND,
    NORMAL,
    LOFT
};

// Ball Animation Phases
enum class BallPhase {
    READY,
    BOWLING,
    HIT_FLIGHT,
    RESULT_PAUSE
};

// Base Class to demonstrate Inheritance & Polymorphism
class MatchEntity {
protected:
    int id;
    std::string name;

public:
    MatchEntity(int entityId = 0, const std::string& entityName = "Unknown");
    virtual ~MatchEntity() = default;

    int getId() const { return id; }
    std::string getName() const { return name; }
    void setName(const std::string& newName) { name = newName; }

    virtual void reset() = 0;
    virtual std::string getSummary() const = 0;
};

// 1. Player Class
class Player : public MatchEntity {
private:
    std::string role;      // "BAT", "BOWL", "AR", "WK"
    int battingSkill;      // 1 - 100
    int bowlingSkill;      // 1 - 100
    int runsScored;
    int ballsFaced;
    bool isOut;
    int wicketsTaken;
    int runsConceded;
    int ballsBowled;

public:
    Player(int id = 0, const std::string& name = "", const std::string& role = "BAT",
           int batSkill = 75, int bowlSkill = 50);

    std::string getRole() const { return role; }
    int getBattingSkill() const { return battingSkill; }
    int getBowlingSkill() const { return bowlingSkill; }
    int getRunsScored() const { return runsScored; }
    int getBallsFaced() const { return ballsFaced; }
    bool getIsOut() const { return isOut; }
    int getWicketsTaken() const { return wicketsTaken; }
    int getRunsConceded() const { return runsConceded; }
    int getBallsBowled() const { return ballsBowled; }

    void addRuns(int runs, bool countBall = true);
    void markOut();
    void recordBowlingDelivery(int runsGiven, bool wicket, bool legalBall);

    void reset() override;
    std::string getSummary() const override;
};

// 2. Team Class
class Team : public MatchEntity {
private:
    std::string shortCode;
    Color jerseyColor;
    std::vector<Player> squad;
    int totalRuns;
    int wicketsLost;
    int legalBalls;
    int strikerIndex;
    int nonStrikerIndex;
    int nextBatterIndex;
    int currentBowlerIndex;

public:
    Team(int id = 0, const std::string& name = "Team", const std::string& code = "TM",
         Color color = BLUE);

    void clearSquad();
    void addPlayer(const Player& p);
    const std::vector<Player>& getSquad() const { return squad; }
    std::vector<Player>& getMutableSquad() { return squad; }

    std::string getShortCode() const { return shortCode; }
    Color getJerseyColor() const { return jerseyColor; }
    int getTotalRuns() const { return totalRuns; }
    int getWicketsLost() const { return wicketsLost; }
    int getLegalBalls() const { return legalBalls; }
    std::string getOversString() const;

    Player& getStriker();
    Player& getNonStriker();
    Player& getCurrentBowler();
    const Player& getStrikerConst() const;
    const Player& getNonStrikerConst() const;
    const Player& getCurrentBowlerConst() const;

    void swapStrike();
    void rotateBowler();
    void recordBattingOutcome(int runs, bool isWicket, bool isExtra);
    void recordBowlingOutcome(int runs, bool isWicket, bool isExtra);

    void reset() override;
    std::string getSummary() const override;
};

// 3. Ball Class
class Ball {
private:
    Vector2 startPos;
    Vector2 bouncePos;
    Vector2 batsmanPos;
    Vector2 targetPos;
    Vector2 currentPos;
    float progress;
    float speed;
    BallPhase phase;
    std::vector<Vector2> trail;

public:
    Ball();

    void resetPositions(Vector2 bowler, Vector2 bounce, Vector2 batsman);
    void startDelivery();
    void launchHit(Vector2 destination);
    void update(float dt, bool& reachedBatsman, bool& shotFinished);
    void draw() const;

    BallPhase getPhase() const { return phase; }
    Vector2 getPosition() const { return currentPos; }
    void setPhase(BallPhase newPhase) { phase = newPhase; }
};

// 4. Match Class
class Match {
private:
    Team userTeam;
    Team aiTeam;
    int maxOvers;          // 2 overs per innings
    int currentInnings;    // 1 or 2
    bool userBattingFirst;
    bool tossCompleted;
    bool userWonToss;
    std::string tossResultText;
    std::string lastBallCommentary;
    std::string lastOutcomeBadge;
    Color lastOutcomeColor;
    ShotType pendingShot;
    int pendingRuns;
    bool pendingWicket;
    bool pendingExtra;
    bool matchFinished;

public:
    Match();

    Team& getUserTeam() { return userTeam; }
    Team& getAiTeam() { return aiTeam; }
    const Team& getUserTeamConst() const { return userTeam; }
    const Team& getAiTeamConst() const { return aiTeam; }

    Team& getBattingTeam();
    Team& getBowlingTeam();
    const Team& getBattingTeamConst() const;
    const Team& getBowlingTeamConst() const;

    bool isUserBatting() const;
    int getCurrentInnings() const { return currentInnings; }
    int getMaxOvers() const { return maxOvers; }
    int getTargetScore() const;
    bool isTossCompleted() const { return tossCompleted; }
    bool didUserWinToss() const { return userWonToss; }
    std::string getTossResultText() const { return tossResultText; }
    std::string getCommentary() const { return lastBallCommentary; }
    std::string getOutcomeBadge() const { return lastOutcomeBadge; }
    Color getOutcomeColor() const { return lastOutcomeColor; }
    bool isMatchFinished() const { return matchFinished; }

    void setupDefaultSquads(const std::vector<Player>& pool);
    void performToss(bool userCalledHeads);
    void setTossDecision(bool userBatsFirst);
    void prepareDelivery(ShotType chosenShot);
    void resolveDelivery();
    bool checkInningsOrMatchTransition();
    std::string getWinnerBanner() const;
    Player getManOfTheMatch() const;
    void resetMatch(const std::vector<Player>& pool);
};

// 5. Game Class
class Game {
private:
    const int screenWidth = 1100;
    const int screenHeight = 680;
    GameState state;
    std::vector<Player> playerPool;
    std::vector<int> userSelectedIndices; // 5 players for user
    Match match;
    Ball cricketBall;
    float stateTimer;
    float timingCursor;
    bool timingMovingRight;
    bool autoBowlAI;

    // UI Helper Methods
    bool drawStyledButton(Rectangle rect, const char* text, Color baseColor, Color textColor, int fontSize = 22);
    void drawStadiumBackground();
    void drawMenuScreen();
    void drawInstructionsScreen();
    void drawTeamSelectScreen();
    void drawTossScreen();
    void drawPlayingScreen();
    void drawPitchAndPlayers();
    void drawBroadcastHUD();
    void drawResultScreen();
    void syncSquadsToMatch();

public:
    Game();
    void initPlayerPool();
    void update(float dt);
    void draw();
    void runFrame();
    int getScreenWidth() const { return screenWidth; }
    int getScreenHeight() const { return screenHeight; }
};

#endif
