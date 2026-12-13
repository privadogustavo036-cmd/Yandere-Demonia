#pragma once
#include <cstdint>
#include <string>
#include <vector>

namespace yd {

struct Vec { int x = 0; int y = 0; };
enum class Status { Playing, Won, Caught, ObsessionOverflow };

struct Mission {
    const char* id;
    int day;
    const char* title;
    const char* objective;
    int target;
    int rewardSanity;
    int rewardObsession; // aplicado como reducao da obsessao
};

struct Npc {
    std::string name;
    Vec pos;
    std::vector<Vec> route;
    std::size_t waypoint = 0;
    bool scared = false;
};

class Game {
public:
    Game();
    void step(char input);
    std::string stateJson() const;
    std::string mapText() const;
    bool renderPpm(const std::string& path) const;

    Status status() const { return status_; }
    Vec player() const { return player_; }
    int hearts() const { return hearts_; }
    int obsession() const { return obsession_; }
    int suspicion() const { return suspicion_; }
    int sanity() const { return sanity_; }
    int tick() const { return tick_; }
    int missionIndex() const { return missionIndex_; }
    int missionProgress() const;
    int missionsCompleted() const { return missionsCompleted_; }
    const Mission& currentMission() const;
    static const std::vector<Mission>& missions();
    const std::string& message() const { return message_; }

private:
    std::vector<std::string> map_;
    Vec player_{2, 13};
    Vec senpai_{23, 3};
    std::vector<Npc> rivals_;
    Npc teacher_;
    std::vector<Vec> heartItems_;
    Status status_ = Status::Playing;
    int hearts_ = 0;
    int obsession_ = 35;
    int suspicion_ = 0;
    int sanity_ = 100;
    int tick_ = 0;
    int dashCooldown_ = 0;
    char lastDirection_ = 'd';
    int senpaiDirection_ = 1;
    bool hidden_ = false;
    int missionIndex_ = 0;
    int missionsCompleted_ = 0;
    int observeTurns_ = 0;
    int hideTurns_ = 0;
    bool giftGiven_ = false;
    bool seenByTeacher_ = false;
    std::string message_ = "Dia 1 na Academia Sakura. Missao: colete 2 fragmentos de coracao.";

    bool walkable(Vec p) const;
    char tile(Vec p) const;
    void moveNpc(Npc& npc);
    void interact();
    void dash(char direction);
    void collectIfNeeded();
    void updateDanger(bool importantMessage);
    bool occupied(Vec p, const Npc* except = nullptr) const;
    void updateMissions();
};

} // namespace yd

extern "C" {
void* yd_create();
void yd_destroy(void* game);
void yd_step(void* game, char input);
const char* yd_state_json(void* game);
const char* yd_map_text(void* game);
int yd_render_ppm(void* game, const char* path);
}
