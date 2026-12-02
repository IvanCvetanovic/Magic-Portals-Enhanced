#pragma once

// Portals: portal_system.gd's placement and traversal (:69-282), on the transit
// arithmetic in Portal.hpp.
//
// - A tap fires a shot (Shot.hpp) from the player's centre. What the original works out AT THE TAP is the
//   whole of what the shot does (planning step 156, R23): computePortalFinalPos's ray, with its head-height
//   retry, says where the shot is to go (its finalPos: the contact for a wall or a body a portal may not open
//   on, 10 units past the contact for one it may) and whether it is doomed (willDie). The shot flies there as
//   ETHCallback_projectile does (shot.json `flight`, decoded; planning step 149): a jump of 24 units and an
//   advance of 200 x the script's milliseconds / 1000 on its first callback, the advance alone after. It has
//   NO BODY and meets none: a wall, a crate, a platform that moves into its way, none stops it. Where it
//   arrives a doomed shot opens portal_fail and any other opens a portal (insertPortal: no field test of its
//   own), a circle, against a budget. The budget is the level's max_portals or portals.json's default, and
//   never more than a pair. At the cap the oldest portal gives way, or with that switched off the shot fails.
//   A failed shot costs nothing. One shot flies at a time. What a shot in flight does meet are the static
//   callbacks that sample its POSITION once a frame: an anti_projectile_wall's rectangle (it dies there), an
//   anti-portal agent (it dies there and kills the agent, and the agent's ring goes with it: Agent), a fire
//   agent's flame (it is burned, and Game makes a fireball of it: Flame) and a reflector (it is caught by a
//   position sample within its size.x and sent on from the reflector's own point: planning step 157, G9).
// - A level may also ship static portals (portal_static), which pair by index.
// - Whatever comes into a portal goes out of its partner, as the original sends
//   it (transit.json, decoded): at the partner itself, its velocity turned back,
//   a body's whole and the player's in y only (Portal::ExitVelocity), and in a zero-gravity level the
//   player's zero (Teleport: invertLinearVelocity's no_gravity branch). A capsule
//   traveller whose centre would be inside a block comes out at the nearest
//   place clear of every static solid instead (Rules::arrival, step 288). Placed
//   ends are then spent; static ends stay. For a while after each traversal,
//   entries are ignored.
// - Only the player travels, and bodies whose entity says `teleportable` 1. The
//   inline crate says 0. And a fireball, which has no body here (Turrets.hpp): it
//   goes through a placed pair once, turned back, and the pair stays
//   (CarryFireball).
// - A PLACED PAIR IS ASKED EVERY TICK, as PortalManager::doTeleporting asks it
//   (planning step 215): the one traveller inside each end goes to the other
//   end, whether it came in this tick or was there before its partner opened, and
//   two travellers, one in each end, change places. The pair is then spent.
//   A static end and the one placement that pairs with it are still entries, per
//   portal and per body, like an Area2D's body_entered: a traveller put down inside
//   its exit does not go back until it has left.
// - Nothing goes through a placed pair while a moving platform or a lift is at
//   any placed portal (Rules::gate, planning step 136): the carry is held, and
//   offered again every tick until the platform has gone or the traveller has.

#include "sim/LevelBuilder.hpp"
#include "sim/Motion.hpp"
#include "sim/Mover.hpp"
#include "sim/Portal.hpp"
#include "sim/Roles.hpp"
#include "sim/ScriptClock.hpp"
#include "sim/Shot.hpp"
#include "sim/Trigger.hpp"
#include "sim/Tscn.hpp"

#include <optional>
#include <string>
#include <vector>

#include <entt/entt.hpp>
#include <glm/glm.hpp>

namespace MagicPortals::Portals {

// The hard cap on placed portals (portal_system.gd:22-24). A level may allow
// fewer, never more. The owner confirmed it, as for portals.json's default of 2.
inline constexpr int kPairSize = 2;

// portals.json's "placement", "consumption" and "transit" objects, read strictly.
// Their markers differ within a block, so each field says which it has.
struct Rules {
    int defaultMaxPortals = 0; // owner-confirmed, despite its block's _guess

    // TWO RADII, because the original has two and they are unrelated. The port
    // carried one - the Godot project's collision_radius_px, a guess of 16 - and used
    // it for both, which made every no-portal field a quarter of its size.
    // Both of these are decoded, from the port's own placement.json.
    //
    // A placed portal's own circle: g_portalCollisionRadius, 14.
    double entryRadiusPx = 0.0;
    // And the circle an antiportal refuses a tap in, TIMES the node's own scale:
    // half of white_ring.png's 128 px frame, because the original's test is
    // GetSize().x * 0.5 on the field entity itself. placement.json says why.
    double antiportalRadiusPx = 0.0;
    // The entity AntiPortalManager collects (either spelling) and the Scale it
    // gives each one it collects (placement.json `antiportal.manager`, decoded):
    // the ring is drawn at white_ring.png's 128 units x this x the node's own
    // scale, 64 x scale, and the original refuses a tap in half of that. What the
    // port plays is still antiportalRadiusPx; only the picture reads these.
    std::string antiportalEntity;
    double antiportalManagerScale = 0.0;

    // How long a tap is refused for, in milliseconds, both decoded. The Godot project
    // carries 0.0 s and 0.25 s and says of them "the names are real; the numbers
    // are invented".
    //
    // firstMs is from the START OF THE LEVEL and gates the tap path entirely;
    // nextMs is from the last ACCEPTED tap. placement.json says why the second
    // is spent even by a shot that goes on to fail.
    double firstPortalMinMs = 0.0;
    double nextPortalMinMs = 0.0;
    // How far a touch may stray from where it went down and still fire when it comes
    // up: hasPortalRequestInput's scale(18), in units of the 256-unit view
    // (placement.json `release`, decoded). TrackTouch below says when.
    double releaseMaxMoveUnits = 0.0;

    bool consumeOnTraverse = false;    // owner-confirmed
    bool staticPortalsPersist = false; // owner-confirmed 11 September: they stay
    bool recycleOldestAtCap = false;   // _guess
    Portal::Transit transit;           // _guess, every field

    // AND WHAT ETHCallback_portal DOES TO A PORTAL ONCE IT IS THERE, both decoded
    // (placement.json `portal`, the visuals plan's 7.4).
    //
    // It perishes: 20,000 ms of the level's own clock after it opened, unless the
    // entity says dontPerish, which nothing in the game ever says. That is the
    // owner's standing ruling R14, taken as the original plays it. Zero is off,
    // stated rather than implied, so a suite that wants a portal to stay can say so.
    double perishMs = 0.0;
    // And it HOVERS: linearMotion(thisEntity, vertical, 0, 0) every frame, with
    // portal.ent's own speed 1 and stride 2, so it rides 2 units up and down on a
    // 6.28 s cosine from where the shot opened it. One point, not two: the call
    // ends in SetPosition, which is the point a traveller enters by.
    Motion::Row bob;
    // linearMotion's shared arithmetic (motions.json), which Game::LoadData hands
    // over: the frame cap its step is taken over and the turn it wraps at.
    Motion::Rules motion;

    // WHAT THE ORIGINAL WORKS OUT AT THE TAP (placement.json final_pos, decoded):
    // computePortalFinalPos's ray and its head-height retry, which decide where a
    // shot goes (its finalPos), whether it is doomed, the mark a tap leaves - red_cross
    // or portal_mark - and red_waves (A). Shoot runs it once, and the shot flies by it
    // (planning step 156, R23; until then it decided the pictures alone, R15).
    struct FinalPosRules {
        double rayStartUnits = 0.0;          // the ray starts this far out along the aim
        std::vector<std::string> rayIgnores; // the entity names it passes through, exactly as spelled
        double pushUnits = 0.0;              // jumpForth: past a body it may open on, short of one it may not
        glm::dvec2 retryFromUnits{0.0};      // the retry's origin, from the caster's
        double retryBackUnits = 0.0;         // and how far back off its aim it starts
        // The method's fire-diamond branch (#21-64), which casts no ray: the shot is aimed at
        // origin + (destPos - origin) x g_scale.scale(64), a point so far out that it never arrives.
        double fireDiamondReach = 0.0;
    };
    FinalPosRules finalPos;
    // The entity whose presence turns a budget-0 tap into red_waves and a shake
    // (placement.json no_budget, blockPortalEffects' cached SeekEntity).
    std::string noPortalSignEntity;

    // WHAT KILLS AN ANTI-PORTAL AGENT, AND WHICH RING GOES WITH IT (placement.json
    // anti_portal_agent, decoded; the remaster record's step 126). A shot still in
    // flight within killShare x the agent's size dies with it, and the agent then
    // deletes the first ring spelled exactly ringEntity whose field holds it: in
    // its own bucket, then in each of seekNeighbours' in turn.
    struct AgentRules {
        double sizeUnits = 0.0;  // GetSize().x: anti_portal_agent.png's 32, times the node's scale
        double killShare = 0.0;  // 0.7
        std::string ringEntity;  // "antiportal", the one spelling the search compares
        double bucketUnits = 0.0; // GetBucket's floor(pos / 256)
        std::vector<glm::dvec2> seekNeighbours;
    };
    AgentRules agent;

    // WHAT HOLDS A PLACED PAIR SHUT (transit.json `platform_gate`, decoded; planning
    // step 136): teleportToOther #36-42 teleports nothing while
    // hasMovingPlatformInAnyPortal - an entity isMovingPlatform names within
    // radiusShare x entryRadiusPx of any placed portal, by EntityGrabber's box test.
    struct GateRules {
        std::vector<std::string> entities; // isMovingPlatform's names, exactly as it compares them
        double radiusShare = 0.0;          // of portalCollisionRadius: 0.4, so 5.6 units
    };
    GateRules gate;

    // WHERE A TRAVELLER IS PUT DOWN WHO WOULD ARRIVE INSIDE A BLOCK (transit.json `arrival_clearance`; planning step 288, ARRIVE-1). A portal can open inside a
    // platform, a block or a bridge, and the traveller is put exactly at it, as the original puts him. The engine's contact then has no way out of a hull for a
    // capsule whose axis crosses its surface (CollisionHull.cpp:476, :481: the world's UP), and a second solid pushing back holds him there for good (2-27's top
    // block under the ceiling, 4-26's block against the wall). A capsule traveller whose centre would be inside a hull is put at the nearest place his whole capsule
    // is clear of every solid: a search over rings `searchStepPx` apart out to `searchLimitPx`, each ring tried in `directions` directions in a fixed order
    // (Portals.cpp, PutClearOfBlock). A limit of zero is the search switched off, as a hand-built Rules has it: he is put at the exit itself.
    struct ArrivalRules {
        double searchStepPx = 0.0;
        double searchLimitPx = 0.0;
        int directions = 0;
    };
    ArrivalRules arrival;
};

// Enhanced's portals.json: its placement, consumption and transit objects.
// Its collision_radius_px is read and checked so a malformed file is still
// refused, but nothing plays by it - LoadPlacement replaces it.
bool LoadRules(const std::string& path, Rules& out, std::string& error);

// transit.json's `platform_gate`, read strictly: at least one name, a share above 0.
bool LoadGate(const std::string& path, Rules& out, std::string& error);

// transit.json's `arrival_clearance`, read strictly: a step above zero, a limit of at least a step, and a whole number of directions, four or more.
bool LoadArrival(const std::string& path, Rules& out, std::string& error);

// The port's own placement.json, over the top: the two decoded radii, and the
// antiportal manager's entity and Scale. All must be there, the numbers above
// zero. A missing one is an error rather than a default, because a default
// here would be a guess written into code - which is the mistake this file
// exists to undo.
bool LoadPlacement(const std::string& path, Rules& out, std::string& error);

// An antiportal. A tap within collision_radius_px times its `scale` is refused
// (portal_system.gd:136-146). It stands where the level places it: no antiportal callback
// calls linearMotion (ETHCallback_antiportal, bytes 335020..335206), and no placed ring has
// patrolled since the anti_portal_agents stopped being zones (Agent, below).
//
// A zone an agent's death deleted is `gone`, and refuses nothing: the original's
// isPointInAntiPortalField returns false for an entity that is not IsAlive.
struct NoPortalZone {
    glm::dvec2 centrePx{0.0}; // where the level places it
    double scale = 1.0;
    std::string name;         // last, so {centre, scale} still makes a zone
    // An EXPLICIT radius, for a zone that is not an antiportal the level placed.
    // Zero means the old arithmetic - antiportalRadiusPx times this node's own
    // scale - which is every antiportal in the game. Nothing the port builds sets
    // it now: the gravity wells' zones, which did, are gone (00_order R2, the
    // remaster doc's step 125), since the original's well refuses no portal.
    double radiusPx = 0.0;
    // The node's entity name as the level spells it, antiportal or antiportal.ent:
    // an agent's death deletes only the bare spelling (Rules::AgentRules).
    std::string entity;
    bool gone = false; // deleted by an agent's death: it refuses nothing, and is drawn no more

    glm::dvec2 CentreNowPx() const { return centrePx; }
};

// AN ANTI-PORTAL AGENT: the red orb that holds a ring open (placement.json
// anti_portal_agent; ETHCallback_anti_portal_agent, bytes 336011..337087). It
// refuses no portal and has no body. A portal shot that comes within
// killShare x its size while still in flight dies there, and so does the agent,
// and the agent takes one ring with it (State::Tick). One with a speed and a
// stride patrols as a zone once did (Mover::Oscillation, linearMotion as the callback calls it:
// the full stride either side of where the level places it, at `speed` radians a second, planning
// step 154): two in level10 and one in level13b, each inside its own ring's field all the way.
//
// WHEN IT MOVES. ETHCallback_anti_portal_agent tests the shot first and calls linearMotion last
// (#200-250), so a shot meets the agent where its LAST frame wrote it: State::Tick advances an agent
// after the shots it flew that tick, and `centreBeforePx` is where it stood before that advance, which
// the spawn pass of a tap's own frame reads (that frame's static callback ran before this tick's).
struct Agent {
    std::string name;
    glm::dvec2 centrePx{0.0}; // where the level places it
    double scale = 1.0;       // its node's `scale`: none of the 21 carries one
    bool moving = false;
    Mover::Oscillation motion; // when it patrols
    bool gone = false;         // a shot killed it
    glm::dvec2 centreBeforePx{0.0}; // Advance's own: what BeforeLastMovePx reads once it has made one

    glm::dvec2 CentreNowPx() const { return moving ? motion.AtPx() : centrePx; }
    // Where it stood before its last advance: the placed point until it has made one.
    glm::dvec2 BeforeLastMovePx() const { return moving && motion.Started() ? centreBeforePx : CentreNowPx(); }
    // One call of the agent's linearMotion over `frameMs` of the script's clock.
    void Advance(const Motion::Rules& rules, double frameMs) {
        centreBeforePx = CentreNowPx();
        motion.Advance(rules, frameMs);
    }
};

// An agent a shot killed this tick, for the frame to draw and play: the
// explosion, the shake and the sound are the layer's.
struct AgentKill {
    std::string agent;
    glm::dvec2 atPx{0.0};   // the agent's point: pos, where the explosion is added
    glm::dvec2 shotPx{0.0}; // where the shot first came within reach of it
    std::string ring;       // the zone deleted with it, or empty when none held it
};

// A FIRE AGENT'S FLAME, as a portal shot meets it (fire.json `fire`, planning step
// 134). ETHCallback_fire_agent (bytes 350254..351485) tests every entity round it
// against squaredDistance < size.x ^ 2, centre to centre, and one named
// projectile.ent (#158-177) goes to burnProjectile (#253-265; bytes
// 351485..351788): killProjectile, a bare DeleteEntity, then addFireball at the
// shot's point along its `direction`. The agent is static and its callback runs
// after the shot's, which deletes itself on the frame it reaches the end of its
// way, so only a shot still in flight is burned - the anti-portal agent's rule
// above. Set by Game::Start from Fire's agents, and moved by Game::AfterStep each
// tick to where its agent stands BEFORE that tick's follow: a fire agent on a
// handle (step 139) burns, burnProjectile included, before its doFollow (#280).
struct Flame {
    std::string name;
    glm::dvec2 centrePx{0.0};
    double reachPx = 0.0; // fire.json reach_px: GetSize().x
};

// A shot a flame burned this tick: Game makes its fireball, and the frame draws
// burnProjectile's burn_projectile.ent where it was.
struct Burn {
    std::string flame;
    glm::dvec2 atPx{0.0};    // where it first came within reach: projectilePos
    glm::dvec2 heading{0.0}; // its leg's direction, unit length: the shot's 'direction'
};

// A body the platform gate looks for: a moving platform or a lift a level places,
// as EntityGrabber sees it - its collision box, centred on the entity's own point
// (GetPositionXY, which is the port's transform), unturned and unscaled.
struct GateBody {
    std::string name;
    entt::entity entity = entt::null;
    glm::dvec2 halfPx{0.0}; // half its collision box: 32 x 16 for a moving platform, 31 x 16 for a lift
};

struct Placed {
    // WHAT NAMES IT, for as long as anything remembers it - the simulation's own
    // list, the layer's drawing of it, and a traversal's record. It is NOT the
    // count of portals used: see State::nextPortalId.
    int id = 0;
    // WHERE IT STANDS THIS TICK, which is where the shot opened it plus its hover
    // (rules.bob). Everything plays by this one point, the circle below included,
    // because the original's linearMotion moves the portal entity itself and
    // PortalManager::doTeleporting reads that same position.
    glm::dvec2 atPx{0.0};
    glm::dvec2 basePx{0.0}; // linearMotion's originalPos: where the shot opened it
    Motion::Linear bob;     // its hover, as the last tick left it
    // ETHCallback_portal's elapsedTime, in milliseconds of the level's clock: the
    // FIRST tick writes 0 rather than adding, as #22-53 do, and the portal is
    // killed once this is past rules.perishMs.
    double ageMs = 0.0;
    bool aged = false;
    Trigger::Circle trigger;
    std::vector<entt::entity> inside; // the travellers overlapping it as of the last tick
    // Whether a pair ever carried anything through it: the original's
    // hasTeleportedSomething, which PortalManager::teleportToOther (bytes
    // 144944..145873) sets on both ends of a placed pair. Only KillAll reads it.
    bool teleported = false;
};

// A pre-placed portal (portal_system.gd:79-87, 206-227). `destiny` is the index
// it sends a traveller to. When no static portal has that index the traveller
// goes to a placed portal instead: level1 ships one static portal and grants one
// placement, and the placement is its partner (docs/original-gameplay.md 2.3).
//
// That partnership runs both ways, which the port missed until the game was
// played: entering the lone placement sends the traveller to the first static
// portal, as PortalManager::teleportToFirstStaticPortal does on a level whose
// maxPortals is 1 (Portals.cpp, where Tick pairs an end with its exit).
struct Static {
    std::string name;
    int index = 0;
    int destiny = 0;
    bool hasDestiny = false;
    std::string colour;   // "red" or "blue", as the level says; for drawing
    glm::dvec2 atPx{0.0}; // the node's position: where a traveller comes out
    Trigger::Box trigger; // its trigger_size box: where one goes in
    bool live = true;     // false once spent, when static portals do not persist
    std::vector<entt::entity> inside;
};

// A projectile blocker: anti_projectile_wall.ent, an invisible box a portal shot
// dies in (ETHCallback_anti_projectile_wall). Its box is its trigger_size, as
// the Godot project's ProjectileBlocker reads it. The player walks through it.
struct Blocker {
    std::string name;
    Trigger::Box box;
};

// A reflector: reflect_agent, a marker with no body (static=1, shape 0) that catches a portal shot by
// its POSITION, once a frame, within shot.json's size_units x `scale` of its point
// (ETHCallback_reflect_agent #55-84: size.x = GetSize().x, the sprite's 32 x the entity's scale), and
// sends it on from its own point (planning step 157, G9). `plane` is the placement's `plane` string
// (computeReflectVector); a placement with none (2-27's, the handle's) snaps the mirror to the side the
// shot came from. A shot comes off one reflector at most: the shot a reflector adds has reflect 0.
struct Reflector {
    std::string name;
    glm::dvec2 centrePx{0.0};
    Shot::Plane plane = Shot::Plane::Snap;
    double scale = 1.0; // the placement's own scale, which multiplies size.x
};

// A traversal this tick: the three points the original's teleport has in hand
// when it calls vanishEffect and appearEffect (Portal.angelscript), and nothing
// else.
//
// PortalManager::teleportToOther (bytes 144944..145873) calls vanishEffect(#61)
// with the traveller's position BEFORE #69 moves it and with the portal it went
// in by, and appearEffect(#71-75) with the portal it comes out of;
// teleportToFirstStaticPortal (#44, #58) and ETHCallback_portal_static (#144,
// #165) call the same pair. So one record covers every route a traveller takes,
// which is what the port's one Tick loop already is.
//
// Cleared and refilled by every Tick, as Fire::State::blastsPx and
// Turrets::State::spentPx are. Nothing in the simulation reads it: the layer
// reads it on the tick that fills it (latchSimEffects) and adds the teleport's
// three effects on the next frame (effects.json's suck_effect, sparkles and
// appear_effect rows).
struct Traversal {
    // vanishEffect's objectPos: where the traveller stood, its own point. The
    // port's is its body's centre, which for the PLAYER is 18.1 units over its
    // feet (player.json's capsule, the original's since step 153), the original's
    // character point: R25's player half (00_order 8.15) is gone, so his sparkles
    // and the direction the suck effect is placed along start from the original's
    // own point.
    glm::dvec2 travellerPx{0.0};
    glm::dvec2 entryPx{0.0}; // vanishEffect's portalPos: the end it went in by
    glm::dvec2 exitPx{0.0};  // appearEffect's argument: the end it came out of
};

// WHAT computePortalFinalPos ANSWERS: the global (bytes 355236..356384) and
// PortalManager's method with its head-height retry over it (141090..142200),
// run on the port's own bodies and fields (placement.json final_pos). What it
// gives is PortalPosition's pos and closestEntity, *hasFailed - the shot's
// willDie, so red_cross or portal_mark - and whether it added red_waves (A).
// Shoot calls it at the tap and the shot FLIES BY IT (planning step 156, R23): its pos
// is the shot's destiny and its willDie is what the shot does where it arrives.
struct FinalPos {
    glm::dvec2 atPx{0.0};              // PortalPosition.pos: where the shot is to go, its finalPos
    bool willDie = false;              // *hasFailed
    bool redWaves = false;             // the ray met nothing and the aim is in a field: red_waves (A) there
    bool preferred = false;            // *preferedTeleportEntity was set: it ended on a body a portal may open on
    entt::entity closest = entt::null; // PortalPosition.closestEntity: what the ray met first
    bool retried = false;              // the method's head-height retry ran
};

// A portal shot on its way.
struct Flight {
    // casterPos: where THIS LEG was added - the player's centre when it was fired, a reflector's point for the
    // leg that reflector adds. The original stores it (addProjectile #82-92) and a reflector reads it (#148-161).
    glm::dvec2 fromPx{0.0};
    glm::dvec2 toPx{0.0};   // its destiny: where the tap-time ray ended (said.atPx), which a reflector's turn replaces
    glm::dvec2 atPx{0.0};   // where it is now
    // What the ray said of this leg: whether the shot is doomed (arrival opens portal_fail and not a portal), what it
    // met, and the rest of the record the pictures read. A hand-built flight has none: it opens a portal where it ends.
    FinalPos said;
    int reflections = 0;    // how many reflectors it has come off (shot.json max_reflections: 1, reflect 0 after)
    // Whether this leg has had its first callback - ETHCallback_projectile's first
    // frame, which stores initialPos, jumps the shot 24 units and flashes
    // projectile_shoot - since it was fired or last turned. A leg that has not jumps
    // when Tick next runs its callback; one a test builds mid-way sets it.
    bool launched = false;
    // Set by Shoot, and cleared by the first Tick: a shot the tap's `loop` added has had no callback
    // yet, and the static callbacks of that frame (an agent, a flame) see it where it was spawned.
    // Tick runs that look first, then the shot's own first callback, which is the next frame's -
    // the Tick that follows the tap in the layer's order. A leg a reflector turns is not fresh:
    // the Tick that turned it is over, and its first callback is the next Tick's.
    bool fresh = false;
};

// WHY A TAP DID WHAT IT DID - the refused-tap record (00_order 8.13's 10.1 row).
// Written by every Shoot call, whatever it decides, and read by the layer the
// moment the call returns. The reasons are the original's, in its own order:
// PortalManager::update returns before either tap path while the level is
// younger than first_ms (TooEarly); a budget of 0 goes to blockPortalEffects
// (NoBudget: red_waves (B) where the sign is, with no 400 ms gate); managePortalInsertion
// then holds a tap off for next_ms, drawing nothing and moving no clock (Cooldown),
// and for one that passes RESTARTS the 400 ms clock (#75-78) before it asks whether a
// projectile.ent still exists: the hourglass if one does (InFlight), a shot if none (Fired).
// So only the hourglass tap moves the clock besides a shot (planning step 156, R23: the
// decode; the program's spec said every refusal, and the cooldown and budget-0 taps do not).
//
// field_clear_ray, 8.13's third reason, is not a refusal in either game: the
// shot fires, and computePortalFinalPos adds red_waves (A) for it - and for a
// reflected shot too. So it rides on the FinalPos a fired tap (and a
// reflection) is given, not on this.
enum class TapReason { Fired, NoShooter, TooEarly, NoBudget, Cooldown, InFlight };
struct Tap {
    glm::dvec2 atPx{0.0};
    TapReason reason = TapReason::Fired;
    // What the ray said of a tap that fired: the shot's destiny and whether it is doomed, which
    // the layer's mark and red_waves (A) read, and the shot flies by. Unset for a refused tap.
    FinalPos said;
};

// THE TOUCH A SHOT IS FIRED BY (placement.json `release`, decoded). The original
// fires on the frame a touch comes UP, never on the one it goes down, and only when
// it has not strayed more than scale(18) from where it went down: TouchInputManager
// keeps, per touch, where it went down (hitPos), where it was last held (lastTouchPos)
// and the farthest it has been from hitPos (maxMoveLength), and
// hasPortalRequestInput asks for GSKS_RELEASE with that farthest at most scale(18).
// The shot is aimed at the last point the touch was HELD at (getReleasePos), mapped
// through the camera of the release frame - not at where it came up.
//
// One of these follows the layer's one pointer, tick by tick, whatever it is: a real
// press or a tap a capture scheduled.
struct TouchTrack {
    bool down = false;
    glm::dvec2 hitView{0.0};   // hitPos: where it went down, in units of the view
    glm::dvec2 lastView{0.0};  // lastTouchPos: where it was on the last tick it was held
    glm::dvec2 lastPx{0.0};    // the same point in the viewport's pixels, which the shot maps
    double maxMoveUnits = 0.0; // maxMoveLength: the farthest it has been from hitView
};
// What a tick's touch did to it: whether this is the tick it came up on, with the
// last point it was held at and how far it strayed.
struct TouchRelease {
    bool released = false;
    glm::dvec2 atView{0.0};
    glm::dvec2 atPx{0.0};
    double maxMoveUnits = 0.0;
};
// One tick of TouchInputManager::update for the one pointer, given the tick's
// edges and where it is. A touch that goes down (re)starts the record; one held
// moves its last point and may stretch its move; the tick it comes up returns its
// record and ends it. A press and a release on the same tick are a touch that went
// down and up there. Off the game (`over` false), or up with no release this record
// saw, the touch is forgotten and fires nothing.
TouchRelease TrackTouch(TouchTrack& track, bool pressed, bool held, bool released, bool over,
                        const glm::dvec2& atView, const glm::dvec2& atPx);
// hasPortalRequestInput: this tick's touch came up, and strayed no more than the
// rules allow. What it then does - the gates, the controls, the shot - is the
// caller's and Shoot's.
bool RequestsPortal(const Rules& rules, const TouchRelease& release);

// What a tick's shot did, for the frame to draw: cleared and refilled by every
// Tick, as `transits` is, and read by nothing in the simulation.
//
// A leg's first tick: ETHCallback_projectile's first frame, projectile_shoot.
struct Launch {
    glm::dvec2 fromPx{0.0};   // where the leg starts: the shooter's centre, or where it was turned
    glm::dvec2 towardPx{0.0}; // where it is going
};
// A turn off a reflector: ETHCallback_reflect_agent, which runs
// computePortalFinalPos for the new leg as a reflected shot (so a wall does not
// doom it), marks its end and flashes where the old one was.
struct Reflection {
    glm::dvec2 atPx{0.0};    // where the old shot was when it was caught: the flash (#245-260)
    glm::dvec2 toPx{0.0};    // the new destination, before the original would clip it (newDest, #182-196)
    glm::dvec2 agentPx{0.0}; // the reflector's point: where the new shot is spawned and its first callback jumps from
    FinalPos said;
};
// How a shot ended without a portal, and where.
enum class FailKind {
    Body,    // it arrived doomed by a body the tap-time ray met first (ETHCallback_projectile's willDie arm)
    Blocker, // an anti_projectile_wall's rectangle held its position (ETHCallback_anti_projectile_wall)
    Refused, // it arrived doomed with the ray having met nothing: the aim was in a no-portal field (red_waves (A))
};
struct Failure {
    glm::dvec2 atPx{0.0}; // where the failure is drawn: the destiny, or the position a blocker found the shot at
    FailKind kind = FailKind::Body;
    // A doomed arrival asks isPointInAntiPortalField of the shot's POSITION after its last advance, which is up to one
    // advance past the destiny (ETHCallback_projectile #201-211), not of the destiny itself (planning step 156, G4-8).
    bool inField = false;
};

struct State {
    Rules rules;
    Shot::Rules shot;
    int budget = 0;
    entt::entity shooter = entt::null; // the player: where a shot leaves from, and what the tap-time ray passes through
    std::vector<NoPortalZone> zones;
    std::vector<Agent> agents;
    std::vector<Flame> flames; // the fire agents, set by Game::Start
    std::vector<Blocker> blockers;
    std::vector<Reflector> reflectors;
    std::vector<entt::entity> travellers; // the player, and every teleportable body
    std::vector<GateBody> gateBodies;     // the moving platforms and lifts (Rules::gate), set by Find
    std::vector<Static> statics;          // in the level's order
    std::vector<Placed> placed;           // oldest first
    int portalsUsed = 0;                  // every portal placed: what the golden score counts
    // Every entry the platform gate held: one per traveller (a fireball included)
    // per tick it was held. For the traces and the suites; nothing plays by it.
    int transitsHeld = 0;
    // AND WHAT NAMES ONE, which is a different thing and has to be. The original
    // keeps an array of ETHEntity HANDLES, and a handle is never handed out
    // twice; the count above is the score's, and killAll(true) gives it back for
    // every portal that carried nothing (PortalManager::killAll #47-72, which
    // calls decrementPortalCounter and pops nothing off the array).
    //
    // Naming a portal by the refundable count let the clear-portals button hand a
    // new portal the id of one whose entity was still fading out its 400 ms, so
    // the new portal wore the dying one's colour and burst with it. This counter
    // is never given back, so an id is a portal's for the level's life.
    int nextPortalId = 0;
    int traversals = 0;
    std::vector<Traversal> transits; // what went through this tick, for the frame to draw
    float lockoutS = 0.0f;
    std::optional<Flight> flight;
    int shotsFired = 0;
    // A shot an agent killed is not one of these: the original's projectile is
    // deleted by the agent's callback, so its own never fails it (no portal_fail,
    // no failed sound). agentsKilled counts those.
    int shotsFailed = 0;
    int agentsKilled = 0;
    // Nor is a shot a flame burned: killProjectile plays nothing and fails nothing.
    int shotsBurned = 0;
    int reflections = 0;     // every time a shot came off a reflector
    std::string lastFailure; // what stopped the last failed shot

    // THE TWO COOLDOWN CLOCKS, counting UP in milliseconds as the original's two
    // Timers do - gameTimer and lastPortalTimer - so the comparisons here read
    // as its own do rather than inverted into countdowns.
    //
    // sinceStartMs is the level's age; sinceTapMs the time since the last tap
    // this took. BOTH START AT ZERO, as the original's do: Timer's constructor
    // calls its own reset, and a PortalManager - with both of its Timers - is
    // built per level.
    //
    // So the first tap of a level is held off by the LARGER of the two, which is
    // nextPortalMinMs at 400 rather than firstPortalMinMs at 300. That is the
    // original's behaviour and not an accident of this port: its lastPortalTimer
    // is at zero too when a level begins.
    double sinceStartMs = 0.0;
    double sinceTapMs = 0.0;

    // THE ZERO-GRAVITY RECOIL (PortalManager::applyImpulse), set by Game::Start
    // from the level's own `no_gravity`. Named after the original's own member,
    // PortalManager.m_noGravity, which gates the call in exactly this place: a
    // tap that is TAKEN shoves the shooter away from where it aimed, whether or
    // not the shot goes on to open a portal. Zerog.hpp holds the decode.
    bool noGravity = false;
    double recoilMps = 0.0;

    // THE RECORDS THE PICTURES READ (the visuals plan's 10.1), none of which the
    // simulation reads. The bodies the tap-time ray passes through by name
    // (Find, from rules.finalPos.rayIgnores - the ray itself IS read by the simulation
    // since planning step 156); whether the level places the no-portal sign (Find,
    // rules.noPortalSignEntity); what the last Shoot call did with its tap; and what
    // this tick's shot did (Tick).
    std::vector<entt::entity> rayIgnored;
    bool noPortalSign = false;
    Tap lastTap;
    std::vector<Launch> launches;
    std::vector<Reflection> reflected;
    std::vector<Failure> failures;
    std::vector<AgentKill> agentKills; // this tick's alone, as failures are
    std::vector<Burn> burns;           // this tick's alone: the shot a flame burned

    // A tap at a point in the level, through managePortalInsertion's own order of tests (planning
    // step 156). False when no shot goes; either way it writes lastTap, and the one thing it moves
    // besides on a refusal is the 400 ms clock, restarted by the tap that gets as far as the hourglass.
    //   - update's first gate (TooEarly), then a budget of 0 (NoBudget, which has no clock);
    //   - the 400 ms since the last tap taken (Cooldown: silent, and the clock is not restarted);
    //   - the clock restarts (#75-78), before anything is known of the shot;
    //   - a shot still flying: the hourglass (InFlight);
    //   - otherwise the tap-time ray (Predict, or the fire-diamond branch when `fireDiamondWillDie` is
    //     set: the leftover byte the caller reads off the tap's x) says where the shot goes and whether
    //     it is doomed, and the shot is fired at that point, which is also what the zero-gravity recoil
    //     aims at (#158-166).
    //
    // `velocityRatio` is how many times the original's own Box2D velocity the shooter's is carried at
    // (ScriptClock::SimRatio, which the layer passes; Player.hpp says why): the recoil is a velocity
    // the original adds to its own, so the shooter is given that many times over. 1 is a body
    // carried in the original's own units, which is what a suite that calls this bare means.
    bool Shoot(entt::registry& registry, const glm::dvec2& atPx, double velocityRatio = 1.0,
               std::optional<bool> fireDiamondWillDie = std::nullopt);

    // Whether a point is inside a zone the port plays - the test TryPlace
    // refuses by, exactly: an antiportal's radius times its scale, or a zone's
    // own radius, and never a zone that is gone. It stands in for
    // isPointInAntiPortalField in computePortalFinalPos and in the failure's look at the
    // shot's position, so the shot follows the fields the port plays (R1, step 127).
    bool InField(const glm::dvec2& atPx) const;
    // The same test on one zone: isPointInAntiPortalField, the port's radius.
    bool Holds(const NoPortalZone& zone, const glm::dvec2& atPx) const;

    // deleteAntiPortalInThisBucket(GetBucket(atPx), atPx, true), what an agent's
    // death calls (rules.agent): the first live zone spelled rules.agent.ringEntity
    // whose field holds the point, in the point's bucket and then its neighbours',
    // is gone. Its name, or empty when none holds the point.
    std::string DeleteRingAt(const glm::dvec2& atPx);

    // How near a shot an agent kills it: killShare x sizeUnits x its scale.
    double AgentReachPx(const Agent& agent) const;
    const Agent* FindAgent(const std::string& name) const;

    // The global computePortalFinalPos (355236..356384) from `casterPx` toward
    // `destPx`, with its hasBeenReflected. Reads the registry and
    // changes nothing.
    FinalPos FinalPosFrom(entt::registry& registry, const glm::dvec2& destPx, const glm::dvec2& casterPx,
                          bool hasBeenReflected) const;

    // PortalManager::computePortalFinalPos (141090..142200) for a tap at `destPx`
    // from a shooter at `casterPx`: the global, then the head-height retry when
    // the aim is outside every field. Not for a tap with a fire diamond carried,
    // whose method never casts a ray (FireDiamondWillDie).
    FinalPos Predict(entt::registry& registry, const glm::dvec2& casterPx, const glm::dvec2& destPx) const;

    // The fire diamond's tap (the method's #21-64): no ray, and *hasFailed never
    // written, so willDie is the caller's leftover - the low byte of absTouchPos.x
    // as a float (managePortalInsertion #108-109 RDR4, read back by CpyVtoR4 and
    // JLowZ, as_context.cpp:3770-3775). `touchXScreenPx` is that x in the
    // original's world pixels: the level's units times its scale factor.
    static bool FireDiamondWillDie(double touchXScreenPx);

    // A portal opened at a point at once. The suites use it to put portals where a test needs them. False
    // when refused: no budget, a point InField (the port's own refusal, which an arriving shot does not
    // make: the ray decided it at the tap), or the cap with recycling off.
    bool TryPlace(const glm::dvec2& atPx);
    // PortalManager::insertPortal (bytes 142281..142841), which an arriving shot that is not doomed calls:
    // the portal is added at the point, and when that makes more than the budget the oldest is killed
    // (#127-146). It tests no field (the original's refusals are the ray's, at the tap).
    bool Insert(const glm::dvec2& atPx);

    // hasMovingPlatformInAnyPortal (bytes 147042..147305): whether any gate body
    // reaches within rules.gate.radiusShare x rules.entryRadiusPx of any placed
    // portal's point, where it stands this tick. Only a transit from a placed end to
    // a placed end asks (teleportToOther #36-42): a static portal's never does.
    bool PlatformInAnyPortal(entt::registry& registry) const;
    // EntityGrabber's test for a box (#126-194): Shape(centre, 2 x half, angle 0,
    // edgePlanes).overlapSphere(point, radius) - the point less than `radius` past
    // each side, and past each corner's 45-degree plane (a + b < radius x sqrt 2).
    static bool GrabsBox(const glm::dvec2& centrePx, const glm::dvec2& halfPx, const glm::dvec2& atPx,
                         double radiusPx);

    // A FIREBALL THROUGH A PLACED PAIR (planning step 135, the backlog's G6):
    // PortalManager::doTeleporting's placed-pair arm (bytes 139692..140259) for a
    // traveller the port keeps as a point, fireball.ent. The first placed portal,
    // oldest first as isThereAnythingInPortal walks them (147305..147664), whose
    // point is closer than `grabPx` + rules.entryRadiusPx to the fireball's
    // (EntityGrabber's circle test, turrets.json portal_grab_px) sends it to its
    // partner's point, and returns that point; a lone portal has no partner
    // (getOther) and sends nothing. The caller turns the fireball back and marks it
    // teleportedOnce (teleportToOther #152-207), and asks again for none that is.
    //
    // THE PAIR STAYS: doesItDestroyPortals is false for fireball.ent, so no end is
    // spent, and both are marked `teleported` (hasTeleportedSomething, #125-150),
    // so the clear button refunds neither. The traversal is recorded as any other
    // (transits, traversals: vanishEffect, appearEffect and playTeleportSound), and
    // no lockout starts: that is the port's stand-in for the exit's `active` flag,
    // which a fireball's exit does not need (the step's deviations).
    //
    // AND NOTHING GOES WHILE A PLATFORM IS AT A PORTAL (step 136): one in reach of a
    // pair while PlatformInAnyPortal is held there, counted in transitsHeld, and
    // offered again on the next tick like every other traveller.
    std::optional<glm::dvec2> CarryFireball(entt::registry& registry, const glm::dvec2& atPx, double grabPx);

    // PortalManager::killAll (bytes 147664..148016): every placed portal goes at
    // once. With `refund`, each that never carried anything is given back to the
    // count the golden score reads (GameStateController::decrementPortalCounter),
    // which is what the clear-portals button asks for. A shot still in flight is
    // not a portal yet and is left alone, as killAll leaves it. Returns how many
    // went.
    int KillAll(bool refund);

    // killPortal on ONE placed portal (Portal.angelscript 357278..357358: its two particle systems killed, nothing else - no
    // refund, no `active` write, no sound), as a knight's shot does to the portal it was aimed at (planning step 159): the
    // portal leaves `placed` by its id, which is what an oldest-portal recycle (Insert) and a portal the player has spent do
    // too, and the layer then plays its fade and its portal_death (syncPlacedPortals). portalsUsed is left as it is - the
    // golden score counts a portal that was killed. False where no placed portal has the id.
    bool KillPlaced(int id);

    const NoPortalZone* FindZone(const std::string& name) const;

    // One tick, after the physics step. The lockout runs down, a patrolling zone
    // or agent swings on, a shot flies on - and dies with the first live agent it
    // comes within reach of while still in flight, or is burned by the first
    // flame (`burns`) - and a traveller newly inside a portal goes out of its
    // partner, unless the platform gate holds a placed pair.
    void Tick(entt::registry& registry, const ScriptClock::Step& step);

    // A placed portal's entry circle, put back over its point: the hover moves
    // both, because the original has one position and not two.
    static void Centre(Placed& portal);
};

// A built level's portals, no-portal zones, anti-portal agents and projectile
// blockers. A patrolling agent swings at movers.json's rate scale, and the
// player's shots fly by shot.json. False, with `error`, for data that does not read.
bool Find(const Tscn::Scene& scene, const Roles::Table& roles, const LevelBuilder::Built& built,
          entt::registry& registry, entt::entity player, const Rules& rules, const Mover::Rules& movers,
          const Shot::Rules& shot, State& out, std::string& error);

} // namespace MagicPortals::Portals
