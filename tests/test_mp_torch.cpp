// The torches of chapter 4's dark levels, and the wall of light one drops.
//
// WHY THIS SUITE HAS TO EXIST, and it is not the usual reason. test_mp_start
// counts ROLES, and light_wall.ent is in no role table at all - Roles::RoleOf
// answers empty for it and IsPorted answers true. So the moment `torch` is
// admitted, all ten of these levels read "playing" whether or not the wall ever
// moves. Six of them contain a solid 30 x 126 StaticBody2D across the way, and
// the inventory is structurally incapable of noticing it. Nothing but a test that
// watches the BODY can tell a played level from an unfinishable one here.
//
// What is pinned, therefore:
//
//   the switch  a shot within scale(24) of an unlit torch lights it, and the shot
//               is SPENT - killProjectile - rather than going on to open a portal.
//   the wall    destroy() only FLAGS it. It stands for 1500 ms and is gone after,
//               and its body leaves the registry when it goes.
//   the toggle  shooting the orbiting flame puts the torch back out and REBUILDS
//               the wall. A port that built only the first half would play every
//               level correctly and still be wrong about the mechanism.
//   the one wall  after ANY sequence of lightings and put-outs, early (inside the wall's 1500 ms) or late, the level holds one wall body while
//               the wall is up and none while it is down, on every tick (planning step 287, LIGHTWALL-1: a put-out inside the fade built a second
//               body over the standing one and lost the first, which stayed in the registry for the rest of the run, invisible and solid). The
//               fix is in Game; the two guards behind it (Demolish::Restore, LevelBuilder) and the layer's sweep must stay SILENT here, which is
//               what says it is the fix and not a guard that kept the count right.
//   the fuel    hasProjectileAround takes a fireball as readily as a portal shot,
//               so a fire diamond works these switches too.
//   the light   what the level is drawn with follows the switch: darkest's 0.01 in
//               place of the file's ambient, lighting.json's (0.1, 0.1, 0.25) while
//               the torch is lit, and 0.01 again once it is put out.
//
// Reads the converted levels and Enhanced's data from outside this repository,
// and skips, saying where it looked, when either is absent.

#include "TestHarness.hpp"
#include "MpSuite.hpp"

#include "core/Components.hpp"
#include "core/Log.hpp"
#include "sim/Game.hpp"
#include "sim/Lighting.hpp"
#include "sim/Tiers.hpp"
#include "sim/Units.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <filesystem>
#include <string>
#include <system_error>

using namespace MagicPortals;
using Supersonic::ConvexHullColliderComponent;
using Supersonic::RigidBodyComponent;
using Supersonic::TagComponent;
using Supersonic::TransformComponent;

namespace {

const std::string kLevels = MAGICPORTALS_LEVELS_DIR;
const std::string kData = MAGICPORTALS_DATA_DIR;

// tiers.json's search, which the layer reads a level's lighting through.
Tiers::Rules TheTiers() {
    Tiers::Rules rules;
    std::string error;
    CHECK_MSG(Tiers::LoadRules(std::string(MAGICPORTALS_PORT_DATA_DIR) + "/tiers.json", rules, error), error);
    return rules;
}
constexpr float kStep = 1.0f / 60.0f;

// level25c is one of the six that ship a light wall.
constexpr const char* kWalled = "level25c";
// level21c has torches and no wall at all, which is the other half of the census.
constexpr const char* kWallless = "level21c";

struct Run {
    Game::Data data;
    entt::registry registry;
    Game::Level level;
};

bool Begin(const std::string& levelName, Run& run) {
    std::string error;
    const bool ok = Game::LoadData(kLevels + "/" + levelName + ".tscn", kData,
                                   std::filesystem::temp_directory_path() / "supersonic-test-mp-torch", run.data,
                                   error) &&
                    Game::Start(run.data, run.registry, run.level, error);
    CHECK_MSG(ok, levelName + std::string(": ") + error);
    return ok;
}

void Tick(Run& run) {
    Game::Tick(run.data, run.registry, run.level, 0.0f, kStep);
}

// A shot put where a test needs it. Portals::Shoot aims from the player and is
// gated by two cooldowns; what this suite is about is the POLL, so the flight is
// placed directly rather than aimed.
void PutShotAt(Run& run, const glm::dvec2& atPx) {
    Portals::Flight fired;
    fired.fromPx = atPx;
    fired.toPx = atPx;
    fired.atPx = atPx;
    run.level.portals.flight = fired;
}

bool WallBodyAlive(const Run& run) {
    for (const Demolish::Breakable& breakable : run.level.demolish.breakables) {
        if (breakable.name != run.level.torch.wall.name) continue;
        return breakable.body != entt::null && run.registry.valid(breakable.body);
    }
    return false;
}

// How many bodies the light wall has in the registry, found the way nothing in the sim finds them: by the tag its builder gives its entity and the
// hull it is built of. Not through Built or Demolish, which is exactly what lost the first body of a wall built twice.
std::size_t WallHulls(Run& run) {
    std::size_t hulls = 0;
    for (auto [entity, tag, hull] : run.registry.view<TagComponent, ConvexHullColliderComponent>().each()) {
        (void)entity;
        (void)hull;
        if (tag.tag == run.level.torch.wall.name) ++hulls;
    }
    return hulls;
}

// What the guards behind the fix say when they act: Demolish::Restore's, LevelBuilder's and the layer's sweep. The fix leaves them nothing to say.
// The log is a ring of 2048 entries that drops the oldest (core/Log.cpp): a silence read from one that has dropped entries proves nothing, so each dropped entry
// counts as a line here and the guards' silence is never read off an overflowed log.
std::size_t GuardLines() {
    std::size_t lines = Supersonic::Log::DroppedCount();
    for (const Supersonic::Log::Entry& entry : Supersonic::Log::Snapshot()) {
        if (entry.category != "Magic Portals") continue;
        if (entry.message.find("Demolish::Restore") != std::string::npos || entry.message.find("LevelBuilder:") != std::string::npos ||
            entry.message.find("left behind by the level") != std::string::npos) {
            ++lines;
        }
    }
    return lines;
}

// A torch put out is a shot spent on its signal.
void PutTheTorchOut(Run& run) {
    PutShotAt(run, run.level.torch.signal.atPx);
    Tick(run);
}

// A torch lit is a shot spent on the torch.
void LightTheTorch(Run& run) {
    PutShotAt(run, run.level.torch.lights[0].atPx);
    Tick(run);
}

// The invariant of this step, held on every tick: the wall's body count follows the wall. Up (not gone) it is ONE, and gone it is NONE, so a body
// made twice or never taken away is seen the tick it happens and not at the end. The ticks that break it are counted and the first is described,
// so that a run of thousands of ticks is one check and not thousands.
struct Held {
    int ticks = 0;
    int broken = 0;
    std::string first;
};

void TickAndHold(Run& run, Held& held, const std::string& when) {
    Tick(run);
    ++held.ticks;
    const std::size_t want = run.level.torch.wall.gone ? 0u : 1u;
    const std::size_t have = WallHulls(run);
    if (have == want) return;
    if (held.broken++ == 0) {
        held.first = when + ", tick " + std::to_string(held.ticks) + ": the wall is " + (run.level.torch.wall.gone ? "down" : "up") +
                     " and the registry holds " + std::to_string(have) + " body(ies) of it, not " + std::to_string(want);
    }
}

void CheckHeld(const Held& held, const std::string& what) {
    CHECK_MSG(held.broken == 0, what + ": the count of the wall's bodies broke on " + std::to_string(held.broken) + " of " + std::to_string(held.ticks) +
                                    " ticks, first at " + held.first);
}

void theRulesAndWhatTheLevelsHold() {
    Run run;
    if (!Begin(kWalled, run)) return;

    const Torch::Rules& rules = run.level.torch.rules;
    CHECK(::test::nearly(static_cast<float>(rules.reachPx), 24.0f));
    CHECK(::test::nearly(static_cast<float>(rules.wallFadeMs), 1500.0f));
    CHECK(::test::nearly(static_cast<float>(rules.orbitPx), 18.0f));
    CHECK(::test::nearly(static_cast<float>(rules.spinDegPerSec), 300.0f));
    CHECK_MSG(rules.wallName == "light_wall.ent", "the wall, found by name because it has no role");

    CHECK_EQ(run.level.torch.lights.size(), static_cast<std::size_t>(1));
    CHECK_EQ(run.level.torch.Unlit(), static_cast<std::size_t>(1));
    CHECK_MSG(run.level.torch.wall.present, "level25c ships a light wall");
    CHECK_MSG(!run.level.torch.wall.gone, "which is standing");
    CHECK_MSG(WallBodyAlive(run), "and Demolish holds a body for it, because it is metadata/breakable");

    Run bare;
    if (!Begin(kWallless, bare)) return;
    CHECK_EQ(bare.level.torch.lights.size(), static_cast<std::size_t>(1));
    CHECK_MSG(!bare.level.torch.wall.present, "level21c has a torch and NO wall");
}

// The switch, and that it costs the shot.
void aShotLightsATorchAndIsSpent() {
    Run run;
    if (!Begin(kWalled, run)) return;
    if (run.level.torch.lights.empty()) return;

    const glm::dvec2 torchPx = run.level.torch.lights[0].atPx;

    // Well outside scale(24): nothing happens, which is what says the radius is
    // doing the work rather than the mere presence of a shot.
    PutShotAt(run, torchPx + glm::dvec2(120.0, 0.0));
    Tick(run);
    CHECK_MSG(run.level.torch.lit == 0, "a shot 120 px away lights nothing");

    PutShotAt(run, torchPx + glm::dvec2(8.0, 0.0));
    Tick(run);
    CHECK_MSG(run.level.torch.lit == 1, "and one 8 px away lights it");
    CHECK_MSG(run.level.torch.lights[0].lit, "that torch in particular");
    CHECK_MSG(!run.level.portals.flight.has_value(), "killProjectile: the shot is spent, not flying on");
    CHECK_MSG(run.level.torch.Unlit() == static_cast<std::size_t>(0), "and it was the level's only one");
}

// The 1500 ms, which is load-bearing rather than a flourish: it is the window in
// which the wall can still be FOUND, and so the reason a signal exists at all.
void theWallStandsForASecondAndAHalf() {
    Run run;
    if (!Begin(kWalled, run)) return;
    if (run.level.torch.lights.empty() || !run.level.torch.wall.present) return;

    PutShotAt(run, run.level.torch.lights[0].atPx);
    Tick(run);
    CHECK_MSG(run.level.torch.wall.going, "the wall is flagged");
    CHECK_MSG(!run.level.torch.wall.gone, "and still standing on the frame it was flagged");
    CHECK_MSG(WallBodyAlive(run), "its body is still in the registry");
    CHECK_MSG(run.level.torch.signal.present, "and a signal appeared, because the wall could still be found");

    // 1400 ms in - 84 ticks - it is still there.
    for (int tick = 0; tick < 83; ++tick) Tick(run);
    CHECK_MSG(!run.level.torch.wall.gone, "still standing at 1.4 s");
    CHECK_MSG(WallBodyAlive(run), "and still solid");

    // And past 1500 ms it goes, body and all.
    for (int tick = 0; tick < 12; ++tick) Tick(run);
    CHECK_MSG(run.level.torch.wall.gone, "gone after 1.5 s");
    CHECK_EQ(run.level.torch.wallsGone, 1);
    CHECK_MSG(!WallBodyAlive(run), "and its body left the registry - the level is passable");

    // Demolish was told, rather than having a body destroyed behind its back.
    for (const Demolish::Breakable& breakable : run.level.demolish.breakables) {
        if (breakable.name != run.level.torch.wall.name) continue;
        CHECK_MSG(breakable.broken, "Demolish knows the wall it lost");
        CHECK_MSG(breakable.body == entt::null, "and is not still holding an invalid body");
    }
}

// The signal orbits rather than sitting still, and shooting it undoes everything.
void shootingTheSignalPutsTheWallBack() {
    Run run;
    if (!Begin(kWalled, run)) return;
    if (run.level.torch.lights.empty() || !run.level.torch.wall.present) return;

    const glm::dvec2 torchPx = run.level.torch.lights[0].atPx;
    PutShotAt(run, torchPx);
    Tick(run);
    if (!run.level.torch.signal.present) return;
    // addFireSignalIfNecessary adds it at the torch's own point, and there it
    // stands until its callback first runs, on the next frame.
    CHECK_MSG(run.level.torch.signal.atPx == torchPx, "added on its torch");
    Tick(run);

    // It circles its torch at scale(18) rather than standing on it.
    const double gap = std::sqrt((run.level.torch.signal.atPx.x - torchPx.x) *
                                     (run.level.torch.signal.atPx.x - torchPx.x) +
                                 (run.level.torch.signal.atPx.y - torchPx.y) *
                                     (run.level.torch.signal.atPx.y - torchPx.y));
    CHECK_MSG(std::fabs(gap - run.level.torch.rules.orbitPx) < 1.0,
              "the signal circles at 18 px: " + std::to_string(static_cast<int>(gap)));
    const glm::dvec2 first = run.level.torch.signal.atPx;
    for (int tick = 0; tick < 20; ++tick) Tick(run);
    CHECK_MSG(std::fabs(run.level.torch.signal.atPx.x - first.x) > 1.0 ||
                  std::fabs(run.level.torch.signal.atPx.y - first.y) > 1.0,
              "and it MOVES, which is what makes it a shot worth aiming");

    // Let the wall finish going, so the restore is a real rebuild.
    Supersonic::Log::Clear();
    CHECK_EQ(WallHulls(run), std::size_t{1});
    for (int tick = 0; tick < 100; ++tick) Tick(run);
    CHECK_MSG(run.level.torch.wall.gone, "the wall went");
    CHECK_MSG(!WallBodyAlive(run), "and its body with it");
    CHECK_MSG(WallHulls(run) == 0, "and none of it is left in the registry");

    PutShotAt(run, run.level.torch.signal.atPx);
    Tick(run);
    CHECK_MSG(!run.level.torch.signal.present, "the signal was shot out");
    CHECK_MSG(!run.level.torch.lights[0].lit, "its torch is unlit again");
    CHECK_MSG(run.level.torch.lights[0].switched, "and carries the original's `switch`");
    CHECK_EQ(run.level.torch.putOut, 1);
    CHECK_MSG(!run.level.torch.wall.gone, "the wall is back");
    CHECK_EQ(run.level.torch.wallsBack, 1);
    CHECK_MSG(WallBodyAlive(run), "and it is SOLID again, rebuilt into the registry");
    CHECK_MSG(!run.level.portals.flight.has_value(), "that shot was spent too");
    CHECK_MSG(WallHulls(run) == 1, "as ONE body: " + std::to_string(WallHulls(run)));
    CHECK_MSG(GuardLines() == 0, "the late way back needs none of the guards");
}

// LIGHTWALL-1, the early way back. The torch is lit, and its signal is shot while the wall still stands in its 1500 ms: Torch calls the removal off
// and the wall is put back, but there is nothing to put back - its body never went. Before the fix Game built a second one over it, the first lost
// its only handles and stayed in the registry for the rest of the run (an invisible, solid hull at the wall's place in every level after it). The
// original ends with ONE wall as well: addLightWall adds the new one and the old one deletes itself.
void shootingTheSignalInsideTheFadeLeavesOneWall() {
    Run run;
    if (!Begin(kWalled, run)) return;
    if (run.level.torch.lights.empty() || !run.level.torch.wall.present) return;
    Supersonic::Log::Clear();
    CHECK_EQ(WallHulls(run), std::size_t{1});
    const entt::entity first = run.level.built.entities.at(run.level.torch.wall.name);

    Held held;
    LightTheTorch(run);
    CHECK_MSG(run.level.torch.wall.going && run.level.torch.signal.present, "lit: the wall is flagged and the signal added");
    for (int tick = 0; tick < 10; ++tick) TickAndHold(run, held, "inside the fade");
    CHECK_MSG(run.level.torch.wall.going && !run.level.torch.wall.gone && WallHulls(run) == 1, "ten ticks in, the wall stands and is flagged");

    PutTheTorchOut(run);
    CHECK_MSG(!run.level.torch.signal.present && !run.level.torch.lights[0].lit, "the signal is shot, inside the fade, and the torch is out");
    CHECK_EQ(run.level.torch.wallsBack, 1);
    CHECK_MSG(!run.level.torch.wall.going && !run.level.torch.wall.gone, "the wall is neither flagged nor gone: the removal was called off");
    CHECK_MSG(WallHulls(run) == 1, "and ONE body of it stands, not two: " + std::to_string(WallHulls(run)));
    CHECK_MSG(WallBodyAlive(run), "Demolish holds it");
    const entt::entity now = run.level.built.entities.at(run.level.torch.wall.name);
    CHECK_MSG(run.registry.valid(now), "and so does the level's table, with a body that is alive");
    CHECK_MSG(!run.registry.valid(first), "the first body was taken down, not left behind: nothing holds it any more");

    // Let everything settle: well over the 1500 ms, which would have taken the wall had it not been called off.
    for (int tick = 0; tick < 200; ++tick) TickAndHold(run, held, "settling");
    CHECK_MSG(run.level.torch.wallsGone == 0 && !run.level.torch.wall.gone, "the wall never went, as its torch is out");
    CHECK_EQ(WallHulls(run), std::size_t{1});

    // And taking the wall away again leaves none.
    LightTheTorch(run);
    for (int tick = 0; tick < 100; ++tick) TickAndHold(run, held, "the second lighting");
    CheckHeld(held, "a put-out inside the fade, then a lighting");
    CHECK_MSG(run.level.torch.wall.gone && run.level.torch.wallsGone == 1, "the second lighting takes the wall away");
    CHECK_MSG(WallHulls(run) == 0 && !WallBodyAlive(run), "and none of it is left, not even the first body: " + std::to_string(WallHulls(run)));
    CHECK_MSG(GuardLines() == 0, "and the guards behind the fix had nothing to say, so the fix is what kept the count: " + std::to_string(GuardLines()) + " line(s)");
}

// The same, over every order of early and late put-outs up to four, each ended by a lighting that takes the wall for good: the wall's body count
// follows its state on EVERY tick (TickAndHold) and the guards are never needed. The triple shot - lit, put out inside the fade, lit
// again - is among them, and leaves none after its fade.
void everyOrderOfEarlyAndLatePutOutsLeavesOneWallWhileItIsUpAndNoneWhileItIsDown() {
    constexpr int kEarlyTicks = 12; // 190 ms into a 1500 ms fade
    constexpr int kLateTicks = 110; // past it, at the port's 16 ms tick
    int sequences = 0;
    for (int length = 1; length <= 4; ++length) {
        for (int pattern = 0; pattern < (1 << length); ++pattern) {
            Run run;
            if (!Begin(kWalled, run)) return;
            if (run.level.torch.lights.empty() || !run.level.torch.wall.present) return;
            Supersonic::Log::Clear();
            std::string said;
            Held held;
            for (int one = 0; one < length; ++one) {
                const bool early = ((pattern >> one) & 1) != 0;
                said += early ? "E" : "L";
                LightTheTorch(run);
                const std::string when = "put-outs " + said + " (" + std::to_string(sequences) + "), lighting " + std::to_string(one + 1);
                for (int tick = 0; tick < (early ? kEarlyTicks : kLateTicks); ++tick) TickAndHold(run, held, when);
                CHECK_MSG(run.level.torch.signal.present, when + ": the signal is up to be shot");
                PutTheTorchOut(run);
                CHECK_MSG(!run.level.torch.wall.gone && WallHulls(run) == 1, when + ": put out, the wall is up as ONE body: " + std::to_string(WallHulls(run)));
                for (int tick = 0; tick < 20; ++tick) TickAndHold(run, held, when);
            }
            // The last lighting is left alone: the wall goes, and stays gone.
            LightTheTorch(run);
            for (int tick = 0; tick < 140; ++tick) TickAndHold(run, held, "the last lighting after " + said);
            CheckHeld(held, "put-outs " + said);
            CHECK_MSG(run.level.torch.wall.gone && WallHulls(run) == 0 && !WallBodyAlive(run),
                      "the last lighting after " + said + " takes the wall for good: " + std::to_string(WallHulls(run)) + " body(ies) left");
            CHECK_MSG(GuardLines() == 0, "after " + said + " the guards behind the fix said nothing: " + std::to_string(GuardLines()) + " line(s)");
            ++sequences;
        }
    }
    CHECK_EQ(sequences, 30);
}

// The ambient light the level is drawn with, through the whole toggle, as the
// layer asks for it (Lighting::Ambient over Game::Data's lighting.json). The
// numbers are the script's; that the layer colours its sprites with them is
// test_mp_layer's.
void theAmbientFollowsTheTorch() {
    Run run;
    if (!Begin(kWalled, run)) return;
    // level25c is the census's torch with a wall; without either this test would
    // pass having checked nothing.
    CHECK_MSG(!run.level.torch.lights.empty() && run.level.torch.wall.present, "level25c has a torch and a wall");
    if (run.level.torch.lights.empty() || !run.level.torch.wall.present) return;

    Lighting::Scene look;
    std::string error;
    const bool read = Lighting::Read(run.data.scene, kLevels + "/..", TheTiers(), look, error);
    CHECK_MSG(read, error);
    const auto ambientNow = [&run, &look]() {
        return Lighting::Ambient(run.data.lighting, look.ambient, run.level.darkest, run.level.torch);
    };
    const auto is = [](const glm::dvec3& v, double r, double g, double b) {
        return std::fabs(v.r - r) < 1e-12 && std::fabs(v.g - g) < 1e-12 && std::fabs(v.b - b) < 1e-12;
    };

    CHECK_MSG(run.level.darkest, "level25c sets darkest");
    CHECK_MSG(is(look.ambient, 0.5, 0.5, 0.5), "and its file says 0.5, which is not what it is drawn with");
    CHECK_MSG(is(ambientNow(), 0.01, 0.01, 0.01), "unlit: DARKEST_AMBIENT_LIGHT");

    PutShotAt(run, run.level.torch.lights[0].atPx);
    Tick(run);
    CHECK_MSG(run.level.torch.lights[0].lit, "the torch is lit");
    CHECK_MSG(is(ambientNow(), 0.1, 0.1, 0.25), "lit: (0.1, 0.1, 0.25)");
    for (int tick = 0; tick < 100; ++tick) Tick(run);
    CHECK_MSG(is(ambientNow(), 0.1, 0.1, 0.25), "and it stays lit after the wall has gone");

    PutShotAt(run, run.level.torch.signal.atPx);
    Tick(run);
    CHECK_MSG(!run.level.torch.lights[0].lit && run.level.torch.putOut == 1, "the signal put it out");
    CHECK_MSG(run.level.torch.lit == 1, "while the count of torches ever lit stays at one");
    CHECK_MSG(is(ambientNow(), 0.01, 0.01, 0.01), "out: 0.01 again");
}

// A fireball works a switch as readily as a portal shot: hasProjectileAround is
// called with includeFireballs set, which is the third place the fire diamond's
// machinery turns out to matter.
void aFireballWorksASwitchToo() {
    Run run;
    if (!Begin(kWalled, run)) return;
    if (run.level.torch.lights.empty()) return;

    Turrets::Fireball ball;
    ball.name = "test_fireball";
    ball.atPx = run.level.torch.lights[0].atPx;
    ball.velocityPx = glm::dvec2(0.0);
    ball.killsPlayer = false;
    run.level.turrets.fireballs.push_back(ball);

    Tick(run);
    CHECK_MSG(run.level.torch.lit == 1, "a fireball lights a torch");
    CHECK_MSG(run.level.turrets.fireballs.empty(), "and is spent doing it");
}

// The census, over the ten levels that place one.
void everyTorchLevelFindsThem() {
    const struct Level {
        const char* name;
        bool wall;
    } levels[] = {{"level21c", false}, {"level22c", false}, {"level23c", false}, {"level24c", false},
                  {"level25c", true},  {"level26c", true},  {"level28c", true},  {"level29c", true},
                  {"level30c", true},  {"level31c", true}};

    std::size_t torches = 0;
    int walls = 0;
    for (const Level& one : levels) {
        Run run;
        if (!Begin(one.name, run)) continue;
        CHECK_MSG(run.level.torch.lights.size() == static_cast<std::size_t>(1),
                  std::string(one.name) + " places one torch");
        torches += run.level.torch.lights.size();
        CHECK_MSG(run.level.torch.wall.present == one.wall,
                  std::string(one.name) + (one.wall ? " ships a light wall" : " ships none"));
        if (run.level.torch.wall.present) ++walls;
        // And not one <Light>: the unlit torch, light_off.ent, has none, so the port
        // places no 2D light on these levels (step 49). What a lit torch adds -
        // light_from_projectile.ent's light and the runtime bake - is the lighting
        // design's step G6, not a level file's.
        Lighting::Scene look;
        std::string error;
        CHECK_MSG(Lighting::Read(run.data.scene, kLevels + "/..", TheTiers(), look, error), error);
        const auto lit = std::count_if(look.nodes.begin(), look.nodes.end(),
                                       [](const auto& node) { return node.second.light.has_value(); });
        CHECK_MSG(lit == 0, std::string(one.name) + " places " + std::to_string(lit) + " light(s)");
    }
    CHECK_EQ(torches, static_cast<std::size_t>(10));
    CHECK_EQ(walls, 6);
    std::printf("  %zu torch(es) across 10 levels, and %d light wall(s)\n", torches, walls);
}

// ITS WAY ROUND, which the port had backwards until the visuals plan's 11.2.
// ETHCallback_fire_signal #78-108 put it at originalPos + scale(18) x
// vector2(sin(angle), -cos(angle)) - -cos pushed first, and arguments go last-first
// (00_order 8.0 rule 3) - with `angle` 300 degrees a second from 0, one step taken
// before the first move: straight up from the torch, then to its right a quarter
// turn on, +y being down. Clockwise on the screen, as footage L1 measured on 4-29.
// And where a switch spent a shot, for the burst the layer adds there.
void theSignalGoesClockwiseFromAbove() {
    Run run;
    if (!Begin(kWalled, run)) return;
    if (run.level.torch.lights.empty() || !run.level.torch.wall.present) return;
    const glm::dvec2 torchPx = run.level.torch.lights[0].atPx;
    const Torch::Rules& rules = run.level.torch.rules;

    CHECK_MSG(!run.level.torch.spentAtPx.has_value(), "nothing spent before a shot comes");
    PutShotAt(run, torchPx + glm::dvec2(3.0, -4.0));
    Tick(run);
    CHECK_MSG(run.level.torch.signal.present, "lit, and the signal added");
    CHECK_MSG(run.level.torch.spentAtPx.has_value() && *run.level.torch.spentAtPx == torchPx + glm::dvec2(3.0, -4.0),
              "the spent shot's point recorded on the tick it went");
    if (!run.level.torch.signal.present) return;
    Tick(run);
    CHECK_MSG(!run.level.torch.spentAtPx.has_value(), "and on that tick only");

    // One step: 300 x 1/60 = 5 degrees past the top.
    const double step = rules.spinDegPerSec * static_cast<double>(kStep);
    const double firstRad = step * 3.14159265358979323846 / 180.0;
    const glm::dvec2 want = torchPx + glm::dvec2(std::sin(firstRad), -std::cos(firstRad)) * rules.orbitPx;
    const glm::dvec2 at = run.level.torch.signal.atPx;
    CHECK_MSG(std::fabs(at.x - want.x) < 1e-6 && std::fabs(at.y - want.y) < 1e-6,
              "one step past the top: (" + std::to_string(at.x - torchPx.x) + ", " + std::to_string(at.y - torchPx.y) +
                  ")");
    CHECK_MSG(at.y < torchPx.y - 17.0 && at.x > torchPx.x, "above the torch and just to its right");

    // A quarter turn is 0.3 s, 18 ticks: to the right of the torch; another 18,
    // below it; another, to its left.
    const auto after = [&run](int ticks) {
        for (int tick = 0; tick < ticks; ++tick) Tick(run);
        return run.level.torch.signal.atPx;
    };
    const glm::dvec2 right = after(17);
    // (Within a thousandth: 1/60 s is a float, so a step is 5.0000005 degrees.)
    CHECK_MSG(std::fabs(right.x - (torchPx.x + rules.orbitPx)) < 1e-3 && std::fabs(right.y - torchPx.y) < 1e-3,
              "a quarter turn on: at its right, (" + std::to_string(right.x - torchPx.x) + ", " +
                  std::to_string(right.y - torchPx.y) + ")");
    const glm::dvec2 below = after(18);
    CHECK_MSG(std::fabs(below.x - torchPx.x) < 1e-3 && std::fabs(below.y - (torchPx.y + rules.orbitPx)) < 1e-3,
              "a half: below it - down the screen, so clockwise");
    const glm::dvec2 left = after(18);
    CHECK_MSG(std::fabs(left.x - (torchPx.x - rules.orbitPx)) < 1e-3 && std::fabs(left.y - torchPx.y) < 1e-3,
              "three quarters: at its left");
}

void runTests() {
    theRulesAndWhatTheLevelsHold();
    theSignalGoesClockwiseFromAbove();
    aShotLightsATorchAndIsSpent();
    theWallStandsForASecondAndAHalf();
    shootingTheSignalPutsTheWallBack();
    shootingTheSignalInsideTheFadeLeavesOneWall();
    everyOrderOfEarlyAndLatePutOutsLeavesOneWallWhileItIsUpAndNoneWhileItIsDown();
    aFireballWorksASwitchToo();
    theAmbientFollowsTheTorch();
    everyTorchLevelFindsThem();
}

} // namespace

MP_SUITE_MAIN("test_mp_torch") {
    std::error_code ec;
    if (!std::filesystem::is_directory(kLevels, ec) ||
        !std::filesystem::is_regular_file(kData + "/entity_roles.json", ec)) {
        std::printf("test_mp_torch SKIPPED - needs the converted levels at %s and Enhanced's data at %s\n",
                    kLevels.c_str(), kData.c_str());
        return 77;
    }
    runTests();
    return ::test::summary("test_mp_torch", 50);
}
