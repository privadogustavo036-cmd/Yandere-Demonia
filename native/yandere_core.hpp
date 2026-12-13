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
    int rewardObsession; // applied as an obsession reduction
};

struct Npc {
    std::string name;
    Vec pos;
    std::vector<Vec> route;
    std::size_t waypoint = 0;
    bool scared = false;
    bool eliminated = false;       // removed from the map for good (v0.5.0)
    std::string eliminationMethod; // "", "banishment", "sleep_potion", "anonymous_letter"
    int relationship = 0;          // -100..100
};

struct Item {
    const char* id;
    const char* name;
    char icon;          // map glyph
    Vec pos;            // where it lies in the academy
    bool consumable;
    bool owned = false; // in Yuna's backpack
    bool used = false;  // consumable already spent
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
    Vec senpai() const { return senpai_; }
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
    const std::vector<Item>& inventory() const { return items_; }
    bool hasItem(const std::string& id) const;
    int renRelationship() const { return renRelationship_; }
    int teacherRelationship() const { return teacher_.relationship; }
    const std::vector<Npc>& rivals() const { return rivals_; }
    int rivalsEliminated() const;
    const std::string& ending() const { return ending_; }

private:
    std::vector<std::string> map_;
    Vec player_{2, 13};
    Vec senpai_{23, 3};
    std::vector<Npc> rivals_;
    Npc teacher_;
    std::vector<Vec> heartItems_;
    std::vector<Item> items_;
    int renRelationship_ = 10;
    std::string ending_; // "", "confession", "special_confession"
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
    std::string message_ = "Day 1 at Sakura Academy. Mission: collect 2 heart fragments.";

    bool walkable(Vec p) const;
    char tile(Vec p) const;
    void moveNpc(Npc& npc);
    void interact();
    void dash(char direction);
    void collectIfNeeded();
    void updateDanger(bool importantMessage);
    bool occupied(Vec p, const Npc* except = nullptr) const;
    void updateMissions();
    void useItem(int slot);          // keys 1-6
    void banishRival();              // key X, next to a rival
    void eliminateRival(Npc& rival, const std::string& method);
    bool teacherWitnesses() const;   // teacher close with line of sight
    void changeRelationship(int& value, int delta);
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
