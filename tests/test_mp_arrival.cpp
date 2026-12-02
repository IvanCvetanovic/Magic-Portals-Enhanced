// A traveller put down close under a platform is not pushed up into it (planning step 229: the beta tester's and the owner's 1-21, where the player
// ended inside two grey slabs after a portal was opened near a ceiling and walked into).
//
// What the engine does, which the suite shows and the port's Portals.cpp works round: a capsule whose AXIS runs through a hull's surface has no
// direction in the engine's contact (CollisionHull.cpp, CollideCapsuleHull, the two fallback normals), and it answers the world's UP whichever face
// that is. On a platform's top that is right; on its UNDERSIDE it pushes the capsule up into the platform. A portal opens in free air wherever the
// tap was, up to the platform's face, so a traveller can be put down with the top of his axis (9 above his centre) through the face. The fix lowers
// him to just under the face and the engine's ordinary contact does the rest (game/sim/Portals.cpp, LowerOutOfOverhead).
//
// level20 (1-21): single_block_plat_ent_862 (a hull, x 256-320, y 128-160, its corners chamfered 9.6) touches bridge01_ent_818 (a hull, x 320-576,
// y 128-192) at x 320, and under the first lies the pocket the plate is in: its floor single_block_plat_ent_828 has its top at y 224, where a
// player stands with his centre at y 206.4. level19 (1-20): platform_ent_1058, the plank over the alcove (x 220-476, y 112-144); the recorded
// route aims its third pair at (300, 168) because (300, 150) put him inside it.
//
// Run against the code before the fix, this suite fails on the arrivals whose exit is 0.5 to about 9 units under an underside (the 1-21 rows from
// y 160.5 to 169, the 1-20 rows from 144.5 to 153) and shows the tester's picture: he ends at (314.10, 142.22), his centre inside both slabs.
//
// The second half of the suite (from "A TRAVELLER WHO ARRIVES INSIDE A BLOCK") is planning step 288: an arrival with the centre INSIDE a hull, which the
// lowering above skips, and which the engine cannot get out of when a second solid pushes the other way (2-27, 4-26).
//
// Reads the converted levels and Enhanced's data from outside this repository, and skips (77), saying where it looked, when either is absent.

#include "TestHarness.hpp"
#include "MpSuite.hpp"

#include "core/Components.hpp"
#include "sim/Game.hpp"
#include "sim/Impacts.hpp"
#include "sim/Player.hpp"
#include "sim/Portals.hpp"
#include "sim/Units.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <functional>
#include <limits>
#include <string>
#include <system_error>
#include <vector>

using namespace MagicPortals;
using Supersonic::ConvexHullColliderComponent;
using Supersonic::RigidBodyComponent;
using Supersonic::TransformComponent;

namespace {

const std::string kLevels = MAGICPORTALS_LEVELS_DIR;
const std::string kData = MAGICPORTALS_DATA_DIR;
constexpr float kStep = 1.0f / 60.0f;
// Long enough for a fall from the platform's underside to the pocket's floor, and a rest.
constexpr int kTicksAfter = 240;
// The most a traveller is put lower than the exit: the half of his axis (9 units) he can have inside the hull, and the margin Portals.cpp leaves under the face.
constexpr double kMostLoweredPx = 9.0 + 0.5;
// What the world's float metres lose on the way from pixels and back.
constexpr double kRoundingPx = 1e-3;

struct Run {
    Game::Data data;
    entt::registry registry;
    Game::Level level;
};

// `adjust`, where there is one, edits the rules between their loading and the level's start (the suite's own cases of a limit and an off switch).
bool Begin(const std::string& levelName, Run& run, const std::function<void(Game::Data&)>& adjust = {}) {
    std::string error;
    bool ok = Game::LoadData(kLevels + "/" + levelName + ".tscn", kData,
                             std::filesystem::temp_directory_path() / "supersonic-test-mp-arrival", run.data, error);
    if (ok && adjust) adjust(run.data);
    ok = ok && Game::Start(run.data, run.registry, run.level, error);
    CHECK_MSG(ok, levelName + ": " + error);
    return ok;
}

// `direction` is the walk pad: -1 left, 1 right.
void Tick(Run& run, float direction = 0.0f) { Game::Tick(run.data, run.registry, run.level, direction, kStep); }

glm::dvec2 PlayerPx(const Run& run) {
    return Units::ToPixels(run.registry.get<TransformComponent>(run.level.player).position);
}

std::string Px(const glm::dvec2& at) {
    char text[48];
    std::snprintf(text, sizeof text, "(%.2f, %.2f)", at.x, at.y);
    return text;
}

// One arrival, `x` and `y` being where the exit portal is opened: the player, settled at his spawn, is taken through a pair whose far end is there.
struct Outcome {
    bool began = false;
    int traversals = 0;
    double leastY = std::numeric_limits<double>::infinity(); // the highest his centre gets from the traversal on (+y down)
    glm::dvec2 exitPx{0.0};                                   // the exit as the traversal tick had it (the portal hovers a little)
    glm::dvec2 arrival{0.0};                                  // where he is on the tick of the traversal
    glm::dvec2 end{0.0};                                      // where he is kTicksAfter ticks on
};

Outcome Arrive(const std::string& levelName, double x, double y) {
    Outcome out;
    Run run;
    if (!Begin(levelName, run)) return out;
    out.began = true;
    for (int tick = 0; tick < 30; ++tick) Tick(run); // settled at the spawn
    CHECK_MSG(run.level.portals.TryPlace(glm::dvec2(x, y)), levelName + ": the exit portal opens at " + Px(glm::dvec2(x, y)));
    // A portal on the player: he is in it, and goes to the first.
    CHECK_MSG(run.level.portals.TryPlace(PlayerPx(run)), levelName + ": the portal on the player opens");
    bool seen = false;
    for (int tick = 0; tick < kTicksAfter; ++tick) {
        Tick(run);
        if (run.level.portals.traversals == 0) continue;
        const glm::dvec2 at = PlayerPx(run);
        if (!seen) {
            seen = true;
            out.arrival = at;
            if (!run.level.portals.transits.empty()) out.exitPx = run.level.portals.transits.front().exitPx;
        }
        out.leastY = std::min(out.leastY, at.y);
    }
    out.traversals = run.level.portals.traversals;
    out.end = PlayerPx(run);
    return out;
}

std::string Label(const char* what, double x, double y) {
    char text[64];
    std::snprintf(text, sizeof text, "%s exit at (%.1f, %.1f): ", what, x, y);
    return text;
}

bool StandsInThePocket(const Outcome& out) {
    return out.end.y > 200.0 && out.end.y < 212.0 && out.end.x > 256.0 && out.end.x < 320.0;
}

void AnArrivalUnderAPlatformIsNotPushedUpIntoIt() {
    // Over the pocket, from its left end to where slab 862 meets the bridge (x 320), 0.5 to 10 units under the slab's underside (y 160; his axis's top
    // end is 9 above his centre, so any y under 169 puts it through the face, and the chamfered corner at x 310 to 320 reaches lower). Before the fix
    // the engine sent him UP into the slab and held him there: the owner's and the tester's picture, his centre about (314, 140), inside both grey
    // slabs. After it his centre stays under the underside and he falls to the pocket's floor.
    for (double y = 160.5; y < 170.0; y += 1.5) {
        for (double x = 266.0; x < 320.0; x += 2.0) {
            const Outcome out = Arrive("level20", x, y);
            if (!out.began) return;
            const std::string at = Label("1-21", x, y);
            CHECK_MSG(out.traversals == 1, at + "he went through the pair");
            CHECK_MSG(out.leastY >= 160.0, at + "his centre never went up into the platform (least y " + std::to_string(out.leastY) + ")");
            CHECK_MSG(StandsInThePocket(out), at + "he stands on the pocket's floor, at " + Px(out.end));
        }
    }
}

void TheSeamOfTheSlabAndTheBridge() {
    // The corner the owner's picture is of: slab 862's chamfered underside runs up to x 320, where the bridge's side face (x 320, down to y 188.8)
    // stands beside it, 1 to 10 units from the exit. Both hulls are in play, and the order the engine takes the pair in is the engine's, so the arrivals
    // are taken at one unit steps along the last 10 units before the seam, at three heights.
    for (const double y : {162.0, 165.0, 168.0}) {
        for (double x = 310.0; x <= 319.0; x += 1.0) {
            const Outcome out = Arrive("level20", x, y);
            if (!out.began) return;
            const std::string at = Label("1-21 seam", x, y);
            CHECK_MSG(out.traversals == 1, at + "he went through the pair");
            CHECK_MSG(out.leastY >= 160.0, at + "his centre never went up into the platform (least y " + std::to_string(out.leastY) + ")");
            CHECK_MSG(StandsInThePocket(out), at + "he stands on the pocket's floor, at " + Px(out.end));
            // What the fix did to the arrival is the recorded deviation and no more: lowered, by at most his half axis and the margin. The portal hovers a
            // little (about 2 units), so an exit opened at 168 is sometimes under the reach of the axis and sometimes not, and then he is put at the exit
            // itself (to the float rounding of the world's metres); at 162 the axis is inside the face whatever the hover, and he is lowered.
            const double lowered = out.arrival.y - out.exitPx.y;
            CHECK_MSG(lowered >= -kRoundingPx && lowered <= kMostLoweredPx + kRoundingPx,
                      at + "put down lower than the exit by " + std::to_string(lowered) + " units");
            if (y == 162.0) CHECK_MSG(lowered > 0.4, at + "he was lowered, by " + std::to_string(lowered) + " units");
        }
    }
}

// A KNIGHT WITH THE ORIGINAL'S BODY (planning step 253): the capsule of 3-21's knights is centred on the entity point, 11.1 over the body's position,
// and the lowering above must judge the capsule where it is. Platform 1558's underside is flat at y 128 from x 104 to 348, over the strip of floor (top 224).
// A knight put down 1.5 to 12 units under it, its axis's top end through the face, is lowered to just under it and falls to the floor; ignoring the
// collider's centre would leave the top of its axis 11.1 inside the platform, where the engine's answer is UP.
void AKnightWithTheOriginalsBodyPutDownUnderAPlatformIsNotPushedUpIntoIt() {
    for (const double below : {1.5, 4.0, 8.0, 12.0}) {
        Run run;
        if (!Begin("level20b", run)) return;
        for (int tick = 0; tick < 30; ++tick) Tick(run);
        entt::entity knight = entt::null;
        for (const auto& minion : run.level.minions.minions) {
            if (minion.name == "minion_spawn_1582") knight = minion.body; // knight A, on the floor strip
        }
        CHECK_MSG(knight != entt::null, "3-21's knight A is there");
        if (knight == entt::null) return;
        const double above = run.level.minions.rules.EntityAboveCentrePx();
        const auto bodyPx = [&] { return Units::ToPixels(run.registry.get<TransformComponent>(knight).position); };
        const std::string at = "3-21 knight, exit " + std::to_string(below) + " under the underside: ";
        CHECK_MSG(run.level.portals.TryPlace(glm::dvec2(200.0, 128.0 + below)), at + "the exit portal opens");
        CHECK_MSG(run.level.portals.TryPlace(bodyPx()), at + "the portal on the knight opens");
        double leastCentreY = std::numeric_limits<double>::infinity();
        for (int tick = 0; tick < kTicksAfter; ++tick) {
            Tick(run);
            if (run.level.portals.traversals == 0) continue;
            leastCentreY = std::min(leastCentreY, bodyPx().y - above);
        }
        CHECK_MSG(run.level.portals.traversals >= 1, at + "the knight went through the pair");
        CHECK_MSG(leastCentreY >= 128.0 - kRoundingPx, at + "its capsule's centre never went up into the platform (least y " + std::to_string(leastCentreY) + ")");
        // It falls to what stands under the platform there: block00_low_emissive_ent_1573 (x 192 to 256, top 192) and the strip of floor beyond it.
        CHECK_MSG(bodyPx().y > 175.0, at + "and it ends standing well under the platform, at " + Px(bodyPx()));
    }
}

void The1_20ArrivalThatWalkedThroughThePlankStaysUnderIt() {
    // The recorded route's third pair is aimed at (300, 168), not (300, 150): the exit 6 units under the plank's underside (y 144) put the capsule INTO the
    // plank, and he walked left through it and the post. From exits 1 to 12 units under it he is now put under it and falls to the alcove's floor.
    for (const double y : {145.0, 150.0, 152.0, 156.0}) {
        for (const double x : {240.0, 300.0, 360.0, 428.0}) {
            const Outcome out = Arrive("level19", x, y);
            if (!out.began) return;
            const std::string at = Label("1-20", x, y);
            CHECK_MSG(out.traversals == 1, at + "he went through the pair");
            CHECK_MSG(out.leastY >= 144.0, at + "his centre never went up into the plank (least y " + std::to_string(out.leastY) + ")");
            CHECK_MSG(out.end.y > 144.0, at + "and he ends under it, at " + Px(out.end));
        }
    }
}

void AnArrivalClearOfEveryHullIsExactlyWhereThePortalIs() {
    // The fix acts only where the top of his axis is inside a hull and his centre is not. Everywhere else he is put at the exit itself, to the hundredth
    // of a unit: in the open air, in the pocket under the underside by more than his axis, where the bottom of his axis is in 1-20's floor (the engine's
    // UP is right there, and he ends standing on it), and in 1-20 clear under the plank (the route's own aim).
    struct Case {
        const char* level;
        glm::dvec2 at;
        const char* why;
    };
    const Case cases[] = {
        {"level20", {290.0, 195.0}, "in the pocket's open air"},
        {"level19", {330.0, 218.0}, "on the alcove's floor (the bottom of his axis in it)"},
        {"level20", {250.0, 100.0}, "in open air, clear of every platform"},
        {"level19", {300.0, 170.0}, "1-20's own aim, clear under the plank"},
    };
    for (const Case& c : cases) {
        const Outcome out = Arrive(c.level, c.at.x, c.at.y);
        if (!out.began) return;
        const std::string at = std::string(c.level) + " " + Px(c.at) + " " + c.why + ": ";
        CHECK_MSG(out.traversals == 1, at + "he went through the pair");
        CHECK_MSG(glm::length(out.arrival - out.exitPx) < 0.01,
                  at + "put down at the exit itself: at " + Px(out.arrival) + ", exit " + Px(out.exitPx));
        if (c.at.y == 218.0) {
            // On the floor he ends standing on it, as before: the alcove's floor top is y 224, where a player's centre is 206.4.
            CHECK_MSG(out.end.y > 200.0 && out.end.y < 212.0, at + "and he ends standing on the floor, at " + Px(out.end));
        }
    }
}

// A TRAVELLER WHO ARRIVES INSIDE A BLOCK (planning step 288, ARRIVE-1: a player's picture of 2-27, the wizard resting in the top block with only his lower half
// showing, and a second wedge in 4-26). A portal can open inside a platform, a block or a bridge (a shot's ray ignores a body it starts inside, Shot.cpp), and
// the traveller is put exactly there, as the original puts him. The engine's contact then has no way out: a capsule whose axis runs through a hull's
// surface is answered with the world's UP whichever face it is (CollisionHull.cpp:476 and :481), so in 2-27, where the top block (single_block_plat_no_emissive_ent_994,
// x 108 to 172, y -12 to 20) overlaps the ceiling's collider (y under 0), the ceiling pushes him down and the block pushes him up on every tick: he rests at y 9.07,
// ungrounded and with the pad ignored, for good. Portals.cpp (PutClearOfBlock) puts a capsule traveller whose centre is inside a hull at the nearest place where
// his whole capsule is clear of every solid. What follows is what it must do and what it must leave alone.

constexpr int kSettleTicks = 300;      // five seconds: long enough to fall from the ceiling to the platform under 2-27's block, and to rest
constexpr int kWalkLeftTicks = 45;
constexpr int kWalkRightTicks = 90;
// A walk that carried him this far is a walk. (A wedged player did not move at all: the harness's walks of 120 ticks left him within 6 units of the spot.)
constexpr double kWalkedPx = 10.0;
// The engine rests a body about 0.005 m (0.28 px) into what holds it; a capsule that is further into a solid than a pixel is not resting.
constexpr double kRestOverlapPx = 1.0;
// The guard leaves 0.5 px between the capsule and what it clears (Portals.cpp, kAxisClearancePx); what the world's float metres lose is under 1e-3.
constexpr double kClearPx = 0.5 - 1e-3;

void RemoveCrates(Run& run) {
    std::vector<entt::entity> gone;
    for (const auto& [name, entity] : run.level.built.entities) {
        if (name.rfind("crate", 0) == 0 && run.registry.valid(entity)) gone.push_back(entity);
    }
    for (const entt::entity entity : gone) {
        Game::Forget(run.level, entity);
        run.registry.destroy(entity);
    }
}

// The static and kinematic solids `body` collides with, as shapes in pixels; `hullsOnly` keeps the convex hulls (the platforms, blocks and bridges).
std::vector<Impacts::Shape> StaticSolids(Run& run, entt::entity body, bool hullsOnly) {
    std::vector<Impacts::Shape> shapes;
    for (const entt::entity entity : run.registry.view<TransformComponent>()) {
        if (entity == body) continue;
        const auto* rigid = run.registry.try_get<RigidBodyComponent>(entity);
        if (rigid != nullptr && !rigid->isKinematic) continue;
        if (hullsOnly && run.registry.try_get<ConvexHullColliderComponent>(entity) == nullptr) continue;
        if (!Impacts::Collides(run.registry, body, entity)) continue;
        Impacts::Shape shape;
        if (Impacts::ShapeOf(run.registry, entity, shape)) shapes.push_back(std::move(shape));
    }
    return shapes;
}

// Whether `p` lies inside the convex outline (even-odd crossings, +y down).
bool PolygonHolds(const std::vector<glm::dvec2>& outline, const glm::dvec2& p) {
    bool in = false;
    for (std::size_t i = 0, j = outline.size() - 1; i < outline.size(); j = i++) {
        const glm::dvec2& a = outline[i];
        const glm::dvec2& b = outline[j];
        if ((a.y > p.y) != (b.y > p.y) && p.x < a.x + (p.y - a.y) * (b.x - a.x) / (b.y - a.y)) in = !in;
    }
    return in;
}

bool InsideAHull(Run& run, entt::entity body, const glm::dvec2& at) {
    for (const Impacts::Shape& hull : StaticSolids(run, body, true)) {
        if (hull.core.size() >= 3 && PolygonHolds(hull.core, at)) return true;
    }
    return false;
}

// What the capsule of `body` is, where it is now: its centre, whether that is inside a hull, and the least gap to any static solid (negative: overlapping).
struct Survey {
    glm::dvec2 centre{0.0};
    bool centreInHull = false;
    double leastGapPx = std::numeric_limits<double>::infinity();
};

Survey Look(Run& run, entt::entity body) {
    Survey out;
    Impacts::Shape self;
    if (!Impacts::ShapeOf(run.registry, body, self) || self.core.empty()) return out;
    out.centre = (self.core.front() + self.core.back()) * 0.5;
    out.centreInHull = InsideAHull(run, body, out.centre);
    for (const Impacts::Shape& solid : StaticSolids(run, body, false)) {
        out.leastGapPx = std::min(out.leastGapPx, Impacts::Between(self, solid).px);
    }
    return out;
}

bool PlayerLives(const Run& run) { return run.level.player != entt::null && run.registry.valid(run.level.player); }

// One arrival and what became of him.
struct Fate {
    bool began = false;
    bool went = false;     // through the pair
    glm::dvec2 exitPx{0.0}; // the exit as the traversal tick had it
    glm::dvec2 arrival{0.0};
    Survey atArrival;      // his capsule on the tick he arrived
    bool alive = false;
    glm::dvec2 rest{0.0};  // kSettleTicks later
    Survey atRest;
    bool grounded = false;
    double leftPx = 0.0;   // how far a walk to the left then carried him (positive: leftwards)
    double rightPx = 0.0;  // and one to the right after it
};

void Settle(Run& run, Fate& fate) {
    for (int tick = 0; tick < kSettleTicks && PlayerLives(run); ++tick) Tick(run);
    fate.alive = PlayerLives(run);
    if (!fate.alive) return;
    fate.rest = PlayerPx(run);
    fate.atRest = Look(run, run.level.player);
    fate.grounded = Player::Grounded(run.registry, run.level.player, run.data.tuning);
    const auto walk = [&](float direction, int ticks) {
        const double from = PlayerPx(run).x;
        for (int tick = 0; tick < ticks && PlayerLives(run); ++tick) Tick(run, direction);
        return PlayerLives(run) ? PlayerPx(run).x - from : 0.0;
    };
    fate.leftPx = -walk(-1.0f, kWalkLeftTicks);
    fate.rightPx = walk(1.0f, kWalkRightTicks);
}

// One tick, noting where he is put on the tick the pair carries him (the portal on him opens, and the traversal follows).
void TickNoting(Run& run, Fate& fate) {
    Tick(run);
    if (fate.went || run.level.portals.traversals == 0) return;
    fate.went = true;
    fate.arrival = PlayerPx(run);
    fate.atArrival = Look(run, run.level.player);
    if (!run.level.portals.transits.empty()) fate.exitPx = run.level.portals.transits.front().exitPx;
}

// Waits for the traversal.
void AwaitArrival(Run& run, Fate& fate, int mostTicks) {
    for (int tick = 0; tick < mostTicks && !fate.went; ++tick) TickNoting(run, fate);
}

// The player, settled at his spawn, is taken through a pair whose far end is opened at `exit` (as Arrive does), and followed.
Fate Come(const std::string& levelName, const glm::dvec2& exit, bool withoutCrates,
          const std::function<void(Game::Data&)>& adjust = {}) {
    Fate fate;
    Run run;
    if (!Begin(levelName, run, adjust)) return fate;
    fate.began = true;
    if (withoutCrates) RemoveCrates(run);
    for (int tick = 0; tick < 40; ++tick) Tick(run);
    CHECK_MSG(run.level.portals.TryPlace(exit), levelName + ": the exit portal opens at " + Px(exit));
    CHECK_MSG(run.level.portals.TryPlace(PlayerPx(run)), levelName + ": the portal on the player opens");
    AwaitArrival(run, fate, 120);
    if (fate.went) Settle(run, fate);
    return fate;
}

// The same through REAL SHOTS, as a player makes them: the player stands at `stand` (a level's own spawn when none), the handle (and the reflector that follows
// it) is put at `handleAt` when there is one, a first shot is tapped at `tap` and opens `portal`, and a second is tapped on the player.
Fate Shot(const std::string& levelName, bool withoutCrates, const glm::dvec2* stand, const glm::dvec2* handleAt, const glm::dvec2& tap,
          glm::dvec2& portal) {
    Fate fate;
    Run run;
    if (!Begin(levelName, run)) return fate;
    fate.began = true;
    if (withoutCrates) RemoveCrates(run);
    if (stand != nullptr) {
        auto& transform = run.registry.get<TransformComponent>(run.level.player);
        const glm::vec3 world = Units::ToWorld(stand->x, stand->y);
        transform.position = glm::vec3(world.x, world.y, transform.position.z);
    }
    if (handleAt != nullptr) {
        for (auto& handle : run.level.handles.handles) handle.atPx = *handleAt;
        for (auto& follower : run.level.handles.followers) follower.atPx = *handleAt;
        for (auto& reflector : run.level.portals.reflectors) reflector.centrePx = *handleAt;
    }
    for (int tick = 0; tick < 40; ++tick) Tick(run);
    const auto fire = [&](const glm::dvec2& at) {
        const bool fired = run.level.portals.Shoot(run.registry, at);
        CHECK_MSG(fired, levelName + ": the shot at " + Px(at) + " leaves");
        // The shot on the player opens his portal at the end of its flight, and the traversal can follow at once: it is noted wherever it falls.
        for (int tick = 0; tick < 400 && run.level.portals.flight; ++tick) TickNoting(run, fate);
        for (int tick = 0; tick < 30; ++tick) TickNoting(run, fate);
        return fired;
    };
    if (!fire(tap)) return fate;
    CHECK_MSG(run.level.portals.placed.size() == 1, levelName + ": the first shot opened a portal");
    if (run.level.portals.placed.size() != 1) return fate;
    portal = run.level.portals.placed.back().basePx;
    if (!fire(PlayerPx(run))) return fate;
    AwaitArrival(run, fate, 600);
    if (fate.went) Settle(run, fate);
    return fate;
}

// What an arrival inside a block must come to: through the pair, clear of every static solid the tick he arrives, nowhere inside a hull after kSettleTicks,
// standing on something, and able to walk.
void CheckCameOutClear(const Fate& fate, const std::string& at, bool canWalkLeft = true) {
    CHECK_MSG(fate.went, at + "he went through the pair");
    if (!fate.went) return;
    CHECK_MSG(!fate.atArrival.centreInHull, at + "his centre is not inside a hull where he is put down, at " + Px(fate.arrival));
    CHECK_MSG(fate.atArrival.leastGapPx >= kClearPx,
              at + "his capsule is clear of every static solid where he is put down (least gap " + std::to_string(fate.atArrival.leastGapPx) +
                  " at " + Px(fate.arrival) + ")");
    CHECK_MSG(fate.alive, at + "he is alive after " + std::to_string(kSettleTicks) + " ticks");
    if (!fate.alive) return;
    CHECK_MSG(!fate.atRest.centreInHull, at + "his centre is not inside a hull at rest, at " + Px(fate.rest));
    CHECK_MSG(fate.atRest.leastGapPx > -kRestOverlapPx,
              at + "no static solid holds his capsule at rest (least gap " + std::to_string(fate.atRest.leastGapPx) + " at " + Px(fate.rest) + ")");
    CHECK_MSG(fate.grounded, at + "he stands on something at rest, at " + Px(fate.rest));
    CHECK_MSG(fate.rightPx > kWalkedPx, at + "a walk to the right moves him, by " + std::to_string(fate.rightPx));
    if (canWalkLeft) CHECK_MSG(fate.leftPx > kWalkedPx, at + "a walk to the left moves him, by " + std::to_string(fate.leftPx));
}

// 2-27 (level26a), the crates burned as in the player's picture. The exit (167, 8.5) is where the harness's wizard rests in the picture: inside the top block, his
// capsule through the ceiling's collider as well. After the fix he comes out beside the block (the nearest place his capsule is clear of the block AND the ceiling).
void The2_27WizardInTheTopBlockIsPutClearOfIt() {
    const glm::dvec2 exit(167.0, 8.5);
    Run probe;
    if (!Begin("level26a", probe)) return;
    RemoveCrates(probe);
    CHECK_MSG(InsideAHull(probe, probe.level.player, exit), "2-27: (167, 8.5) is inside a hull, the top block (the case is what it says)");

    const Fate fate = Come("level26a", exit, true);
    if (!fate.began) return;
    CheckCameOutClear(fate, "2-27 exit (167, 8.5): ");
    // He is moved, and not far: the nearest clear place is a few tens of units from the exit (the block is 32 units thick, his capsule 36 tall).
    if (fate.went) {
        const double moved = glm::length(fate.arrival - fate.exitPx);
        CHECK_MSG(moved > 5.0 && moved < 60.0, "2-27 exit (167, 8.5): he was put down " + std::to_string(moved) + " units from the exit");
    }
}

// The three portals the player's own shots make there: the handle (and the reflector that follows it) dragged beside the top block, a tap on it from the door
// ledge. The coordinates are the investigation's; the checks that the points are what they were, and inside the block, keep the case from passing for nothing.
void The2_27ShotsThatOpenAPortalInTheTopBlock() {
    struct Case {
        glm::dvec2 handle;
        glm::dvec2 portal; // where the shot opened it
    };
    const Case cases[] = {
        {{172.0, 16.0}, {162.87, 7.01}},
        {{166.0, 22.0}, {150.75, 7.01}},
        {{172.0, 22.0}, {155.68, 6.81}},
    };
    const glm::dvec2 stand(60.0, 126.0);
    for (const Case& c : cases) {
        const std::string at = "2-27 handle " + Px(c.handle) + ": ";
        glm::dvec2 portal(0.0);
        const Fate fate = Shot("level26a", true, &stand, &c.handle, c.handle, portal);
        if (!fate.began) return;
        CHECK_MSG(glm::length(portal - c.portal) < 0.5, at + "the shot opened its portal at " + Px(portal) + ", where the investigation had it: " + Px(c.portal));
        Run probe;
        if (!Begin("level26a", probe)) return;
        RemoveCrates(probe);
        CHECK_MSG(InsideAHull(probe, probe.level.player, portal), at + "and that point is inside a hull");
        CheckCameOutClear(fate, at);
    }
}

// 4-26 (level25c): a tap at (11, 153) from the spawn opens its portal inside double_block_plat_no_emissive_ent_1855 (x 0 to 128, y 144 to 176) against the
// left wall, through the head-height retry. He used to oscillate between x -5.9 and 5.9 at y 163 to 169, and walking did nothing. The nearest clear place is
// straight up, onto the block's top, with the wall 1.9 units from his side: a walk to the left has nowhere to go and is not asked to.
void The4_26PortalInTheLeftBlockPutsHimOutOfIt() {
    glm::dvec2 portal(0.0);
    const Fate shot = Shot("level25c", false, nullptr, nullptr, glm::dvec2(11.0, 153.0), portal);
    if (shot.began) {
        CHECK_MSG(glm::length(portal - glm::dvec2(11.0, 153.2)) < 0.5, "4-26 shot: its portal is at " + Px(portal) + ", where the investigation had it: (11.00, 153.20)");
        CheckCameOutClear(shot, "4-26 shot at (11, 153): ", false);
        CHECK_MSG(shot.rest.y < 144.0, "4-26 shot at (11, 153): he rests above the block's top (y 144), at " + Px(shot.rest));
    }
    // The same by a portal put where the tap was, from the spawn.
    const Fate direct = Come("level25c", glm::dvec2(11.0, 153.0), false);
    if (direct.began) CheckCameOutClear(direct, "4-26 exit (11, 153): ", false);
}

// A grid over the top block of 2-27 and under its ceiling: every exit from x 104 to 184 and y -6 to 32. Those with the centre inside the block are put clear of it
// (the old code left 191 of 420 on a finer grid wedged for good); the others (the centre outside every hull, even with the capsule through the block's side or
// the ceiling) are the old code's and stay where the exit says.
void The2_27GridOverTheTopBlock() {
    Run probe;
    if (!Begin("level26a", probe)) return;
    RemoveCrates(probe);
    for (double y = -6.0; y <= 32.0; y += 4.0) {
        for (double x = 104.0; x <= 184.0; x += 8.0) {
            const std::string at = "2-27 exit " + Px(glm::dvec2(x, y)) + ": ";
            const Fate fate = Come("level26a", glm::dvec2(x, y), true);
            if (!fate.began) return;
            CHECK_MSG(fate.went, at + "he went through the pair");
            if (!fate.went) continue;
            // Judged by the exit as the traversal tick had it: the portal hovers about 2 units, which puts an exit near a block's edge on either side of it.
            if (InsideAHull(probe, probe.level.player, fate.exitPx)) {
                CheckCameOutClear(fate, at);
            } else {
                // Nothing here is the guard's: he is put at the exit itself (to the hundredth of a unit), or lowered under a platform as step 229 does.
                CHECK_MSG(glm::length(fate.arrival - fate.exitPx) < 0.01 + kMostLoweredPx, at + "put down at the exit or lowered, at " + Px(fate.arrival));
            }
        }
    }
}

// Where the guard does nothing: the centre outside every hull, though the capsule is through the block's right face and the ceiling (exit (176, 8.5): the block's
// face is at x 172, 4 units off, and his top is 9.6 above the ceiling's edge). He is put at the exit exactly, as before.
void AnArrivalWithTheCentreOutsideEveryHullIsLeftWhereItIs() {
    const glm::dvec2 exit(176.0, 8.5);
    const Fate fate = Come("level26a", exit, true);
    if (!fate.began) return;
    CHECK_MSG(fate.went, "2-27 exit (176, 8.5): he went through the pair");
    if (!fate.went) return;
    CHECK_MSG(glm::length(fate.arrival - fate.exitPx) < 0.01,
              "2-27 exit (176, 8.5): put down at the exit itself, at " + Px(fate.arrival) + " from " + Px(fate.exitPx));
}

// A body the solver moves lies beside the nearest clear place. 2-19 (level18): block00_ent_824 (x 128 to 192, y 286 to 350) has a rolling stone (radius 30, about
// (226.5, 287.8)) on its right. An exit at (171.2, 313.6) in the block has its nearest place clear of every STATIC solid just right of the block, 10 units from its
// face and inside the stone's reach; the next step pressed him into the block against the stone and he rested at (190.9, 301.5) with his centre inside the hull, for
// good (found by the sweep of every level's hulls that went with this step). The search treats the stone as a solid too, and he comes out clear of it as well.
void AnArrivalBesideARollingStoneIsNotPressedIntoTheBlock() {
    Run probe;
    if (!Begin("level18", probe)) return;
    CHECK_MSG(InsideAHull(probe, probe.level.player, glm::dvec2(171.2, 313.6)), "2-19: (171.2, 313.6) is inside a hull, block00_ent_824");
    const Fate fate = Come("level18", glm::dvec2(171.2, 313.6), false);
    if (!fate.began) return;
    CHECK_MSG(fate.went, "2-19 exit (171.2, 313.6): he went through the pair");
    if (!fate.went) return;
    CHECK_MSG(!fate.atArrival.centreInHull && fate.atArrival.leastGapPx >= kClearPx,
              "2-19 exit (171.2, 313.6): clear of every static solid where he is put down, at " + Px(fate.arrival));
    CHECK_MSG(fate.alive, "2-19 exit (171.2, 313.6): he is alive after " + std::to_string(kSettleTicks) + " ticks");
    if (!fate.alive) return;
    CHECK_MSG(!fate.atRest.centreInHull && fate.atRest.leastGapPx > -kRestOverlapPx,
              "2-19 exit (171.2, 313.6): the stone does not press him into the block; at rest at " + Px(fate.rest) + " (least gap " +
                  std::to_string(fate.atRest.leastGapPx) + ", centre in a hull " + std::to_string(fate.atRest.centreInHull) + ")");
}

// The search is bounded and deterministic. A limit under the way out leaves the arrival where the exit says (the old behaviour, wedged and all), a limit of
// zero (a hand-built rule set) is the same, and the same arrival twice is the same end state to the last bit.
void TheSearchIsBoundedAndDeterministic() {
    const glm::dvec2 exit(167.0, 8.5);
    const auto limit = [](double px) { return [px](Game::Data& data) { data.portals.arrival.searchLimitPx = px; }; };
    for (const double px : {3.0, 0.0}) {
        const Fate fate = Come("level26a", exit, true, limit(px));
        if (!fate.began) return;
        CHECK_MSG(fate.went, "2-27 limit " + std::to_string(px) + ": he went through the pair");
        if (!fate.went) continue;
        CHECK_MSG(glm::length(fate.arrival - fate.exitPx) < 0.01,
                  "2-27 limit " + std::to_string(px) + ": no clear place within the limit, so he is put at the exit itself, at " + Px(fate.arrival));
    }
    const Fate first = Come("level26a", exit, true);
    const Fate second = Come("level26a", exit, true);
    CHECK_MSG(first.went && second.went && first.arrival == second.arrival && first.rest == second.rest,
              "2-27: the same arrival twice ends in the same state: " + Px(first.arrival) + " and " + Px(second.arrival) + ", " + Px(first.rest) + " and " +
                  Px(second.rest));
}

// A knight is a capsule too, and goes through the same Teleport. 3-21's knight A (level20b, the body 11.1 under the centre of its capsule) is put down with its
// centre inside platform 1558 (x 98 to 354, y 96 to 128), 4 units above its middle; the nearest clear place is on top of it (the way down is 8 units further, and
// 3-21's third knight walks the platform's left part, so the exit is at its right end: a body the solver moves counts as a solid in the search).
void AKnightPutDownInsideAPlatformIsPutOnItsTop() {
    Run run;
    if (!Begin("level20b", run)) return;
    for (int tick = 0; tick < 30; ++tick) Tick(run);
    entt::entity knight = entt::null;
    for (const auto& minion : run.level.minions.minions) {
        if (minion.name == "minion_spawn_1582") knight = minion.body;
    }
    CHECK_MSG(knight != entt::null, "3-21's knight A is there");
    if (knight == entt::null) return;
    const double above = run.level.minions.rules.EntityAboveCentrePx();
    const auto bodyPx = [&] { return Units::ToPixels(run.registry.get<TransformComponent>(knight).position); };
    const glm::dvec2 exit(320.0, 108.0 + above); // the capsule's centre is at y 108, at the platform's right end, away from the knight that walks its left part
    CHECK_MSG(InsideAHull(run, knight, glm::dvec2(exit.x, exit.y - above)), "3-21: the knight's centre at the exit is inside a hull, platform 1558");
    CHECK_MSG(run.level.portals.TryPlace(exit), "3-21: the exit portal opens");
    CHECK_MSG(run.level.portals.TryPlace(bodyPx()), "3-21: the portal on the knight opens");
    for (int tick = 0; tick < kSettleTicks + 60 && run.level.portals.traversals == 0; ++tick) Tick(run);
    CHECK_MSG(run.level.portals.traversals >= 1, "3-21: the knight went through the pair");
    if (run.level.portals.traversals == 0) return;
    const Survey now = Look(run, knight);
    CHECK_MSG(!now.centreInHull && now.leastGapPx >= kClearPx,
              "3-21: the knight is put down clear of every static solid (centre in a hull " + std::to_string(now.centreInHull) + ", least gap " +
                  std::to_string(now.leastGapPx) + ") at " + Px(now.centre));
    // It goes on its way (its waypoints are on the floor strip under the platform), so only the first moments say where it was put.
    for (int tick = 0; tick < 20; ++tick) Tick(run);
    const Survey soon = Look(run, knight);
    CHECK_MSG(!soon.centreInHull && soon.centre.y < 96.0, "3-21: 20 ticks on, the knight stands on top of platform 1558, its centre at " + Px(soon.centre));
    for (int tick = 0; tick < kSettleTicks; ++tick) Tick(run);
    const Survey rest = Look(run, knight);
    CHECK_MSG(!rest.centreInHull && rest.leastGapPx > -kRestOverlapPx,
              "3-21: the knight is nowhere inside a solid " + std::to_string(kSettleTicks) + " ticks on, its centre at " + Px(rest.centre));
}

// The numbers are data (game/data/transit.json `arrival_clearance`), read strictly: the shipped ones are pinned, and a file that leaves one out, gives one
// that cannot work, or is not a number is refused with the key named.
void TheSearchNumbersAreDataReadStrictly() {
    Portals::Rules rules;
    std::string error;
    CHECK_MSG(Portals::LoadArrival(std::string(MAGICPORTALS_PORT_DATA_DIR) + "/transit.json", rules, error), error);
    CHECK_MSG(rules.arrival.searchStepPx == 1.0 && rules.arrival.searchLimitPx == 96.0 && rules.arrival.directions == 32,
              "the shipped search: a step of 1 px, out to 96 px, in 32 directions; got " + std::to_string(rules.arrival.searchStepPx) + ", " +
                  std::to_string(rules.arrival.searchLimitPx) + ", " + std::to_string(rules.arrival.directions));

    const std::filesystem::path directory = std::filesystem::temp_directory_path() / "supersonic-test-mp-arrival-rules";
    std::error_code ec;
    std::filesystem::create_directories(directory, ec);
    const auto write = [&](const char* name, const std::string& text) {
        const std::string path = (directory / name).string();
        std::ofstream file(path, std::ios::binary);
        file << text;
        return path;
    };
    Portals::Rules good;
    CHECK_MSG(Portals::LoadArrival(write("arrival_good.json",
                                         R"({"arrival_clearance": {"search_step_px": 0.5, "search_limit_px": 64, "directions": 16}})"),
                                   good, error),
              error);
    CHECK_MSG(good.arrival.searchStepPx == 0.5 && good.arrival.searchLimitPx == 64.0 && good.arrival.directions == 16,
              "a good file is read as it says");
    const struct {
        const char* text;
        const char* key;
    } bad[] = {
        {R"({})", "arrival_clearance"},
        {R"({"arrival_clearance": {"search_limit_px": 64, "directions": 16}})", "search_step_px"},
        {R"({"arrival_clearance": {"search_step_px": 0, "search_limit_px": 64, "directions": 16}})", "search_step_px"},
        {R"({"arrival_clearance": {"search_step_px": 1, "search_limit_px": 0.5, "directions": 16}})", "search_limit_px"},
        {R"({"arrival_clearance": {"search_step_px": 1, "search_limit_px": "far", "directions": 16}})", "search_limit_px"},
        {R"({"arrival_clearance": {"search_step_px": 1, "search_limit_px": 64, "directions": 3}})", "directions"},
        {R"({"arrival_clearance": {"search_step_px": 1, "search_limit_px": 64, "directions": 16.5}})", "directions"},
    };
    int n = 0;
    for (const auto& file : bad) {
        Portals::Rules untouched;
        const bool refused = !Portals::LoadArrival(write(("arrival_bad_" + std::to_string(n++) + ".json").c_str(), file.text), untouched, error);
        CHECK_MSG(refused && error.find(file.key) != std::string::npos,
                  std::string("a file with ") + file.text + " is refused naming " + file.key + "; error: " + error);
        CHECK_MSG(untouched.arrival.searchLimitPx == 0.0, "a refused file leaves the rules as they were");
    }
}

void runTests() {
    AnArrivalUnderAPlatformIsNotPushedUpIntoIt();
    TheSeamOfTheSlabAndTheBridge();
    The1_20ArrivalThatWalkedThroughThePlankStaysUnderIt();
    AKnightWithTheOriginalsBodyPutDownUnderAPlatformIsNotPushedUpIntoIt();
    AnArrivalClearOfEveryHullIsExactlyWhereThePortalIs();
    The2_27WizardInTheTopBlockIsPutClearOfIt();
    The2_27ShotsThatOpenAPortalInTheTopBlock();
    The4_26PortalInTheLeftBlockPutsHimOutOfIt();
    The2_27GridOverTheTopBlock();
    AnArrivalWithTheCentreOutsideEveryHullIsLeftWhereItIs();
    AnArrivalBesideARollingStoneIsNotPressedIntoTheBlock();
    TheSearchIsBoundedAndDeterministic();
    AKnightPutDownInsideAPlatformIsPutOnItsTop();
    TheSearchNumbersAreDataReadStrictly();
}

} // namespace

MP_SUITE_MAIN("test_mp_arrival") {
    std::error_code ec;
    if (!std::filesystem::is_directory(kLevels, ec) ||
        !std::filesystem::is_regular_file(kData + "/entity_roles.json", ec)) {
        std::printf("test_mp_arrival: SKIPPED - needs the converted levels at %s\n"
                    "  and Enhanced's data at %s.\n"
                    "  Both live outside this repository; configure with\n"
                    "  -DSUPERSONIC_MAGICPORTALS_LEVELS=... and -DSUPERSONIC_MAGICPORTALS_DATA=...\n",
                    kLevels.c_str(), kData.c_str());
        return 77;
    }
    runTests();
    return ::test::summary("test_mp_arrival", 400);
}
