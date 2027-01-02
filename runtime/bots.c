/* Project Phoenix BC2 0.6 - bot roster, lifecycle and brain.
   BC2 deletes an AI player when its soldier dies (ServerSoldierEntity::onKilled -> leaveGame + deletePlayer),
   so every life is a fresh native player: create -> register -> kit -> deploy -> play -> (engine deletes it).
   A dead bot's pointer is never touched again; bots are only found through the live roster. */
#ifdef PHX_HARNESS
#include "harness_win.h"
#else
#include "win_common.h"
#endif
#include "rt.h"
#include "nav.h"
#include "vehicle_aim.h"
#include <ctype.h>
#include "bc2_input_actions.h"
#include <string.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

#define PI 3.14159265f
#define TWO_PI 6.28318531f
#define MAX_PATH_PTS 256   /* 1.7.0: a saved vehicle route is driven whole (was 48) */
#define FOOT_ENTRY_TRIES 3

enum { BS_OFF, BS_WAIT, BS_DEPLOYING, BS_ALIVE };

enum { PUSHER, CAREFUL, SUPPORT };
enum { FREE_MOVE, BOUND_MOVE, BOUND_WATCH, FLANK, ESCORT };
typedef struct Tactics {
    double nextScan, pressuredUntil, duckUntil, duckAgain, anchorAt, flankAgain, flankUntil;
    double nextEscort, escortUntil, breachAgain, lastVolley, availableUntil;
    float incoming,anchor[3],sidePoint[3],trail[3],impact[3],threat[3];
    uint32_t anchorId, flankEnemy, escort, breachEnemy;
    int pressure, side, flankFlag, role, breach, driverReady;
    double driverAt,lastEscort,flightCheck,pullUpUntil;
    float turnAway,yieldSpot[3];
    double yieldUntil,yieldAgain,gunLockAt;
    float tankHeading,tankSpeed;
} Tactics;
typedef struct Bot {
    int personality;
    Tactics tac;
    int used, team, cls, state, lives, kills;
    char name[32];
    uint32_t ridePlayer,rideId,rideVehicle,rideLevel,ridingPlayer;
    double rideUntil;
    float rideStop[3];
    int rideWaiting;
    uint32_t player, id, soldier;
    PhxPlayerScore score;
    unsigned scoreRound;
    double nextChat, nextRideCheck, nextAmmoCheck, nextMark;
    uint32_t ammoWeapon;
    double rocketNext, breakUntil;
    int rocketPulses;
    float breakHeading;
    double inventoryAt, requestAt, routeBagAt;
    uint32_t inventoriedLife, launcherData, toolData, sideData, eqExpectedData;
    int eqExpectedSlot;
    int canSense, flame;
    double senseAt;
    float revivePoint[3];
    uint32_t primaryData;
    int canRepair, canRevive, hasPistol, primaryEmpty, combatSlot, routeBag;
    float routeBagPos[3];
    uint32_t seekingDrop;
    double spacingLogAt, armourScanAt;
    uint32_t armourContact;
    double humanBagAt;
    int stagedBag,retainedLife;
    int homeSlotPlusOne;
    char primaryFamily[96],gunKey[2][96];
    int scoped,aimProfile,aimVariant,practiceCredit,practiceVariant;uint32_t aimEnemy;double aimUntil;
    double slopeProbe, slopeSeen, slopeWait, slopeRelease, exposedAt, sideProbe, gunReport;
    float slopeX,slopeZ,exposedPos[3];
    int lastReserve, supplyKind, supplySlot, thanking;
    uint32_t supplyData, supplyPlayer, supplyId, supplySoldier, lastBag, thankedSoldier;
    double supplyCheck, thanksUntil, lastThanks;
    int inputSlot;
    double nextAt, stateSince, lastSeenAlive;
    int deployTries;
    /* movement */
    float pos[3], fwd[3];
    int goalCp; float goal[3]; int haveGoal; double goalChosenAt, holdUntil; float holdPoint[3]; int holding;
    float path[MAX_PATH_PTS * 3]; int pathLen, pathIdx; float pathGoal[3]; double pathAt; int pathPending;
    float progressPos[3]; double progressAt; int stuckCount; double recoverUntil; float recoverStrafe; int recoverBack;
    double steerAt; float steerYaw, steerWish; int steerBlocked; int steerJump; double jumpAt;
    double lookCheckAt, wallSideUntil;
    float lookHeading, wallSide;
    double rearCheckAt;
    uint32_t rearVehicle;
    int rearBlocked;
    /* aim / combat */
    float yaw, pitch;               /* engine convention: yaw = -heading (0..2pi) */
    unsigned scanCursor, dryBursts, spotLevel;
    double spottedAt;
    int spotTeam;
    float spottedPos[3];
    float sightHeight, observedHealth, firingOrigin[3];
    double settleAt, angleAt, checkLineAt;
    int lineOpen, burstPending;
    uint32_t target, targetId; double targetSince, lastLos, lastVisible; int visible;
    float aimErr[2]; double aimErrAt;
    double pistolNext, burstUntil, pauseUntil, reloadUntil, grenadeAt, meleeAt, strafeUntil; float strafe; float fireTime;
    double perceiveAt;
    float lastContact[3], coverPoint[3], previousHealth;
    double coverUntil, coverCheckAt, hurtUntil;
    double peekAt, checkHideAt, poseAt, coverHitAt;
    float peekPoint[3], threatPoint[3];
    uint32_t coverEnemy;
    int shelter, peeking, returns, duckedForCover;
    double engageSince, engageLast;   /* 1.8.3: one fight across target switches (standing to shoot is capped per fight) */
    float statusPos[3]; int statusPosValid;
    float stepPrev[3]; int stepPrevValid, fastTicks;
    float tryStart[3], tryTime;
    /* fireteam / following */
    int fireteam; uint32_t followP, followId; double followUntil;
    /* equipment: select a slot, use it, switch back */
    int eqState, eqSelect, eqBackAction; double eqAt, eqUseFor; float eqPitch; int eqPitchMode;
    double glAt, gadgetAt, medAt, reviveCheckAt, grenadeHold, fragProbe;
    float fragPitch,fragYaw;
    uint32_t reviveP, reviveId; double reviveUntil;
    /* stuck handling */
    float pgBest; double pgAt; int knifeLeft; double knifeAt; float knifeHeading;
    float detour[3]; double detourUntil; int giveUps; double giveUpAt;
    int lspot, lastAct; double lspotAt, hintAt, lastShotAt; float lspotPos[3], lspotHeading; int owCounted;
    /* objective director assignment (AltBotMod bm_director port) */
    int aFlag, aRole; double aAssignedAt, aArrivedAt, aProgressAt; float aDist;
    int avoidCp; double avoidUntil; double zoneShiftAt;
    float via[3]; int viaOn; float owSpot[3]; int owOn; double owUntil, owNext, owScanAt; float owScan;
    /* vault / crouch / frozen recovery */
    double vaultUntil, vaultAt, crouchUntil; int crouched; float vaultHeading;
    float frozenPos[3]; double frozenSince, unpinUntil, unpinAt; int unpinTries, unpinKick, redeploy, skyCount; double skyCheckAt; float skyY; float unpinHeading;
    /* vehicles */
    uint32_t vehicle; int seat, vehRole; double vehSince, vehCheckAt, vehEnterUntil, vehProgressAt; float vehProgressDist;
    int hState; double hStateAt, fireUntil, shootAt; float hBias, hPrevY, hPrevPitch, hPrevRoll, hPrevHeading, hPrevPos[3], hAlt, hLand[3]; int hHaveLand, hFlag; double hLoiterUntil; float hOrbit;
    float tPush; int tStage, tAct, tCand, gunner, runOut, tBase, tTgtVeh, aimOwned, tLogged; float tBaseYaw, tBasePitch, tPrevRel, viewOffY, viewOffP; uint32_t tTgtRef, trackRef; float tIy, tIp; double tankAuditAt,triggerLog,pushRetry,pushUntil,pushCheck,extendCheck,groundSample; double nextShell, settledGunAt, tAt, engageUntil, engageCool, hullUntil; float tD1, tPrevPos[3], tSpeed, tTarget[3];
    int hasAT, hasGL, atOn, atHeli, atGL, atLight; int vgCat; double vFireAt; uint32_t atVeh, atSkipVeh, emplSkipEnt; double emplSkipUntil, trapAt; float trapPos[3]; double atSince, atSkipUntil; double atAt, atUntil, atPrevAt; float atPt[3], atPrev[3], atVel[3];
    double svAt, rushUntil, supplyAt; float pvPrevHeading, pvPrevErr, pvPrevThr, hNoTurn; double swimAt; uint32_t svRef; float svPrev[3], svVel[3];
    uint32_t chaseTarget; double chaseUntil, chaseRetry; float chaseGoal[3];
    uint32_t spacingPeer; float spacingPeerPos[3]; double spacingSince, spacingCheckAt;
    double reliefUntil,reliefAgain,lastRocketLog; float reliefTo[3]; int atTank; uint32_t rocketTarget,shellRef; double shellUntil;
    double identityCheckAt, tankAdvanceUntil, tankStillAt, tankOrderUntil; int tankOrderFlag;
    uint32_t cruiseVehicle; float cruiseStart[3], cruiseEnd[3];
    float pinAnchor[3],pinSeconds; int pinAttempts,straightTried; double pinCheck,straightUntil,straightProbe; float straightHd;
    float tankAnchor[3], tankMove[3]; uint64_t persona;
    double driverSeatDeadline, exitBlockUntil, doorAt, avoidAt, wiggleUntil; uint32_t airEnemy; int airHoldLogged, crewBoard, revCount, airOn, airLogged; double airAt, airSeenAt, tgtSeenAt; float airPt[3], airPrev[3], airVel[3], tgtPrev[3], tgtVel[3]; float stuckTime, avoidBias, frontClear, revSpot[3];
    uint32_t lastVeh; int exitFails; double vehZoneAt, vehWaitUntil, vehParkAt; float steerSign; int steerCalib; float calibStartHeading, calibStart[3]; double calibAt; double reverseUntil;
    /* 1.5: vehicle speed along the hull, escape manoeuvres, route requests from a fixed start, emplacements, Rush */
    float vPrev[3], vFwd, vFwdPrev, escHeading, pathFrom[3]; double vPrevAt, escUntil, escDriveUntil, thrOnSince, pathFailLogAt, emplUntil, emplNoTgtAt, armUntil; uint32_t vPrevVeh, repairVeh; float approach[3];double approachAt;int approachValid;uint32_t approachId;uint32_t useTarget, useSoldier; double useAt, rushUntilJob; int rushSlot; double armStart, armBlockUntil, fenceLogAt, doorKnifeAt; float vTrail[8][3]; int vTrailN; uint32_t vTrailVeh; const float *inChain; int inIdx, inOn, inLogged; double inDbgAt, inIdxAt, inBanUntil; double swimSince, wpnCheckAt, wpnOffSince, armBestAt; float armBest; int escTries, rockets, mcom, armTries, newLife, boatLand; double repairCheckAt, repairUntil, boatAgroundAt;
    /* 1.6.6 */
    int stopKilled, pathPartial; double stopExitAt, rejoinAt, rejoinPlanAt; double noRouteSince, hazAt, hazCutAt, routeWaitSince; float hazSpot[3], pathGap;
    /* 1.6.9 */
    float swimBank[3], swimBest; double swimBestAt, swimJumpAt; int swimHave; double islandAt; float island[3]; double islandUntil;
    double climbBoostUntil, boostLogAt, ppAt, pastEndSince; float ppScale, routeLeft; int pastEnd;   /* 1.6.10 */
    float cornerV;   /* 1.7.3: the speed allowed now for the corners ahead */
    /* 1.7.0 the route network: a foot route being walked, a vehicle route being driven */
    float rt[(RN_PTS + MAX_PATH_PTS) * 3]; int rtN, rtIdx, rtOn, rtId; float rtGoal[3]; double rtPickAt, rtSkipAt, rtClearAt; int rtClear;
    int rtRejected, rtCandidateN;
    float rtJoinFrom[3], rtRejectedPos[FOOT_ENTRY_TRIES][3], rtJoinDist;
    double rtJoinUntil;
    unsigned rtLevel;
    int pathStrict; int blockSerial;   /* 1.7.7: the road closures this driver's route was last checked against */
    /* 1.7.9: traffic - the vehicle in the way on the route, waiting behind it, going round it */
    uint32_t trafEnt; float trafPrev[3], trafPos[3], trafGap, trafSpeed, trafThr; double trafAt, trafPrevAt, trafStillSince, trafWaitSince, trafJamAt, laneUntil;
    float bypass[3][3]; int bypassN, bypassI, bypassSide; double passProbe,passHeld,passBackUntil,passBackRetry,passDeadline; float passStart[3],passBest; uint32_t passBackEntity; int passBlocked; double bypassUntil, bypassTryAt; float laneSide;
    double gunItUntil, gunItAt, gunLogAt;   /* 1.8.0 */
    int aimSample, hqDeparture, hqHold;
    float gate[3], gateDir[2], gateStart[3], gateLength;
    double gateLease, gateProbe, gateRetry;
    int gateWait, pullFlag, pullState;
    float pullGoal[3]; double pullUntil, pullCheck;
    float jamFrom[3]; int jamFlag; uint32_t jamCar; double trialAt; uint32_t trialTarget,trialLife; int trialGroup,trialBand; unsigned roadEpoch; double trainRerouteAt, trainSampleAt; float vStart[3], vProgPos[3]; double retargetAt, backRoundUntil, trafIgnoreUntil; uint32_t trafVeh, trafIgnore; int trafFails;
    double heldUntil[BC2_EiaUndefined];
    float levels[BC2_EiaUndefined];
    int pulse[BC2_EiaUndefined];
} Bot;

static Bot g_bots[MAX_BOTS];
static unsigned char g_inputs[MAX_BOTS * 2][0x1c0] __attribute__((aligned(16)));
static unsigned char g_staging[MAX_BOTS][0xd0] __attribute__((aligned(16)));
static double g_nextCreate;
static int g_stopping;
static int g_keepOn, g_keepWins, g_keepFails;   /* 1.5: dead bots keep their player (KeepBotPlayers) */

static const char *kNames[] = {
    "Bob","Jack","Melanie","Joe","Ana","Mike","Sarah","Tom","Lisa","Dave","Emma","Chris","Kate","Steve","Nina","Paul",
    "Rosa","Mark","Julia","Sam","Olga","Ben","Maria","Alex","Zoe","Nick","Ivy","Pete","Lena","Frank","Hannah","Ivan",
    "Grace","Leo","Mia","Owen","Tara","Hank","Vera","Carl","Dana","Gus","Elena","Ray","Fiona","Kyle","Irina","Max"};

static const char *const factionNames[][2] = {
    {"Joe McKenny", "Pavel Volkov"},
    {"Jack Miller", "Sergey Tchaikovsky"},
    {"Melanie Reed", "Anna Petrova"},
    {"Alex Carter", "Ivan Sokolov"},
    {"Ana Brooks", "Irina Orlova"},
    {"Mike Davis", "Dmitry Morozov"},
    {"Sarah Morgan", "Olga Romanova"},
    {"Tom Hayes", "Oleg Kuznetsov"},
    {"Lisa Parker", "Nina Belova"},
    {"Dave Bennett", "Viktor Smirnov"},
    {"Emma Foster", "Vera Antonova"},
    {"Chris Wilson", "Yuri Makarov"},
    {"Kate Collins", "Lena Pavlova"},
    {"Steve Cooper", "Anton Lebedev"},
    {"Nina Ward", "Sofia Volkova"},
    {"Paul Hudson", "Ilya Sorokin"},
    {"Rosa Torres", "Daria Fomina"},
    {"Mark Turner", "Mikhail Petrov"},
    {"Julia Porter", "Yulia Borisova"},
    {"Sam Mitchell", "Andrey Orlov"},
    {"Clara Reed", "Alina Markova"},
    {"Ben Walker", "Denis Frolov"},
    {"Maria Cruz", "Maria Egorova"},
    {"Max Sullivan", "Alexey Nikitin"},
    {"Zoe King", "Zoya Ivanova"},
    {"Nick Baker", "Nikolai Zorin"},
    {"Ivy Stone", "Inna Popova"},
    {"Pete Lawson", "Pyotr Denisov"},
    {"Lena Grant", "Lidia Kuzmina"},
    {"Frank Murphy", "Boris Gromov"},
    {"Hannah Bell", "Galina Fedorova"},
    {"Evan Shaw", "Vadim Tarasov"},
    {"Grace Hill", "Polina Baranova"},
    {"Leo Rivera", "Lev Krylov"},
    {"Mia Price", "Mila Semenova"},
    {"Owen Bryant", "Roman Belyaev"},
    {"Tara Cole", "Tamara Matveeva"},
    {"Hank Morris", "Kirill Novikov"},
    {"Ava Curtis", "Valeria Kiseleva"},
    {"Carl Jensen", "Igor Vlasov"},
    {"Dana West", "Dina Mironova"},
    {"Gus Howard", "Gleb Stepanov"},
    {"Ella Barnes", "Elena Zaitseva"},
    {"Ray Fisher", "Ruslan Melnikov"},
    {"Fiona Burke", "Kira Vinogradova"},
    {"Kyle Ross", "Artem Medvedev"},
    {"Amy Walsh", "Larisa Kozlova"},
    {"Luke Austin", "Maxim Osipov"},
};

float rt_randf(void) { return (rt_rand() & 0xffffff) / 16777216.0f; }
static float randr(float a, float b) { return a + (b - a) * rt_randf(); }
static float wrap_pi(float a) { while (a > PI) a -= TWO_PI; while (a < -PI) a += TWO_PI; return a; }
static float dist2d(const float *a, const float *b) { return hypotf(a[0] - b[0], a[2] - b[2]); }
static float dist3(const float *a, const float *b) { float x = a[0]-b[0], y = a[1]-b[1], z = a[2]-b[2]; return sqrtf(x*x+y*y+z*z); }
/* engine yaw convention (verified from captured human input): heading = atan2(fx, fz) = -stateYaw */
static float heading_to(const float *from, const float *to) { return atan2f(to[0] - from[0], to[2] - from[2]); }
static float yaw_from_heading(float h) { float y = -h; while (y < 0) y += TWO_PI; while (y >= TWO_PI) y -= TWO_PI; return y; }
static float heading_from_yaw(float y) { return wrap_pi(-y); }

int bots_count(void) { int n = 0; for (int i = 0; i < MAX_BOTS; i++) if (g_bots[i].used) n++; return n; }

static const char *state_name(int s) { static const char *n[] = {"off", "waiting", "deploying", "alive"}; return s >= 0 && s < 4 ? n[s] : "?"; }
static const char *cls_name(int c) { static const char *n[] = {"assault", "engineer", "medic", "recon"}; return c >= 0 && c < 4 ? n[c] : "?"; }

static void roster_name(const Bot *b,const KitInfo *kit,char out[32])
{
    static const char *const tags[]={"ASSAULT","ENGINEER","MEDIC","RECON"};
    int ru=(b->team==2 || b->team==4);
    if (kit && strstr(kit->name,"/RU/")) ru=1;
    if (kit && strstr(kit->name,"/US/")) ru=0;
    snprintf(out,32,"%s [%s]",factionNames[b-g_bots][ru],tags[kit?kit->cls:b->cls]);
}

/* ---------------------------------------------------------------- roster */
#include "dialogue.inc"
#include "pressure.inc"
static unsigned char chatUsed[5][CHAT_COUNT];
static double nextTeamChat[5], nextPublicChat;
static void bot_chat(Bot *b, double now, enum ChatEvent event, const char *subject)
{
    int publicLine = event == CHAT_BANTER;
    if (!g_cfg.botChat || b->team < 1 || b->team > 4 || now < b->nextChat ||
        now < nextTeamChat[b->team] || (publicLine && (g_cfg.botChat < 2 || now < nextPublicChat))) return;
    if (!publicLine && !g_world.humans[b->team]) return;
    unsigned used = chatUsed[b->team][event];
    if (used == 255) used = 0;
    unsigned choice = rt_rand() % 8;
    while (used & (1u << choice)) choice = (choice + 1) % 8;
    char line[128];
    if (publicLine) snprintf(line, sizeof line, chatLines[event][choice], subject);
    else snprintf(line, sizeof line, "%s", chatLines[event][choice]);
    int delivered = 0;
    for (int i = 0; i < g_world.obs.count; ++i) {
        const BC2ObservedPlayer *p = &g_world.obs.players[i];
        if (p->isAI || !p->inGame || (!publicLine && (int)p->team != b->team)) continue;
        unsigned channel = publicLine ? ((int)p->team == b->team ? 2 : 3) : 0;
        delivered += eng_send_chat(p->pointer, b->name, line, channel);
    }
    if (delivered) {
        chatUsed[b->team][event] = (unsigned char)(used | (1u << choice));
        b->nextChat = now + 45;
        nextTeamChat[b->team] = now + 9;
        if (publicLine) nextPublicChat = now + 35;
        rt_log("chat: %s [%s] %s", b->name, publicLine ? "all" : "team", line);
    }
}
static int nteams(void) { return g_world.teamCount >= 4 ? 4 : 2; }
static int bots_on_team(int team) { int n = 0; for (int i = 0; i < MAX_BOTS; i++) if (g_bots[i].used && g_bots[i].team == team) n++; return n; }
static int wanted_on_team(int team)
{
    if (team > nteams() || g_cfg.scanMode) return 0;   /* (1.7.1 map scanner: no bots) */
    if (g_world.mode == MODE_SQDM || g_world.mode == MODE_SQRUSH) {
        if (g_world.mode==MODE_SQRUSH && team>2) return 0;
        int per=g_cfg.fillToPerTeam>0 ? g_cfg.fillToPerTeam : g_cfg.botsPerTeam;
        if(per>4) per=4;
        /* Map load can precede discovery of squads 3 and 4. Never use
           the 32-player roster in that interval. Keep a seat for the host. */
        int humans=0;
        for(int i=1;i<=4;i++) humans+=g_world.humans[i];
        if(team==1 && !humans && per==4) per=3;
        int want=per-g_world.humans[team];
        return want>0?want:0;
    }
    if (g_cfg.fillToPerTeam > 0) { int w = g_cfg.fillToPerTeam - g_world.humans[team]; return w < 0 ? 0 : w; }
    return g_cfg.botsPerTeam;
}
static void roster_balance(double now)
{
    for (int team = 1; team <= 4; team++) {
        int want = wanted_on_team(team), have = bots_on_team(team);
        if (have < want) {
            int available=-1;
            for (int i=0;i<MAX_BOTS;++i) if (!g_bots[i].used) {
                if (g_bots[i].team==team) { available=i; break; }
                if (available<0 || (g_bots[available].team && !g_bots[i].team)) available=i;
            }
            if (available>=0) {
                int i=available;
                Bot *b = &g_bots[i]; memset(b, 0, sizeof *b);
                b->used = 1; b->team = team; b->state = BS_WAIT; b->nextAt = now + 0.5 + 0.35 * i; b->goalCp = -1;
                b->aFlag = -1; b->avoidCp = -1; b->aDist = 1e30f; b->steerSign = 1.0f; b->lspot = -1; b->lspot = -1;
                b->cls = (int)(rt_rand() % CLS_COUNT);
                b->personality=((bots_on_team(team)-1)+team-1)%3;
                b->fireteam = (bots_on_team(team) - 1) / 4;   /* fireteams of four */
                roster_name(b,NULL,b->name);
                rt_log("roster: %s joins team %d as %s", b->name, team, cls_name(b->cls));
            }
        } else if (have > want) {
            /* retire a waiting bot first; living ones retire when they die */
            for (int i = MAX_BOTS - 1; i >= 0; i--) if (g_bots[i].used && g_bots[i].team == team && g_bots[i].state == BS_WAIT) {
                rt_log("roster: %s leaves team %d", g_bots[i].name, team); g_bots[i].used = 0; break;
            }
        }
    }
}

/* ---------------------------------------------------------------- native life cycle */
static void input_neutral_push(Bot *b, float dt)
{
    void *input = g_inputs[b->inputSlot], *st = g_staging[b - g_bots];
    for (int a = 0; a < BC2_EiaUndefined; a++) eng_state_set_level(st, a, 0);
    eng_state_set_dt(st, dt > 0 && dt < 0.2f ? dt : 1.0f / 30);
    uint32_t tick = eng_game_tick(); memcpy((unsigned char *)st + ST_TICK, &tick, 4);
    eng_input_push(input, st);
}

extern int phx_observe_now(BC2Observation *o);
/* 1.6.6: does this bot's player still control a living soldier on foot? (leaveGame would leave it behind) */
static uint32_t living_soldier(const Bot *b)
{
    uint32_t sol = 0, ctl = 0; float hp = 0;
    if (!b->player || !eng_u32(b->player + PL_SOLDIER, &sol) || !eng_ptr(sol) || !eng_u32(b->player + PL_CONTROLLED, &ctl)) return 0;
    if (ctl && ctl != sol && eng_vehicle_seats(ctl) > 0) return 0;   /* in a vehicle */
    return eng_read(sol + 0x34, &hp, 4) && hp > 0 ? sol : 0;
}
static void remove_player(Bot *b, const char *why)
{
    eng_release_bot_score(&b->score);
    int idx = world_find_player(b->player, b->id);
    if (idx >= 0 && g_world.obs.players[idx].isAI && g_world.manager) {
        if (living_soldier(b)) rt_log("bot %s: removed while its soldier lives - it may stay behind until the round ends", b->name);
        uint8_t inGame = 0; eng_read(b->player + PL_INGAME, &inGame, 1);
        if (inGame) eng_leave_game(b->player);
        /* leaveGame may already have removed it */
        BC2Observation o; int still = 0;
        extern int phx_observe_now(BC2Observation *o);
        if (phx_observe_now(&o)) for (int i = 0; i < o.count; i++) if (o.players[i].pointer == b->player && o.players[i].id == b->id) still = 1;
        if (still) {
            uint32_t ctl = 0; eng_u32(b->player + PL_SOLDIER, &ctl);
            if (!ctl) eng_delete_player(g_world.manager, b->player);
            else rt_log("bot %s: player still controls a soldier, deletion skipped", b->name);
        }
        rt_log("bot %s: removed (%s)", b->name, why);
    }
    b->player = b->id = b->soldier = 0;
}

/* one random selectable weapon per slot; ones with a resource id go through selectKit's pairs, the rest are
   appended to the player's selected list directly (most BC2 kit weapons have no resource id) */
static void primary_family(const char *path, char family[96])
{
    const char *leaf=strrchr(path,'/');
    snprintf(family,96,"%s",leaf ? leaf+1 : path);
    const char *suffixes[]={"_Assault","_Medic","_Support","_Recon","_Engineer","_Demolition"};
    for (unsigned i=0; i<sizeof suffixes/sizeof *suffixes; ++i) {
        char *at=strstr(family,suffixes[i]);
        if (at) *at=0;
    }
    if (strstr(family,"Garand")) strcpy(family,"M1Garand");
}
static int primary_limit(const char *family)
{
    const char *s=g_cfg.primaryLimits;
    while (*s) {
        while (*s==' ' || *s=='\t') ++s;
        size_t len=strcspn(s,",");
        const char *colon=memchr(s,':',len);
        /* Older kit reports clipped the Vietnam name at NAM_Flamet. */
        int legacy=colon && colon-s==10 && !_strnicmp(s,"NAM_Flamet",10) &&
                   !strcmp(family,"NAM_Flamethower_M1");
        if (legacy || (colon && (size_t)(colon-s)==strlen(family) && !_strnicmp(s,family,colon-s))) {
            char *end;
            long limit=strtol(colon+1,&end,10);
            if (end!=colon+1 && limit>=0 && limit<=MAX_BOTS) return (int)limit;
        }
        s+=len;
        if (*s) ++s;
    }
    return MAX_BOTS;
}
static int flame_primary(const char *name)
{
    return strstr(name,"Flame")!=NULL || strstr(name,"M2-2")!=NULL;
}
static float primary_weight(const Bot *b, const char *path, float weight)
{
    char family[96]; primary_family(path,family);
    int copies=0;
    for (int i=0;i<MAX_BOTS;++i) {
        const Bot *other=&g_bots[i];
        if (other!=b && other->used && other->team==b->team && !strcmp(family,other->primaryFamily)) ++copies;
    }
    if (copies>=primary_limit(family)) return 0;
    if (!strcmp(family,"M1Garand")) weight *= copies ? 0.0f : 0.10f;
    if (!strcmp(family,b->primaryFamily)) weight *= 0.08f;
    return weight/(1+copies*copies*12);
}
static int pick_unlocks(const Bot *b, const KitInfo *kit, PhxPair *pairs, int max, const UnlockChoice **picked, int *npicked)
{
    int n = 0; *npicked = 0;
    for (uint32_t slot = 0; slot <= 16 && n < max; slot++) {
        int cand[MAX_UNLOCK_CHOICES], c = 0;
        for (int k = 0; k < kit->choiceCount; k++) if (kit->choices[k].slot == slot) cand[c++] = k;
        if (!c) continue;
        /* weighted: shotguns are shared by every kit and would otherwise be a third of all primaries (with every
           unlock on, the kit's own default for the slot is the last one - the USAS-12 - so the pick matters) */
        float w[MAX_UNLOCK_CHOICES], tot = 0;
        for (int k = 0; k < c; k++) {
            const char *nm = kit->choices[cand[k]].name;
            w[k] = (strstr(nm, "_shg_") || strstr(nm, "USAS") || strstr(nm, "Saiga") || strstr(nm, "Neostead") || strstr(nm, "870")) ? 0.06f : 1.0f;
            /* the slot-2 gadget is fired as a launcher: no AT mines there; the tracer dart is no sidearm */
            if (strstr(nm, "Mine") || strstr(nm, "_Min") || strstr(nm, "TracerDart")) w[k] = 0.001f;
            /* assault: the explosive 40 mm, not the buckshot or smoke versions (they do nothing to a tank) */
            if (strstr(nm, "_shg_XM320") || strstr(nm, "_smk_") || strstr(nm, "_shg_F2000") || strstr(nm, "_shg_M16") || strstr(nm, "_shg_AEK")) w[k] = 0.15f;
            if (slot==0) {
                /* Shared all-kit guns replace the underbarrel launcher with C4. */
                int shared=kit->cls==CLS_ASSAULT && strstr(nm,"_Assault");
                w[k]=shared ? 0 : primary_weight(b,nm,w[k]);
            }
            if (slot==2 && (strstr(nm,"C4") || strstr(nm,"Mine") || strstr(nm,"_Min") || strstr(nm,"_mine"))) w[k]=0;
            tot += w[k];
        }
        /* only mines for the gadget slot (the Vietnam engineer kits list just NAM_At_mine there): pick nothing, so the kit's
           own launcher (RPG-7 / M72 LAW) stays - 1.4 gave every Vietnam engineer mines and no launcher */
        if (slot == 2) { int any = 0; for (int k = 0; k < c; k++) if (w[k] > 0.01f) any = 1; if (!any) continue; }
        if (tot<=0) continue;
        float r = rt_randf() * tot; int pickK = 0;
        for (int k = 0; k < c; k++) { if (w[k] > 0) pickK = k; if (r < w[k]) break; r -= w[k]; }
        const UnlockChoice *u = &kit->choices[cand[pickK]];
        picked[(*npicked)++] = u;
        if (u->resourceId) { pairs[n].category = u->slot; pairs[n].resourceId = u->resourceId; n++; }
    }
    return n;
}

/* BC2 stores the underbarrel options in the kit as non-selectable assets.
   Resolve the standard explosive variant from the current kit only. */
static uint32_t assault_launcher(const KitInfo *kit,const char *primary)
{
    static const struct { const char *rifle,*launcher; } pairs[]={
        {"F2000","F2000"},{"AN94","AN94Abakan"},{"M16A2","M203"},
        {"XM8","XM320"},{"HK416","XM320"},{"SteyrAUG","M203"}
    };
    const char *wanted=NULL;
    for (unsigned i=0;i<sizeof pairs/sizeof pairs[0];i++)
        if (strstr(primary,pairs[i].rifle)) { wanted=pairs[i].launcher; break; }
    if (!wanted) return 0;
    uint32_t start,end;
    if (!eng_u32(kit->data+SED_WEAPON_UNLOCKS+8,&start) || !eng_ptr(start) ||
        !eng_u32(kit->data+SED_WEAPON_UNLOCKS+12,&end) || end<start || end-start>160*12) return 0;
    for (uint32_t e=start;e+12<=end;e+=12) {
        uint32_t slot,asset,data;
        char path[160];
        if (!eng_u32(e,&slot) || slot!=2 || !eng_u32(e+4,&asset) || !eng_ptr(asset) ||
            !eng_string(asset+ASSET_NAME,path,sizeof path)) continue;
        const char *leaf=strrchr(path,'/');
        const char *suffix=strstr(leaf?leaf+1:path,"_rgl_");
        if (suffix && !strcmp(suffix+5,wanted) && eng_u32(asset+0x50,&data) && eng_ptr(data))
            return data;
    }
    return 0;
}

static int apply_kit(Bot *b)
{
    const KitInfo *kit = world_kit_for(b->team, b->cls);
    if (!kit) return 0;
    /* the kit must still be the loaded asset (a level change frees it) */
    uint32_t vt = 0;
    if (eng_resource_by_id(kit->resourceId) != kit->data || !eng_u32(kit->data, &vt) || vt != RB(VA_SOLDIER_DATA_VT)) {
        rt_log("kits: cached kit '%s' is stale - reloading the team kits", kit->name);
        g_world.kitCount[1] = g_world.kitCount[2] = 0;
        return 0;
    }
    static PhxPair pairs[17]; const UnlockChoice *picked[17]; int npicked = 0;
    int n = pick_unlocks(b, kit, pairs, 17, picked, &npicked);
    /* engineers carry a launcher in slot 2 (Carl Gustaf, M136, RPG-7, M72 LAW) - the kit's own when none was picked;
       assault soldiers a 40 mm (XM320 / GP-30 / M79) unless the buckshot or smoke version was picked */
    b->hasAT = kit->cls == CLS_ENGINEER; b->hasGL = kit->cls == CLS_ASSAULT;
    for (int i = 0; i < npicked; i++) if (picked[i]->slot == 2) {
        const char *nm = picked[i]->name;
        if (strstr(nm, "Mine") || strstr(nm, "_Min")) b->hasAT = 0;
        if (strstr(nm, "_shg_") || strstr(nm, "_smk_")) b->hasGL = 0;
    }
    PhxPairVector v = {pairs, pairs + n, pairs + n};
    eng_ready(b->player);
    eng_select_unlocks(b->player, &v);
    /* Preserve soldier perks and select the vehicle alternate weapon in its perk slot. */
    const uint32_t otherVehiclePerks = (1u<<5)|(1u<<6)|(1u<<17)|(1u<<18)|(1u<<24)|(1u<<25);
    uint32_t flags = g_world.humanKitFlagsKnown ? g_world.humanKitFlags : 0x00010810u;
    eng_select_kit(b->player, kit->resourceId, &v, (flags & ~otherVehiclePerks) | (1u<<4));
    uint32_t sel = 0;
    if (!eng_u32(b->player + PL_SOLDIER_DAT, &sel) || sel != kit->data) {
        rt_log("bot %s: kit '%s' was not applied (data 0x%08lx)", b->name, kit->name, (unsigned long)sel);
        return 0;
    }
    b->cls = kit->cls;
    char actual[32];
    roster_name(b,kit,actual);
    if (strcmp(actual,b->name)) {
        if (!eng_rename_bot(b->player,actual,g_cfg.scoreboard)) return 0;
        rt_log("class tag: slot %u changed from %s to %s",b->id,b->name,actual);
        strcpy(b->name,actual);
    }
    int direct = 0;
    /* the soldier's weapon setup matches each selected unlock against the kit entry's weapon DATA
       (SoldierWeaponAsset +0x50, a SoldierWeaponData) - 0.8.0 appended the asset itself, nothing matched and every
       bot kept the last default of its kit (the USAS-12) */
    for (int i = 0; i < npicked; i++) {
        uint32_t data = 0;
        if (picked[i]->resourceId) continue;   /* went through selectKit's pairs */
        if (eng_u32(picked[i]->weapon + 0x50, &data) && eng_ptr(data) && eng_player_add_weapon(b->player, data)) direct++;
    }
    b->primaryFamily[0]=0;
    for (int i=0;i<npicked;++i) if (picked[i]->slot==0) primary_family(picked[i]->name,b->primaryFamily);
    if (kit->cls==CLS_ASSAULT && !strstr(kit->name,"NAM_")) {
        uint32_t gl=assault_launcher(kit,b->primaryFamily);
        if (gl && eng_player_add_weapon(b->player,gl)) direct++;
    }
    static int loadoutLogs;
    if (g_cfg.verbose || loadoutLogs < 12) {
        loadoutLogs++;
        char list[200]; int used = 0; list[0] = 0;
        for (int i = 0; i < npicked && used < 180; i++) { const char *nm = strrchr(picked[i]->name, '/'); nm = nm ? nm + 1 : picked[i]->name;
            used += snprintf(list + used, sizeof list - used, " %u:%s", picked[i]->slot, nm); }
        rt_log("bot %s: kit %s (%s) weapons:%s (%d given directly, selected list %d)", b->name, kit->name, cls_name(kit->cls), list, direct, eng_player_weapon_count(b->player));
    }
    return 1;
}

/* scoreboard hunt: the player fields the server sends to clients (ghost bits) - logged for a bot and for the human */
static void ghost_fields(uint32_t q, const char *who, int includeId)
{
    if (!q) return;
    uint32_t a8 = 0, ac = 0, f140 = 0, f144 = 0, f148 = 0, f14c = 0, dc8 = 0, c1c[2] = {0, 0}, id18[2] = {0, 0}, idb0[2] = {0, 0}; uint8_t bc8 = 0, c28 = 0, cac[4] = {0}, d84 = 0;
    eng_u32(q + 0xa8, &a8); eng_u32(q + 0xac, &ac); eng_u32(q + 0x140, &f140); eng_u32(q + 0x144, &f144); eng_u32(q + 0x148, &f148);
    eng_u32(q + 0x14c, &f14c); eng_u32(q + 0xdc8, &dc8); eng_read(q + 0xc1c, c1c, 8); eng_read(q + 0xbc8, &bc8, 1); eng_read(q + 0xc28, &c28, 1);
    eng_read(q + 0xcac, cac, 4); eng_read(q + 0xd84, &d84, 1);
    if (includeId) { eng_read(q + 0x18, id18, 8); eng_read(q + 0xb0, idb0, 8); }
    rt_log("players: ghost fields %s: team %u +ac %08x +140 %08x +144 %08x +148 %08x +14c %08x flags+bc8 %02x +c28 %02x +cac %02x%02x%02x%02x +c1c %08x/%08x +dc8 %08x ai+d84 %u id+18 %08x%08x id+b0 %08x%08x",
           who, a8, ac, f140, f144, f148, f14c, bc8, c28, cac[0], cac[1], cac[2], cac[3], c1c[0], c1c[1], dc8, d84, id18[1], id18[0], idb0[1], idb0[0]);
}
static int life_class(const Bot *b);
static int create_life(Bot *b, double now)
{
    uint32_t m = g_world.manager;
    if (!m || !g_world.obsReady) return 0;
    if (g_world.obs.count >= g_world.obs.maxPlayers - 1) { rt_log("bot %s: server is full", b->name); return 0; }
    if (!world_kit_for(b->team, b->cls)) return 0;
    /* choose this life's class and input buffer */
    if (b->lives > 0 && rt_randf() < 0.6f) b->cls = life_class(b);
    b->inputSlot = (int)(b - g_bots) * 2 + (b->lives & 1);
    uint32_t p = eng_allocate_player(m), vt = 0, id = 0;
    if (!p) { rt_log("bot %s: allocator returned no player", b->name); return 0; }
    if (!eng_u32(p, &vt) || vt != RB(VA_PLAYER_VT) || !eng_u32(p + PL_ID, &id) || id >= 64) {
        rt_log("bot %s: unexpected player layout 0x%08lx - bots stopped", b->name, (unsigned long)p); g_stopping = 1; return 0;
    }
    b->retainedLife=0; b->player = p; b->id = id; b->homeSlotPlusOne = (int)id+1;
    /* every life is a new player: setTeam on it broadcast "<bot> switched teams" each respawn (1.3). The team is set
       before the player is registered, so writing it is enough - the client gets it with the new player. */
    if (g_cfg.quietTeam) eng_write32(p + PL_TEAM, (uint32_t)b->team); else eng_set_team(p, (uint32_t)b->team);
    eng_set_ai(p, 1);
    void *input = g_inputs[b->inputSlot];
    memset(input, 0, 0x1c0);
    eng_input_ctor(input);
    memcpy(g_staging[b - g_bots], input, 0xd0);
    eng_input_attach(p, input);
    roster_name(b,world_kit_for(b->team,b->cls),b->name);
    static char names[MAX_BOTS][32];
    char *nm = names[b - g_bots]; snprintf(nm, 32, "%s", b->name);
    PhxName name = {nm, nm + strlen(nm), nm + strlen(nm) + 1};
    eng_register_player(m, p, &name);
    /* give the bot the unlocks a fully ranked player has, so kit weapons/gadgets are not filtered out */
    if (g_cfg.unlockAll) {
        static int logged; int bits = 0;
        int ok = eng_player_unlock_all(p, &bits);
        if (logged < 1 || !ok) {
            logged++;
            unsigned hs = 0, ht = 0; int human = -1;
            for (int i = 0; i < g_world.obs.count; i++) if (!g_world.obs.players[i].isAI) { human = i; break; }
            if (human >= 0) eng_player_unlock_bits(g_world.obs.players[human].pointer, &hs, &ht);
            rt_log("unlocks: %s %s (%d unlock bits)%s", b->name, ok ? "has every unlock" : "has no unlock bitset - default weapons only", bits,
                   human >= 0 ? "" : "");
            if (human >= 0) rt_log("unlocks: human player has %u of %u unlock bits", hs, ht);
        }
    }
    {   /* scoreboard check: registerPlayer puts the player in the manager's ghosted player table (manager+0x70, 0x1C per
           id, player at +0x14) and its name (player+0xC2C) is sent with it - log what a client receives */
        static int diag;
        if (diag < 2) {
            diag++;
            uint32_t tbl = 0, slot = 0; char nm[40] = "";
            eng_u32(m + 0x70, &tbl); if (eng_ptr(tbl)) eng_u32(tbl + id * 0x1c + 0x14, &slot);
            eng_string(p + 0xc2c, nm, sizeof nm);
            rt_log("players: %s registered as id %lu, network name '%s', in the ghosted player table: %s", b->name, (unsigned long)id, nm, slot == p ? "yes" : "no");
        }
        /* a scoreboard entry needs an online identity (humans get theirs from their connection) */
        if (g_cfg.scoreboard) {
            int ok;
            if (g_cfg.scoreboard >= 2) {
                /* 1.3.1: the persona of the bot's backend account (backend\Phoenix-bot-accounts.sql: user_id 9001 + name
                   index), set the way a human's login sets it - +0x18 (setOnlineId) and the ghosted +0xB0. A human's +0x18
                   holds its account id (e.g. 32); 1.0-1.3 left the bots' +0x18 empty. */
                uint32_t pid = 9001u + (uint32_t)(b-g_bots);
                b->persona = pid;
                eng_set_online_id(p, pid, 0, b->name);
                ok = eng_set_net_online_id(p, pid, 0, b->name);
            } else { uint32_t low = 0x50000000u + (uint32_t)(b-g_bots); b->persona = (1ULL<<32) | low; ok = eng_set_net_online_id(p,low,1,b->name); }
            if (diag <= 2) { diag++; char d[200]; eng_describe_online_id(p, d, sizeof d); rt_log("players: %s given an online identity (%s) - %s", b->name, ok ? "ok" : "not stored", d);
                ghost_fields(p, b->name, 1);
            }
        }
    }
    if (g_cfg.realSquads && b->team >= 1 && b->team <= 2) {
        uint32_t squad = (uint32_t)(b->fireteam + 1) + (b->team == 2 ? 0 : 0);
        if (squad < 24) eng_set_squad(p, squad);
    }
    if (!apply_kit(b)) { remove_player(b, "kit selection failed"); return 0; }
    if (g_cfg.scoreboard) {
        /* Derive one rank per roster name across lives, maps and restarts. */
        uint32_t hash = 2166136261u;
        for (const unsigned char *c = (const unsigned char *)kNames[b-g_bots]; *c; ++c)
            hash = (hash ^ *c) * 16777619u;
        unsigned rank = g_cfg.randomRanks ? 1 + hash % 50 : 0;
        if (b->scoreRound!=g_world.levelSerial) b->score.savedLevel=0;
        b->scoreRound=g_world.levelSerial;
        int created = eng_create_bot_score(p, rank, &b->score);
        rt_log("native score: %s slot %u rank %u %s", b->name, id, rank, created ? "registered" : "creation failed");
    }
    b->lives++; b->state = BS_DEPLOYING; b->stateSince = now; b->deployTries = 0; b->nextAt = now + 0.1;
    return 1;
}

static double g_spawnBusyUntil[MAX_SPAWNS];
static uint32_t g_spawnBusyEntity[MAX_SPAWNS];
static int spawn_busy(int i, double now) { return g_spawnBusyEntity[i] == g_world.spawns[i].entity && now < g_spawnBusyUntil[i]; }
static int g_lastSpawnIndex = -1;

/* BC2 asserts ("AI already spawned from the spawnPoint, not allowed due to load/save game") when a spawn
   point's last soldier (weak reference at +0x9C) is a living AI. Clear that reference first - it only
   serves single-player save games. */
static void spawn_release_ai(uint32_t spawn)
{
    uint32_t ref = 0, holder = 0, player = 0; uint8_t ai = 0;
    if (!eng_u32(spawn + 0x9c, &ref) || !ref || !eng_u32(ref, &holder) || !holder || holder < 4) return;
    uint32_t soldier = holder - 4;
    if (!eng_u32(soldier + 0x240, &player) || !eng_ptr(player) || !eng_read(player + PL_AI, &ai, 1) || !ai) return;
    static int logged;
    if (eng_write32(spawn + 0x9c, 0) && logged < 5) { logged++; rt_log("spawn point %08x: released the previous bot's claim so the next bot can use it", spawn); }
}

static int team_spawn_near(int team, const float *to, float *out);
static int crew_spawn(Bot *b, const int *cand, int n, const float *to);
static uint32_t choose_spawn(Bot *b)
{
    int cand[MAX_SPAWNS], n = 0; double now = rt_now();
    for (int i = 0; i < g_world.spawnCount; i++)
        if (g_world.spawns[i].enabled && g_world.spawns[i].team == b->team && g_world.spawns[i].id && !spawn_busy(i, now)) cand[n++] = i;
    if (!n) return 0;   /* never pass 0: the engine's own pick asserts when the team has no spawn */
    /* deploy at the team spawn nearest the bot's assigned flag (the director runs for bots that are
       waiting too); without an assignment, nearest the closest flag the team does not own */
    const float *to = NULL;
    if (b->aFlag >= 0 && b->aFlag < g_world.cpCount) to = g_world.cps[b->aFlag].pos;
    else {
        float c[3], bd = 1e30f;
        if (team_spawn_near(b->team, NULL, c))
            for (int f = 0; f < g_world.cpCount; f++) { CapturePoint *cp = &g_world.cps[f];
                if (cp->locked || cp->owner == b->team) continue;
                float d = dist2d(c, cp->pos); if (d < bd) { bd = d; to = cp->pos; } }
    }
    if (to) { int k = crew_spawn(b, cand, n, to); if (k >= 0) { g_lastSpawnIndex = k; return g_world.spawns[k].id; } }
    if (to) {
        int best = -1; float bestScore = 1e30f;
        for (int k = 0; k < n; k++) {
            SpawnPoint *s = &g_world.spawns[cand[k]]; if (!s->posValid) continue;
            float d = dist2d(s->pos, to) + randr(0, 25);
            if (d < bestScore) { bestScore = d; best = cand[k]; }
        }
        if (best >= 0) { g_lastSpawnIndex = best; return g_world.spawns[best].id; }
    }
    int k = cand[rt_rand() % (unsigned)n];
    g_lastSpawnIndex = k;
    return g_world.spawns[k].id;
}

/* ---------------------------------------------------------------- perception & combat */
static int los_clear(const float *eye, const float *target, float targetRadius)
{
    float dir[3] = {target[0] - eye[0], target[1] - eye[1], target[2] - eye[2]};
    float len = sqrtf(dir[0]*dir[0] + dir[1]*dir[1] + dir[2]*dir[2]);
    if (len < 0.5f) return 1;
    for (int k = 0; k < 3; k++) dir[k] /= len;
    float a[3] = {eye[0] + dir[0] * 0.6f, eye[1] + dir[1] * 0.6f, eye[2] + dir[2] * 0.6f}, h[3], n[3];
    if (!eng_ray(a, target, h, n)) return 1;
    return dist3(h, target) < targetRadius;   /* the ray stopped at (or on) the target itself */
}

static int friendly_in_line(Bot *b, const float *eye, const float *target)
{
    float d[3] = {target[0]-eye[0], target[1]-eye[1], target[2]-eye[2]}; float len = sqrtf(d[0]*d[0]+d[1]*d[1]+d[2]*d[2]);
    if (len < 1) return 0;
    for (int i = 0; i < g_world.obs.count; i++) {
        BC2ObservedPlayer *p = &g_world.obs.players[i];
        if ((int)p->team != b->team || p->pointer == b->player || !p->soldierValid || !p->transformValid) continue;
        float c[3] = {p->position[0], p->position[1] + 1.1f, p->position[2]};
        float t = ((c[0]-eye[0])*d[0] + (c[1]-eye[1])*d[1] + (c[2]-eye[2])*d[2]) / (len*len);
        if (t <= 0 || t >= 1) continue;
        float q[3] = {eye[0] + d[0]*t - c[0], eye[1] + d[1]*t - c[1], eye[2] + d[2]*t - c[2]};
        if (q[0]*q[0] + q[1]*q[1] + q[2]*q[2] < 1.0f) return 1;
    }
    return 0;
}

static float class_range(int cls) { return cls == CLS_RECON ? 300.0f : cls == CLS_MEDIC ? 165.0f : 145.0f; }

/* A peek over cover is useful only if the weapon also aims at the
   exposed part. Spend at most four probes per scan, including the lock. */
static float eye_height(const Bot *b){ return b->crouched ? 1.00f : 1.55f; }
static float sight_part(const float *eye,const float *pos,int *budget,int highFirst)
{
    for(int i=0;i<2 && *budget>0;i++){
        float height=(i^highFirst)?1.58f:1.20f;
        float pt[3]={pos[0],pos[1]+height,pos[2]};
        --*budget;
        if(los_clear(eye,pt,0.42f)) return height;
    }
    return 0;
}
static void reset_rifle_read(Bot *b,float health)
{
    b->dryBursts=0; b->burstPending=0; b->observedHealth=health;
    b->settleAt=0; b->checkLineAt=0; b->lineOpen=0;
    memcpy(b->firingOrigin,b->pos,12);
}
static void see_contact(Bot *b,const BC2ObservedPlayer *t,float height,double now)
{
    if(b->target!=t->pointer || b->targetId!=t->id || now-b->lastVisible>0.6){
        b->targetSince=now; b->aimErrAt=0; b->svAt=0;
        b->burstUntil=0; b->pauseUntil=0;
        reset_rifle_read(b,t->health);
    }
    /* Health loss is progress, never attributed to an individual shooter. */
    if(t->health<b->observedHealth-0.1f || dist2d(b->pos,b->firingOrigin)>3){
        b->dryBursts=0; b->burstPending=0;
        memcpy(b->firingOrigin,b->pos,12);
    } else if(b->burstPending && now>b->burstUntil+0.10){
        if(b->dryBursts<8) ++b->dryBursts;
        b->burstPending=0;
    }
    if(!b->visible || b->sightHeight!=height) b->checkLineAt=0;
    b->target=t->pointer; b->targetId=t->id; b->observedHealth=t->health;
    b->visible=1; b->lastVisible=now; b->sightHeight=height;
    memcpy(b->lastContact,t->position,12);
}
static float enemy_score(const Bot *b,const BC2ObservedPlayer *t,float d)
{
    float score=d;
    if(d<=8) return d*0.4f;
    if(b->aFlag>=0 && b->aFlag<g_world.cpCount){
        const CapturePoint *cp=&g_world.cps[b->aFlag];
        if(dist3(cp->pos,t->position)<(cp->isObj?5:12))
            score*=cp->isObj?0.46f:0.73f;
    }
    float x=b->pos[0]-t->position[0],z=b->pos[2]-t->position[2];
    if(x*t->forward[0]+z*t->forward[2]>d*0.88f) score*=0.78f;
    return score;
}
static void perceive(Bot *b,double now,const BC2ObservedPlayer *self)
{
    float eye[3]={self->position[0],self->position[1]+eye_height(b),self->position[2]};
    float range=b->scoped && !b->combatSlot ? 370.f : class_range(b->cls),lock=1e9f;
    int cur=b->target?world_find_player(b->target,b->targetId):-1, budget=4;
    if(cur>=0){
        BC2ObservedPlayer *t=&g_world.obs.players[cur];
        float d=dist3(t->position,self->position);
        if(!t->soldierValid || !t->transformValid || t->health<=0 || t->entry ||
           t->team<1 || (int)t->team>nteams() || (int)t->team==b->team || d>range*1.2f) cur=-1;
        else {
            float h=sight_part(eye,t->position,&budget,b->sightHeight>1.5f);
            if(h){ see_contact(b,t,h,now); lock=enemy_score(b,t,d)*0.75f; }
            else { b->visible=0; b->burstPending=0; b->burstUntil=0; if(now-b->lastVisible>2.5) cur=-1; }
        }
    }
    if(cur<0){ b->target=0; b->visible=0; }
    int order[BC2_OBSERVER_UNITS],n=0; float score[BC2_OBSERVER_UNITS];
    for(int i=0;i<g_world.obs.count && n<BC2_OBSERVER_UNITS;i++){
        BC2ObservedPlayer *t=&g_world.obs.players[i];
        if(i==cur || t->team<1 || (int)t->team>nteams() || (int)t->team==b->team ||
           !t->soldierValid || !t->transformValid || t->health<=0 || t->entry) continue;
        float d=dist3(t->position,self->position);
        if(d>range || (d>9 && fabsf(wrap_pi(heading_to(self->position,t->position)-heading_from_yaw(b->yaw)))>1.35f)) continue;
        float value=enemy_score(b,t,d);
        if(value>=lock) continue;
        int k=n++;
        while(k>0 && score[k-1]>value){ order[k]=order[k-1]; score[k]=score[k-1]; --k; }
        order[k]=i; score[k]=value;
    }
    /* Keep the highest priority candidate, rotate the remaining ray budget
       so enemies behind a wall cannot starve the open lane beside them. */
    for(int k=0;k<n && budget;k++){
        int index;
        if(budget<=2 && k==0 && n>1) index=(int)(b->scanCursor++%(unsigned)n);
        else index=k?1+(int)(b->scanCursor++%(unsigned)(n-1)):0;
        BC2ObservedPlayer *t=&g_world.obs.players[order[index]];
        float h=sight_part(eye,t->position,&budget,0);
        if(h){ see_contact(b,t,h,now); break; }
    }
}

/* Distinguish nearby protection from a target that just went behind
   a distant wall. Geometry may change as buildings are destroyed. */
static int line_clear(const float *a,const float *b);
enum { OPEN_GROUND, LOW_COVER, CORNER_COVER, HIDE_ONLY };
static int shelter_shape(NavRayFn ray,const float *p,const float *threat)
{
    float low[3]={p[0],p[1]+1.0f,p[2]},high[3]={p[0],p[1]+1.55f,p[2]},hit[3],normal[3];
    if(!ray(low,threat,hit,normal) || dist3(low,hit)>2.8f || dist3(low,hit)<0.12f) return OPEN_GROUND;
    if(!ray(high,threat,hit,normal) || dist3(hit,threat)<0.42f) return LOW_COVER;
    return dist3(high,hit)<3.0f ? HIDE_ONLY : OPEN_GROUND;
}
static int occupied_cover(const Bot *b,const float *p,double now)
{
    for(int j=0;j<MAX_BOTS;j++){
        const Bot *o=&g_bots[j];
        if(o==b || !o->used || o->state!=BS_ALIVE || o->team!=b->team) continue;
        if(dist3(o->pos,p)<1.35f || (o->coverUntil>now && (dist3(o->coverPoint,p)<1.6f ||
            (o->shelter==CORNER_COVER && dist3(o->peekPoint,p)<1.3f)))) return 1;
    }
    return 0;
}
static int corner_peek(Bot *b,const float *p,const float *threat,double now,float *peek)
{
    float hd=heading_to(p,threat);
    float side=rt_randf()<0.5f?1:-1;
    for(int n=0;n<2;n++,side=-side){
        float wish[3]={p[0]+side*1.55f*cosf(hd),p[1],p[2]-side*1.55f*sinf(hd)};
        if(!navg_snap(wish,peek) || dist2d(peek,wish)>0.65f || fabsf(peek[1]-p[1])>0.5f ||
           occupied_cover(b,peek,now)) continue;
        float eye[3]={peek[0],peek[1]+1.55f,peek[2]};
        if(los_clear(eye,threat,0.42f) && !friendly_in_line(b,eye,threat) && line_clear(p,peek)) return 1;
    }
    return 0;
}
static int combat_cover(Bot *b,double now,int stay,int urgent)
{
    float enemy[3]={b->lastContact[0],b->lastContact[1]+b->sightHeight,b->lastContact[2]};
    float hd=heading_to(b->pos,enemy), side=rt_randf()<0.5f?1:-1;
    static const float angles[]={0,1.32f,-1.32f,2.25f,-2.25f,PI};
    float best=1e6f;
    int kind=OPEN_GROUND;
    for(int i=0;i<(stay?1:6);i++){
        float p[3],peek[3];
        if(!i) memcpy(p,b->pos,12);
        else {
            float a=hd+angles[i]*side, r=i<3?2.6f:3.8f;
            float wish[3]={b->pos[0]+sinf(a)*r,b->pos[1],b->pos[2]+cosf(a)*r};
            if(!navg_snap(wish,p) || dist2d(wish,p)>1 || fabsf(p[1]-b->pos[1])>1.25f ||
               occupied_cover(b,p,now)) continue;
        }
        int shape=shelter_shape(eng_ray,p,enemy);
        if(!shape || (i && (!navg_direct_foot(b->pos,p) || !line_clear(b->pos,p)))) continue;
        if(shape==HIDE_ONLY && !stay && corner_peek(b,p,enemy,now,peek)) shape=CORNER_COVER;
        if(shape==HIDE_ONLY && !urgent) continue;
        float cost=dist3(p,b->pos)+(shape==HIDE_ONLY?5.0f:shape==CORNER_COVER?0.8f:0);
        if(cost>=best) continue;
        kind=shape; best=cost;
        memcpy(b->coverPoint,p,12);
        memcpy(b->peekPoint,shape==CORNER_COVER?peek:p,12);
        if(cost<0.1f) break;
    }
    if(!kind) return 0;
    b->shelter=kind; b->coverEnemy=b->target; memcpy(b->threatPoint,enemy,12);
    b->peeking=b->returns=0; b->peekAt=0; b->checkHideAt=now+0.32;
    b->coverHitAt=b->hurtUntil;
    b->coverUntil=now+(kind==HIDE_ONLY?2.4:randr(3.0f,4.4f));
    if(now<b->reloadUntil) b->coverUntil=fmax(b->coverUntil,b->reloadUntil+0.9);
    if(g_cfg.verbose) rt_log("cover: %s chose %s, %.1f m",b->name,
        kind==LOW_COVER?"low cover":kind==CORNER_COVER?"corner":"retreat",dist2d(b->pos,b->coverPoint));
    return 1;
}
static void leave_shelter(Bot *b,double now)
{
    b->shelter=0; b->coverUntil=0;
    b->coverCheckAt=now+randr(2.0f,3.6f);
    b->exposedAt=now;
}
/* A short hide, one peek and at most one return under renewed fire. */
static int use_shelter(Bot *b,double now,int *moving,float *heading,int *duck)
{
    if(b->shelter){
        if(now>=b->coverUntil || (b->visible && b->target!=b->coverEnemy) ||
           (b->visible && dist3(b->lastContact,b->threatPoint)>6)){
            leave_shelter(b,now); return 0;
        }
        if(now>=b->checkHideAt){
            b->checkHideAt=now+0.34;
            int shape=shelter_shape(eng_ray,b->coverPoint,b->threatPoint);
            if(!shape || (b->shelter==LOW_COVER && shape!=LOW_COVER) ||
               (b->shelter==CORNER_COVER && (!line_clear(b->coverPoint,b->peekPoint) ||
                occupied_cover(b,b->peekPoint,now)))){ leave_shelter(b,now); return 0; }
        }
        if(!b->peeking) b->coverHitAt=b->hurtUntil;
        if(b->peeking && (b->hurtUntil>b->coverHitAt || now<b->reloadUntil)){
            if(b->returns){ leave_shelter(b,now); return 0; }
            b->returns++; b->peeking=0; b->peekAt=0; b->coverHitAt=b->hurtUntil;
        }
        if(!b->peeking && dist3(b->pos,b->coverPoint)<0.60f){
            if(!b->peekAt) b->peekAt=now+randr(0.40f,0.88f);
            if(now>=b->peekAt && now>=b->reloadUntil && now>=b->hurtUntil-0.55){
                if(b->shelter==HIDE_ONLY){ leave_shelter(b,now); return 0; }
                b->peeking=1; b->perceiveAt=0; b->checkLineAt=0;
                b->peekAt=now+randr(1.15f,1.80f);
            }
        }
        if(b->peeking && now>=b->peekAt){ leave_shelter(b,now); return 0; }
    }
    const float *goal=(b->shelter && b->peeking)?b->peekPoint:b->coverPoint;
    *moving=dist2d(b->pos,goal)>(b->shelter?0.52f:0.90f);
    if(*moving) *heading=heading_to(b->pos,goal);
    *duck=b->shelter && !b->peeking && !*moving;
    return 1;
}
static float skill_error(void) { return (g_cfg.difficulty <= 1 ? 0.05f : g_cfg.difficulty == 2 ? 0.026f : 0.014f) * g_cfg.aimSkill; }   /* 1.2: tighter */
static float reaction_time(void) { return g_cfg.difficulty <= 1 ? 0.5f : g_cfg.difficulty == 2 ? 0.3f : 0.18f; }

static void press(Bot *b, int action) { b->pulse[action] = 2; }

/* ---------------------------------------------------------------- objectives
   Team objective director, ported from AltBotMod V20 (director_policy.h, bm_director_update) and adapted
   to BC2 Conquest. Flags come first:
   - every second each team's bots get a job: ATTACK a flag the team does not own, DEFEND an owned flag
     that is being taken, GUARD a front-line flag (a small share only), or PATROL when the team owns all;
   - attacks go to the flags nearest the team's spawns first, in groups (GroupSize), and roll forward to
     the next flags as flags fall; a flag the team just lost is retaken first;
   - an attack stays committed while the bot gets closer (45 s) and while it is capturing; a bot that sat
     on a flag 25 s without capturing, or got stuck on the way, is sent elsewhere;
   - a captured flag releases its attackers at once, so nobody idles on a flag or at the deployment. */
enum { OBJ_NONE, OBJ_ATTACK, OBJ_GUARD, OBJ_PATROL, OBJ_DEFEND };
enum { VR_NONE, VR_DRIVER, VR_PASSENGER, VR_GUNNER };   /* VR_GUNNER: a stationary weapon (1.5) */
static const char *role_name(int r) { static const char *n[] = {"none", "attack", "guard", "patrol", "defend"}; return r >= 0 && r < 5 ? n[r] : "?"; }
static double g_directorAt;
static double g_vgFire[5]; static int g_vgKill[5];   /* 1.8.4: vehicle guns per minute (see vehicle_shoot) */
static int g_atFired[2];   /* 1.8.3: rockets / 40 mm fired since the last minute summary */
static int enemy_vehicle_count(int team);
static uint32_t g_cpEntity[MAX_CPS]; static int g_cpPrevOwner[MAX_CPS]; static double g_cpLostAt[3][MAX_CPS];
static double cpThreatUntil[3][MAX_CPS];
static int g_cpEnemyNear[3][MAX_CPS];   /* [team][flag]: enemies of that team near the flag */
static float g_cpProg[MAX_CPS]; static double g_cpProgAt[MAX_CPS];   /* capture bar and when it last moved */
static float g_cpReach[MAX_CPS]; static double g_cpIdleSince[MAX_CPS];

static int cp_capturable(const CapturePoint *cp) { return !cp->locked; }   /* locked = the two main bases */
static int cp_recent_loss(int team, int f, double now) { return now - g_cpLostAt[team][f] < 120; }

static void assign(Bot *b, int f, int role, double now)
{
    if (b->aFlag != f || b->aRole != role) {
        if (g_cfg.verbose && f >= 0) rt_log("director: %s t%d -> %s %s", b->name, b->team, role_name(role), g_world.cps[f].name);
        if (b->aFlag!=f && f>=0 && !g_world.cps[f].isObj) {
            b->vehZoneAt=b->vehParkAt=0;
            if (b->tankOrderFlag>=0 && b->tankOrderFlag!=f) b->tankOrderUntil=0;
            if (!b->vehRole) {
                b->haveGoal=b->holding=b->viaOn=b->owOn=0;
                b->detourUntil=b->islandUntil=0;
                b->pathLen=0; b->pathAt=0;
            }
        }
        b->aFlag = f; b->aRole = role; b->aAssignedAt = now; b->aArrivedAt = 0; b->aProgressAt = now; b->aDist = 1e30f;
    }
}

typedef struct SquadOrder {
    uint32_t level,objective,issuer,id;
} SquadOrder;
static SquadOrder squadOrders[5][24];

static int squad_number(uint32_t player)
{
    uint32_t squad;
    return player && eng_u32(player+PL_SQUAD,&squad) && squad<24 ? (int)squad : -1;
}
static int ordered_flag(const Bot *b)
{
    if (b->team<1 || b->team>4 || !b->player) return -1;
    int squad=squad_number(b->player);
    if (b->ridingPlayer && b->vehicle && b->rideLevel==g_world.levelSerial &&
        eng_player_controlled(b->ridingPlayer)==b->vehicle) {
        int rider=world_find_player(b->ridingPlayer,b->rideId);
        if (rider>=0 && !g_world.obs.players[rider].isAI && g_world.obs.players[rider].team==(unsigned)b->team) {
            int passengerSquad=squad_number(b->ridingPlayer);
            if (passengerSquad>=0 && squadOrders[b->team][passengerSquad].issuer) squad=passengerSquad;
        }
    }
    if (squad<0) return -1;
    SquadOrder *o=&squadOrders[b->team][squad];
    if (!o->issuer || o->level!=g_world.levelSerial) return -1;
    int i=world_find_player(o->issuer,o->id);
    if (i<0 || g_world.obs.players[i].isAI || g_world.obs.players[i].team!=(unsigned)b->team ||
        squad_number(o->issuer)!=squad) {o->issuer=0; return -1;}
    for (int f=0;f<g_world.cpCount;++f)
        if (g_world.cps[f].entity==o->objective && cp_capturable(&g_world.cps[f])) return f;
    o->issuer=0;
    return -1;
}
static void issue_objective(const BC2ObservedPlayer *p,int f,double now)
{
    int squad=squad_number(p->pointer);
    if (squad<0 || p->team<1 || p->team>4 || f<0 || f>=g_world.cpCount) return;
    CapturePoint *cp=&g_world.cps[f];
    if (!cp_capturable(cp)) return;
    SquadOrder *o=&squadOrders[p->team][squad];
    if (o->issuer==p->pointer && o->id==p->id && o->level==g_world.levelSerial && o->objective==cp->entity) return;
    *o=(SquadOrder){g_world.levelSerial,cp->entity,p->pointer,p->id};
    int acknowledged=0;
    for (int i=0;i<MAX_BOTS;++i) {
        Bot *b=&g_bots[i];
        if (!b->used || b->team!=(int)p->team || squad_number(b->player)!=squad) continue;
        if (b->aFlag!=f) {
            b->haveGoal=0;b->pathAt=0;b->pathLen=0;b->routeWaitSince=0;b->retargetAt=0;
        }
        assign(b,f,cp->owner==b->team?OBJ_DEFEND:OBJ_ATTACK,now);
        if (!acknowledged && g_cfg.botChat) {
            char line[96];snprintf(line,sizeof line,"%s %s. On our way.",cp->owner==b->team?"Defending":"Taking",cp->name);
            acknowledged=eng_send_chat(p->pointer,b->name,line,0);
        }
    }
    g_directorAt=0;
    rt_log("squad order: player %u team %u squad %d marked %s",p->id,p->team,squad,cp->name);
}

/* where a bot that is not on the field will appear: the team spawn nearest its flag, else the team's centre */
static int team_spawn_near(int team, const float *to, float *out)
{
    float best = 1e30f; int found = 0, any = 0; float sum[3] = {0, 0, 0};
    for (int i = 0; i < g_world.spawnCount; i++) {
        SpawnPoint *s = &g_world.spawns[i];
        if (!s->enabled || s->team != team || !s->posValid) continue;
        sum[0] += s->pos[0]; sum[1] += s->pos[1]; sum[2] += s->pos[2]; any++;
        if (to) { float d = dist2d(s->pos, to); if (d < best) { best = d; memcpy(out, s->pos, 12); found = 1; } }
    }
    if (!found && any) { out[0] = sum[0] / any; out[1] = sum[1] / any; out[2] = sum[2] / any; found = 1; }
    return found;
}

static void director_update(double now)
{
    int nf = g_world.cpCount < MAX_CPS ? g_world.cpCount : MAX_CPS;
    /* Evidence comes from the next observed interaction state, never the request. */
    static struct {unsigned level; uint32_t ent; int armed;} observed[MAX_CPS];
    for(int f=0; f<nf; f++){
        CapturePoint *c=&g_world.cps[f];
        if(!c->isObj) continue;
        if(observed[f].level!=g_world.levelSerial || observed[f].ent!=c->armEnt || observed[f].armed!=c->armed)
            g_directorAt=now;
        observed[f].level=g_world.levelSerial;observed[f].ent=c->armEnt;observed[f].armed=c->armed;
    }
    /* ownership history: who lost what, when */
    for (int f = 0; f < nf; f++) {
        CapturePoint *cp = &g_world.cps[f];
        if (g_cpEntity[f] != cp->entity) { cpThreatUntil[1][f]=cpThreatUntil[2][f]=0; g_cpEntity[f] = cp->entity; g_cpPrevOwner[f] = cp->owner; g_cpLostAt[1][f] = g_cpLostAt[2][f] = -1e9; g_cpReach[f] = 0; g_cpIdleSince[f] = 0; }
        else if (cp->owner != g_cpPrevOwner[f]) {
            int was = g_cpPrevOwner[f];
            cpThreatUntil[1][f]=cpThreatUntil[2][f]=0; g_directorAt=now;
            if (was >= 1 && was <= 2) g_cpLostAt[was][f] = now;
            rt_log("flags: %s is now %s", cp->name, cp->owner ? (cp->owner == 1 ? "team 1's" : "team 2's") : "neutral");
            g_cpPrevOwner[f] = cp->owner;
        }
    }
    for (int f = 0; f < nf; f++) {
        float pr = g_world.cps[f].progress;
        if (fabsf(pr - g_cpProg[f]) > 0.001f) { g_cpProg[f] = pr; g_cpProgAt[f] = now; }
    }
    if (now < g_directorAt || !nf) return;
    g_directorAt = now + 1.0;
    /* 1.8.3: anti-vehicle fire per minute (the per-shot lines stop after 16) */
    { static double sumAt; if (!sumAt) sumAt = now + 60;
      if (now >= sumAt) { sumAt = now + 60;
          if (g_atFired[0] || g_atFired[1]) rt_log("combat: last minute %d rocket(s) and %d 40 mm grenade(s) fired at enemy vehicles; crewed enemy vehicles: team 1 faces %d, team 2 faces %d",
                                                   g_atFired[0], g_atFired[1], enemy_vehicle_count(1), enemy_vehicle_count(2));
          g_atFired[0] = g_atFired[1] = 0;
          if (g_vgFire[0] + g_vgFire[1] + g_vgFire[2] + g_vgFire[3] + g_vgFire[4] > 1)
              rt_log("combat: last minute vehicle guns firing (s) / soldiers killed - main guns %.0f/%d, machine guns aimed %.0f/%d, machine guns firing where they look %.0f/%d, stationary guns %.0f/%d, helicopters %.0f/%d",
                     g_vgFire[0], g_vgKill[0], g_vgFire[1], g_vgKill[1], g_vgFire[2], g_vgKill[2], g_vgFire[3], g_vgKill[3], g_vgFire[4], g_vgKill[4]);
          memset(g_vgFire, 0, sizeof g_vgFire); memset(g_vgKill, 0, sizeof g_vgKill); } }
    /* 1.8.4: when an M-COM is armed, where are its defenders? (live diagnosis for defusing) */
    { static int wasArmed[MAX_CPS];
      for (int f = 0; f < nf && f < MAX_CPS; f++) { CapturePoint *cp = &g_world.cps[f]; int a = cp->isObj && cp->armed;
          if (a && !wasArmed[f]) { int n15 = 0, n40 = 0, n100 = 0, alive = 0, assigned = 0; float best = 1e9f;
              for (int i = 0; i < MAX_BOTS; i++) { Bot *b = &g_bots[i]; if (!b->used || b->team != cp->owner) continue; if (b->aFlag == f) assigned++;
                  if (b->state != BS_ALIVE) continue; alive++; float d = dist2d(b->pos, cp->pos); best = fminf(best, d); n15 += d < 15; n40 += d < 40; n100 += d < 100; }
              rt_log("objectives: %s armed - defenders alive %d, assigned to it %d, within 15/40/100 m: %d/%d/%d, nearest %.0f m", cp->name, alive, assigned, n15, n40, n100, best);
#ifdef PHX_HARNESS
              for (int i = 0; i < MAX_BOTS; i++) { Bot *b = &g_bots[i]; if (!b->used || b->team != cp->owner || b->state != BS_ALIVE) continue;
                  rt_log("   def %s role %d flag %d at (%.0f,%.0f) %.0f m, target %s, veh %d, assigned %.0f s ago, alive %.0f s, goal (%.0f,%.0f) have %d", b->name, b->aRole, b->aFlag, b->pos[0], b->pos[2], dist2d(b->pos, cp->pos), b->target ? "yes" : "no", b->vehRole, now - b->aAssignedAt, now - b->stateSince, b->goal[0], b->goal[2], b->haveGoal); }
#endif
          }
#ifdef PHX_HARNESS
          if (a && getenv("ARMDBG")) { static double at; if (now > at) { at = now + 3; int n15 = 0, n40 = 0, n100 = 0, att15 = 0;
              for (int i = 0; i < MAX_BOTS; i++) { Bot *b = &g_bots[i]; if (!b->used || b->state != BS_ALIVE) continue; float d = dist2d(b->pos, cp->pos);
                  if (b->team == cp->owner) { n15 += d < 15; n40 += d < 40; n100 += d < 100; } else att15 += d < 25; }
              rt_log("ARMDBG %s armed %.0f s: defenders within 15/40/100: %d/%d/%d, attackers within 25: %d", cp->name, now - cp->armedAt, n15, n40, n100, att15); } }
#endif
          wasArmed[f] = a; } }
    memset(g_cpEnemyNear, 0, sizeof g_cpEnemyNear);
    for (int i = 0; i < g_world.obs.count; i++) {
        BC2ObservedPlayer *p = &g_world.obs.players[i];
        if (p->team < 1 || p->team > 2 || !p->soldierValid || !p->transformValid || p->health <= 0) continue;
        for (int f = 0; f < nf; f++) {
            if (dist2d(p->position, g_world.cps[f].pos) < g_world.cps[f].radius + 30) g_cpEnemyNear[3 - p->team][f]++;
            /* Rush: an attacker at the M-COM (it may be arming it - the defenders go to defuse) */
            if (g_world.cps[f].isObj && (int)p->team != g_world.cps[f].owner && dist2d(p->position, g_world.cps[f].pos) < 5) g_world.cps[f].enemyNearAt = now;
        }
    }
    for (int team = 1; team <= 2; team++) {
        int units[MAX_BOTS], nu = 0; float upos[MAX_BOTS][3]; int alive[MAX_BOTS];
        for (int i = 0; i < MAX_BOTS; i++) {
            Bot *b = &g_bots[i];
            if (!b->used || b->team != team) continue;
            int mark=ordered_flag(b);
            if (mark>=0) {assign(b,mark,g_world.cps[mark].owner==team?OBJ_DEFEND:OBJ_ATTACK,now); continue;}
            int k = nu++; units[k] = i; alive[k] = b->state == BS_ALIVE;
            if (alive[k]) memcpy(upos[k], b->pos, 12);
            else if (!team_spawn_near(team, b->aFlag >= 0 && b->aFlag < nf ? g_world.cps[b->aFlag].pos : NULL, upos[k])) memcpy(upos[k], b->pos, 12);
            if (b->avoidCp >= 0 && now > b->avoidUntil) b->avoidCp = -1;
        }
        if (!nu) continue;
        /* the team's hostile flags, nearest to its spawns (the front) first */
        int hostile[MAX_CPS], nh = 0; float front[MAX_CPS];
        for (int f = 0; f < nf; f++) {
            CapturePoint *cp = &g_world.cps[f];
            float sp[3]; front[f] = team_spawn_near(team, cp->pos, sp) ? dist2d(sp, cp->pos) : 0;
            if (cp_capturable(cp) && cp->owner != team) {
                float r = front[f] - (cp_recent_loss(team, f, now) ? 150.0f : 0) - (cp->owner == 0 ? 40.0f : 0);
                int k = nh++; while (k > 0 && front[hostile[k-1]] - (cp_recent_loss(team, hostile[k-1], now) ? 150.0f : 0) - (g_world.cps[hostile[k-1]].owner == 0 ? 40.0f : 0) > r) { hostile[k] = hostile[k-1]; k--; }
                hostile[k] = f;
            }
        }
        int groupSize = g_cfg.groupSize > 0 ? g_cfg.groupSize : 4;
        int groups = (nu + groupSize - 1) / groupSize; if (groups < 1) groups = 1; if (groups > nh) groups = nh;
        int active[MAX_CPS] = {0}; for (int k = 0; k < groups; k++) active[hostile[k]] = 1;
        int counts[MAX_CPS] = {0}, guards[MAX_CPS] = {0}; unsigned char used[MAX_BOTS] = {0};
        int share = groups ? (nu + groups - 1) / groups + 1 : nu;

        /* Reserve one runner per live crate before selecting backups. A dead bot
           cannot consume the defuse slot. Retain a runner already holding use. */
        if(g_cfg.objectives && (g_world.mode==MODE_RUSH || g_world.mode==MODE_SQRUSH)){
            for(int k=0;k<nu;k++)g_bots[units[k]].rushUntilJob=0;
            int foot=0,live=0;
            for(int k=0;k<nu;k++)if(alive[k]&&!g_bots[units[k]].vehRole)foot++;
            for(int f=0;f<nf;f++){
                CapturePoint *c=&g_world.cps[f];
                if(c->isObj && !c->locked && c->owner!=team && !c->armed && c->armEnt)live++;
            }
            int slots=assault_slots(g_world.mode==MODE_RUSH,foot,live);
            int rescue=g_world.mode==MODE_RUSH?4:2;
            for(int rank=1;rank<=slots || rank<=rescue;rank++) for(int f=0;f<nf;f++){
                CapturePoint *c=&g_world.cps[f];int def=c->owner==team;
                if((rank>(def?rescue:slots)) || !c->isObj || c->locked || (def ? (!c->armed || !c->disarmEnt) : (c->armed || !c->armEnt)))continue;
                int best=-1;float cost=1e9f;
                for(int k=0;k<nu;k++){
                    Bot *x=&g_bots[units[k]];
                    if(used[k]||!alive[k]||x->vehRole||now<x->armBlockUntil)continue;
                    float v=dist2d(upos[k],c->pos)+2*fabsf(upos[k][1]-c->pos[1]);
                    if(x->aFlag==f && x->armStart>0 && now-x->useAt<0.4)v-=500;
                    else if(x->aFlag==f && v>5)v-=3;
                    if(x->avoidCp==f && v>5)v+=40;
                    if(!def && x->hasAT && x->rockets>0 && x->armStart<=0 && v>6)v+=x->atOn?100:24;
                    if(v<cost){best=k;cost=v;}
                }
                if(best<0)continue;
                Bot *x=&g_bots[units[best]];
                if(x->aFlag!=f){x->viaOn=x->owOn=x->haveGoal=0;x->goalCp=-1;}
                assign(x,f,def?OBJ_DEFEND:OBJ_ATTACK,now);
                x->rushUntilJob=now+1.5;x->rushSlot=rank;
                used[best]=1;counts[f]++;if(def)guards[f]++;
            }
        }
        /* 1. defend owned flags that are being taken: nearest bots, about one more than the attackers */
        int defenceOrder[MAX_CPS], priority[MAX_CPS], nd=0, liveCount=0;
        for (int k=0;k<nu;k++) liveCount+=alive[k];
        int available=nh ? (liveCount+1)/2 : liveCount;
        for (int f=0;f<nf;f++) {
            CapturePoint *cp=&g_world.cps[f];
            if (!cp_capturable(cp) || cp->owner!=team) continue;
            int contested=cp->attacker && cp->attacker!=team;
            int enemyCount=g_cpEnemyNear[team][f];
            if (!cp->isObj && (contested || enemyCount)) cpThreatUntil[team][f]=now+6;
            if (!(contested || enemyCount || (cp->isObj && cp->armed) ||
                  (!cp->isObj && now<cpThreatUntil[team][f]))) continue;
            priority[f]=cp->isObj ? 1000 : contested*100+enemyCount;
            int j=nd++;
            while(j && priority[defenceOrder[j-1]]<priority[f]) {
                defenceOrder[j]=defenceOrder[j-1]; j--;
            }
            defenceOrder[j]=f;
        }
        for(int di=0;di<nd;di++){
            int f=defenceOrder[di];
            CapturePoint *cp=&g_world.cps[f];
            int armedObj=cp->isObj && cp->armed;
            /* 0.7.2 pulled up to 6 bots from 160 m - "everyone ran back". Now 2-4 of the nearest, within 90 m. */
            int want = g_cpEnemyNear[team][f] + 1; if (want < 2) want = 2; if (want > 4) want = 4; if (armedObj && want < 6) want = 6;
            /* 1.8.4 Rush: attackers at an M-COM pull more of its defenders, from further (harness: the M-COM's guards were
               wiped out one by one and it was armed with nobody within 100 m) */
            if (cp->isObj && !armedObj) { want = g_cpEnemyNear[team][f] * 3 / 2 + 2; if (want > 8) want = 8; }
            if (want > nu - (nh ? 1 : 0)) want = nu - (nh ? 1 : 0);
            if (!cp->isObj) {
                if (!g_cpEnemyNear[team][f] && !(cp->attacker && cp->attacker!=team)) want=1;
                if (want>available) want=available;
            }
            for (int k = 0; k < nu && guards[f] < want; k++) { Bot *b = &g_bots[units[k]];
                if (!used[k] && !armedObj && (cp->isObj || alive[k]) && b->aFlag == f && (b->aRole == OBJ_DEFEND || b->aRole == OBJ_GUARD) && b->avoidCp != f) { used[k] = 1; guards[f]++; counts[f]++; if (b->aRole != OBJ_DEFEND) assign(b, f, OBJ_DEFEND, now); } }
            while (guards[f] < want) {
                int best = -1; float bd = armedObj ? 400 : cp->isObj ? 250 : (cp->attacker && cp->attacker!=team) ? 220 : 90;
                for (int k = 0; k < nu; k++) { Bot *b = &g_bots[units[k]];
                    if (used[k] || !alive[k] || b->avoidCp == f) continue;
                    float d = dist2d(upos[k], cp->pos); if (d < bd) { bd = d; best = k; } }
                if (best < 0) break;
                assign(&g_bots[units[best]], f, OBJ_DEFEND, now); used[best] = 1; guards[f]++; counts[f]++;
            }
            if (!cp->isObj) available-=guards[f];
        }
        /* 2. a few guards on front-line flags, rotated every 90 s. GuardEvery=0 (auto): a share that grows with
           the flags held - one bot in nine per owned flag (10 bots, 2 of 3 flags held: 2 guards). */
        int owned = 0, capt = 0;
        for (int f = 0; f < nf; f++) if (cp_capturable(&g_world.cps[f])) { capt++; if (g_world.cps[f].owner == team) owned++; }
        int budget = g_cfg.guardEvery > 0 ? nu / g_cfg.guardEvery : g_cfg.guardEvery < 0 || !capt ? 0 : (nu * owned) / (capt * 3);
        if (nh && budget > nu - 1) budget = nu - 1;
        /* Rush defenders (1.5): everyone guards the M-COMs, spread evenly */
        int rushDef = !nh && nf && g_world.cps[0].isObj && g_world.cps[0].owner == team, gcap = rushDef ? (nu + nf - 1) / nf + 1 : 2;
        if (rushDef) budget = nu;
        else if (nh && !g_world.cps[hostile[0]].isObj) {
            if (!g_cfg.guardEvery) budget=0;
            if (budget>available) budget=available;
        }
        for (int k = 0; k < nu && budget > 0; k++) { Bot *b = &g_bots[units[k]]; int f = b->aFlag;
            if (used[k] || b->aRole != OBJ_GUARD || f < 0 || f >= nf || g_world.cps[f].owner != team || b->avoidCp == f || guards[f] >= gcap || now - b->aAssignedAt > (rushDef ? 240 : 90) || (b->vehRole == VR_DRIVER && !rushDef)) continue;
            used[k] = 1; guards[f]++; counts[f]++; budget--; }
        while (budget > 0 && (nh || rushDef)) {
            int bk = -1, bf = -1; float score = 1e30f;
            for (int f = 0; f < nf; f++) {
                CapturePoint *cp = &g_world.cps[f];
                if (!cp_capturable(cp) || cp->owner != team || guards[f] >= gcap) continue;
                float toHostile = 1e30f; for (int h = 0; h < nh; h++) toHostile = fminf(toHostile, dist2d(cp->pos, g_world.cps[hostile[h]].pos));
                if (toHostile > 260 && !rushDef) continue;   /* only the front line */
                for (int k = 0; k < nu; k++) { Bot *b = &g_bots[units[k]];
                    if (used[k] || !alive[k] || b->avoidCp == f || (b->aRole == OBJ_GUARD && b->aFlag == f)) continue;   /* a released guard moves on */
                    if (b->vehRole == VR_DRIVER && !rushDef) continue;   /* 1.7.9: a driver is not parked on a held flag as a guard */
                    float d = dist2d(upos[k], cp->pos); if (d > 110 && !rushDef) continue;
                    float v = rushDef ? d + guards[f] * 300.0f : d - (guards[f] ? 250 : 0); if (v < score) { score = v; bk = k; bf = f; } }
            }
            if (bk < 0) break;
            assign(&g_bots[units[bk]], bf, OBJ_GUARD, now); used[bk] = 1; guards[bf]++; counts[bf]++; budget--;
        }
        /* 3. keep committed attacks that are getting somewhere */
        for (int k = 0; k < nu; k++) {
            Bot *b = &g_bots[units[k]]; int f = b->aFlag;
            if (used[k] || f < 0 || f >= nf || b->avoidCp == f) continue;
            CapturePoint *cp = &g_world.cps[f];
            if (nh && b->aRole == OBJ_ATTACK && cp_capturable(cp) && cp->owner != team) {
                float d = dist2d(upos[k], cp->pos);
                if (!alive[k]) b->aProgressAt = now;   /* respawning near it */
                else if (d < b->aDist - 10) { b->aDist = d; b->aProgressAt = now; }
                if (d < cp->radius + 10) { if (!b->aArrivedAt) b->aArrivedAt = now; } else b->aArrivedAt = 0;
                /* at the flag, stay until it falls: the capture bar is moving, someone is capturing, or enemies
                   contest it. 0.7 released a bot 25 s after it arrived unless the flag's attacker field was set -
                   which BC2 leaves at 0 while a NEUTRAL flag is taken, so bots walked off half-captured flags. */
                int capturing = cp->attacker == team || g_cpEnemyNear[team][f] > 0 || now - g_cpProgAt[f] < 15;
                int keep = b->aArrivedAt ? (capturing || now - b->aArrivedAt < 60) : now - b->aProgressAt < 45;
                if (b->aArrivedAt && counts[f] >= share && capturing) keep = 2;   /* already on it: never pulled off by the share */
                if ((counts[f] < share || keep == 2) && (nh == 1 || keep)) { used[k] = 1; counts[f]++; }
            } else if (!nh && b->aRole == OBJ_PATROL && cp->owner == team) {
                if (dist2d(upos[k], cp->pos) < cp->radius + 10) { if (!b->aArrivedAt) b->aArrivedAt = now; if (now - b->aArrivedAt < 8) { used[k] = 1; counts[f]++; } }
                else { b->aArrivedAt = 0; used[k] = 1; counts[f]++; }
            }
        }
        /* 4. everyone else: spread over the uncovered front flags first, then reinforce */
        for (int turn = 0; turn < nu; turn++) {
            int k = (turn + (int)now) % nu;
            if (used[k]) continue;
            Bot *b = &g_bots[units[k]]; int prev = b->aFlag, best = -1; float score = 1e30f;
            int candidates = nh ? groups : nf, uncovered = 0;
            if (nh) for (int f = 0; f < nf; f++) if (active[f] && !counts[f] && b->avoidCp != f && (candidates == 1 || f != prev)) uncovered = 1;
            for (int f = 0; f < nf; f++) {
                CapturePoint *cp = &g_world.cps[f];
                if (!cp_capturable(cp)) continue;
                if ((nh && !active[f]) || b->avoidCp == f || (candidates > 1 && f == prev && b->aRole == OBJ_ATTACK) || (uncovered && counts[f]) || (nh && counts[f] >= share)) continue;
                if (!nh && cp->owner != team) continue;
                int retake = nh && cp_recent_loss(team, f, now);
                float v = dist2d(upos[k], cp->pos) + counts[f] * (retake ? 700.0f : 1400.0f);
                if (nh && g_cpEnemyNear[team][f]) v -= 350;
                if (nh && cp->owner == 0) v -= 250;
                if (retake) v -= 600;
                if (!nh && f == prev) v += 2000;   /* patrol: move on to another flag */
                if (v < score) { score = v; best = f; }
            }
            if (best < 0 && nh) for (int h = 0; h < nh; h++) if (b->avoidCp != hostile[h]) { best = hostile[h]; break; }   /* never idle */
            if (best < 0) for (int f = 0; f < nf; f++) if (g_world.cps[f].owner == team && cp_capturable(&g_world.cps[f]) && b->avoidCp != f) {
                float v = dist2d(upos[k], g_world.cps[f].pos) + counts[f] * 1400.0f; if (v < score) { score = v; best = f; } }
            assign(b, best, best < 0 ? OBJ_NONE : g_world.cps[best].owner != team ? OBJ_ATTACK : OBJ_PATROL, now);
            if (best >= 0) { counts[best]++; if (best == prev && !nh) b->aArrivedAt = now; }
        }
    }
    static double logAt;
    if (now > logAt) {
        logAt = now + 30;
        for (int team = 1; team <= 2; team++) {
            char line[300]; int u = 0; line[0] = 0;
            for (int f = 0; f < nf; f++) {
                int a = 0, d = 0, g = 0, p = 0;
                for (int i = 0; i < MAX_BOTS; i++) { Bot *b = &g_bots[i]; if (!b->used || b->team != team || b->aFlag != f) continue;
                    if (b->aRole == OBJ_ATTACK) a++; else if (b->aRole == OBJ_DEFEND) d++; else if (b->aRole == OBJ_GUARD) g++; else if (b->aRole == OBJ_PATROL) p++; }
                if (a + d + g + p) u += snprintf(line + u, sizeof line - u, " %s:%s%d%s", g_world.cps[f].name, a ? "attack " : d ? "defend " : g ? "guard " : "patrol ", a + d + g + p,
                                                 (a && (d || g || p)) ? "+" : "");
            }
            rt_log("director: team %d%s", team, u ? line : " no assignments");
        }
    }
}

#ifdef PHX_HARNESS
/* Exercise the director through ownership and attacker changes on the same flags. */
int conquest_rotation_test(void)
{
    g_cfg.guardEvery=0;
    g_world.cpCount=4;
    for(int f=0;f<4;f++){
        CapturePoint *cp=&g_world.cps[f];
        cp->entity=f+1; cp->radius=12; cp->pos[0]=f*50;
        cp->owner=f<2 ? 1 : f==2 ? 0 : 2;
    }
    for(int i=0;i<8;i++){
        Bot *b=&g_bots[i];
        b->used=1; b->team=1; b->state=BS_ALIVE; b->aFlag=0;
        b->aRole=OBJ_ATTACK; b->avoidCp=-1;
    }
    g_bots[0].vehRole=VR_DRIVER;
    director_update(100);
    int destinations=0;
    for(int i=0;i<8;i++){
        Bot *b=&g_bots[i];
        if(b->aRole!=OBJ_ATTACK || b->aFlag<2) return 1;
        destinations|=1<<b->aFlag;
    }
    if(destinations!=12) return 2;
    g_world.cps[2].owner=1;
    director_update(100.2);
    for(int i=0;i<8;i++) if(g_bots[i].aFlag!=3) return 3;
    g_world.cps[0].attacker=g_world.cps[1].attacker=2;
    director_update(102);
    int defenders=0;
    for(int i=0;i<8;i++) defenders+=g_bots[i].aRole==OBJ_DEFEND;
    if(defenders!=4) return 4;
    g_world.cps[0].attacker=g_world.cps[1].attacker=0;
    director_update(104);
    defenders=0;
    for(int i=0;i<8;i++) defenders+=g_bots[i].aRole==OBJ_DEFEND;
    if(defenders!=2) return 5;
    director_update(110);
    for(int i=0;i<8;i++) if(g_bots[i].aFlag!=3 || g_bots[i].aRole!=OBJ_ATTACK) return 6;
    puts("Conquest director passed: neutral and enemy attacks, capture handoff, two counterattacks, release.");
    return 0;
}
#endif
/* the bot's walking goal for its assignment: a spot inside the capture zone that shifts now and then */
/* where a soldier must stand to capture: the data radius is 0/1 on the shipped flags (Phoenix assumes 10-15 m),
   so bots stand close to the pole - and the reach shrinks further if a flag never starts capturing */

static float cp_reach(int f)
{
    if (g_cpReach[f] <= 0) g_cpReach[f] = fminf(g_world.cps[f].radius * 0.5f, 6.0f);
    return g_cpReach[f];
}
static void reach_learn(double now)
{
    for (int f = 0; f < g_world.cpCount && f < MAX_CPS; f++) {
        CapturePoint *cp = &g_world.cps[f];
        int team = 0, n = 0, enemy = 0;
        for (int i = 0; i < MAX_BOTS; i++) { Bot *b = &g_bots[i];
            if (!b->used || b->state != BS_ALIVE || b->vehSince || dist2d(b->pos, cp->pos) > cp_reach(f) + 0.5f) continue;
            if (team && b->team != team) enemy = 1; team = b->team; n++; }
        if (!n || enemy || cp->owner == team || cp->locked || now - g_cpProgAt[f] < 10 || g_cpEnemyNear[team][f]) { g_cpIdleSince[f] = 0; continue; }
        if (!g_cpIdleSince[f]) g_cpIdleSince[f] = now;
        if (now - g_cpIdleSince[f] > 12 && g_cpReach[f] > 3.0f) {
            g_cpReach[f] = fmaxf(3.0f, g_cpReach[f] * 0.75f); g_cpIdleSince[f] = now;
            rt_log("flags: %s did not start capturing with bots %.0f m from it - they now stand within %.1f m", cp->name, g_cpReach[f] / 0.75f, g_cpReach[f]);
        }
    }
}

/* Overwatch spots per flag (computed once per map): far ones for snipers (upper floors, rooftops, ridges that see
   the flag), near ones for window shooters guarding it. */
#define OW_MAX 8
static float g_ow[2][MAX_CPS][OW_MAX * 3]; static int g_owN[2][MAX_CPS]; static unsigned char g_owDone[2][MAX_CPS]; static unsigned g_owLevel;
/* Shared, level-local memory for optional perches only. A failed route
   to an objective must never remove it from the team's assignments. */
typedef struct PerchFailure { float at[3]; double seen, until; unsigned level; } PerchFailure;
static PerchFailure perchFailures[48];
static int perch_failure(const float *p,double now,int failed)
{
    PerchFailure *slot=NULL;
    for(unsigned i=0;i<sizeof perchFailures/sizeof *perchFailures;i++){
        PerchFailure *e=&perchFailures[i];
        if(e->level==g_world.levelSerial && e->seen>0 && e->seen<=now &&
           dist2d(e->at,p)<3 && fabsf(e->at[1]-p[1])<1.5f){
            if(failed<0){ memset(e,0,sizeof *e); return 0; }
            if(failed && now-e->seen>=2){
                if(now-e->seen<90) e->until=now+180;
                e->seen=now;
            }
            return now<e->until;
        }
        if(!slot || e->seen<slot->seen) slot=e;
    }
    if(failed>0 && slot){
        memcpy(slot->at,p,12); slot->seen=now; slot->until=0; slot->level=g_world.levelSerial;
    }
    return 0;
}
static int overwatch_pick(Bot *b, int f, int kind, double now)
{
    if (g_owLevel != g_world.levelSerial) { memset(g_owDone, 0, sizeof g_owDone); memset(g_owN, 0, sizeof g_owN); g_owLevel = g_world.levelSerial; }
    if (!navg_ready()) return 0;
    if (!g_owDone[kind][f]) {
        g_owDone[kind][f] = 1;
        g_owN[kind][f] = kind == 0 ? navg_overwatch(g_world.cps[f].pos, 45, 180, 0, g_ow[kind][f], OW_MAX)
                                   : navg_overwatch(g_world.cps[f].pos, 8, 40, 1, g_ow[kind][f], OW_MAX);
        rt_log("flags: %s - %d %s position(s) found", g_world.cps[f].name, g_owN[kind][f], kind == 0 ? "sniper/overwatch" : "window/upper-floor");
    }
    int n = g_owN[kind][f]; if (!n) return 0;
    /* learned: spots that got kills and did not get their sniper killed are used more */
    int best = -1; float bs = -1;
    for (int k = 0; k < n; k++) {
        float *p = &g_ow[kind][f][k * 3]; int taken = 0;
        for (int i = 0; i < MAX_BOTS; i++) { Bot *o = &g_bots[i]; if (o != b && o->used && o->owOn && fabsf(o->owSpot[1]-p[1])<1.5f && dist2d(o->owSpot, p) < 4) taken = 1; }
        if (taken || perch_failure(p,now,0)) continue;
        float sc = learn_spot_score(p) * randr(0.6f, 1.4f);
        if(!kind && b->scoped && dist2d(p,g_world.cps[f].pos)>90)sc*=1.35f;
        if (sc > bs) { bs = sc; best = k; }
    }
    if (best < 0) return 0;
    memcpy(b->owSpot, &g_ow[kind][f][best * 3], 12); b->owOn = 1; b->owUntil = now + randr(40, 60);   /* 1.8.3: 70-110 s kept recon off the flags */ b->owCounted = 0;
    return 1;
}

/* a flanking route: a point off to one side of the straight line, so not every bot comes down the same street */
static void flank_pick(Bot *b, const float *flag)
{
    float dx = flag[0] - b->pos[0], dz = flag[2] - b->pos[2], len = hypotf(dx, dz);
    if (len < 90) return;
    dx /= len; dz /= len;
    float off = randr(30, 60), along = len * randr(0.45f, 0.65f);
    /* learned: flank on the side where fewer bots died */
    float l[3] = {b->pos[0] + dx * along + dz * off, b->pos[1], b->pos[2] + dz * along - dx * off};
    float r[3] = {b->pos[0] + dx * along - dz * off, b->pos[1], b->pos[2] + dz * along + dx * off};
    float dl = learn_danger(l) + randr(0, 1.5f), dr = learn_danger(r) + randr(0, 1.5f);
    float side = dl < dr ? -1.0f : 1.0f;
    if (g_world.cps[b->aFlag].isObj) {
        int lane = (b->fireteam % 3);
        if (!lane) return;
        side = lane == 1 ? 1 : -1; off = fminf(40,len*0.24f); along = len*0.48f;
    }
    float want[3] = {b->pos[0] + dx * along - dz * off * side, b->pos[1], b->pos[2] + dz * along + dx * off * side}, at[3];
    if (!navg_snap(want, at) || dist2d(at, want) > 10 || dist2d(at, flag) < 40) return;
    memcpy(b->via, at, 12); b->viaOn = 1;
    if (g_cfg.verbose && g_world.cps[b->aFlag].isObj) rt_log("Rush: squad %d approaches %s via %.0f %.0f",b->fireteam+1,g_world.cps[b->aFlag].name,at[0],at[2]);
}

/* the bot's walking goal for its assignment: a spot near the pole that shifts now and then */
static void objective_goal(Bot *b, double now)
{
    if (b->aFlag < 0 || b->aFlag >= g_world.cpCount) return;
    CapturePoint *cp = &g_world.cps[b->aFlag];
    int fresh = b->goalCp != b->aFlag || !b->haveGoal;
    float d = dist2d(b->pos, cp->pos), reach = cp_reach(b->aFlag);
    if (b->goalCp != b->aFlag) {   /* a new job: maybe overwatch, maybe a flanking route */
        b->viaOn = 0; b->owOn = 0;
        int hold = b->aRole == OBJ_GUARD || b->aRole == OBJ_DEFEND;
        if (!cp->isObj && b->cls == CLS_RECON && b->scoped && now > b->owNext && rt_randf() < 0.7f) overwatch_pick(b, b->aFlag, 0, now);
        else if (hold && !cp->isObj && now > b->owNext && rt_randf() < 0.45f) overwatch_pick(b, b->aFlag, 1, now);
        if (!b->owOn && b->aRole == OBJ_ATTACK && (cp->isObj || rt_randf() < 0.4f)) flank_pick(b, cp->pos);
    }
    if (fresh || (d < fmaxf(reach, cp->radius) && now > b->zoneShiftAt)) {
        float r = (b->aRole == OBJ_GUARD || b->aRole == OBJ_DEFEND) ? cp->radius * randr(0.3f, 0.9f) : reach * randr(0.15f, 0.8f), a = randr(0, TWO_PI);
        b->goalCp = b->aFlag; memcpy(b->goal, cp->pos, 12); b->goal[0] += cosf(a) * r; b->goal[2] += sinf(a) * r; b->haveGoal = 1;
        b->goalChosenAt = now; b->zoneShiftAt = now + randr(6, 11);
    }
}

static void hunt_goal(Bot *b, double now)
{
    b->goalChosenAt = now; b->holding = 0; b->goalCp = -1;
    float best = 1e30f; int found = 0;
    for (int i = 0; i < g_world.obs.count; i++) {
        BC2ObservedPlayer *t = &g_world.obs.players[i];
        if ((int)t->team == b->team || t->team < 1 || (int)t->team > nteams() || !t->soldierValid || !t->transformValid) continue;
        float d = dist2d(b->pos, t->position); if (d < best) { best = d; memcpy(b->goal, t->position, 12); found = 1; }
    }
    if (!found && g_world.boundsValid) {
        for (int k = 0; k < 3; k++) b->goal[k] = (g_world.boundsMin[k] + g_world.boundsMax[k]) * 0.5f;
        b->goal[0] += randr(-60, 60); b->goal[2] += randr(-60, 60); found = 1;
    }
    b->haveGoal = found;
}

/* AltBotMod bm_director_threat_in_path: a distant enemy matters when it is on the way to the objective */
static int threat_in_path(const float *origin, const float *goal, const float *enemy)
{
    float dx = goal[0] - origin[0], dz = goal[2] - origin[2], length = hypotf(dx, dz);
    if (length < 40) return 1;
    float ex = enemy[0] - origin[0], ez = enemy[2] - origin[2];
    float along = (ex * dx + ez * dz) / length, side = fabsf(ex * dz - ez * dx) / length;
    return along > 0 && along < length + 30 && side < 45;
}

/* ---------------------------------------------------------------- movement */
static int ray_free(const float *from, float heading, float len, float height)
{
    float a[3] = {from[0], from[1] + height, from[2]};
    float c[3] = {a[0] + sinf(heading) * len, a[1], a[2] + cosf(heading) * len}, h[3], n[3];
    return !eng_ray(a, c, h, n);
}
/* Obstacle profile straight ahead (AltBotMod route actions): rays at six heights 1.3 m ahead.
   bit k set = blocked at kProbeH[k]. */
static const float kProbeH[6] = {0.3f, 0.6f, 0.9f, 1.2f, 1.5f, 1.8f};
static int obstacle_profile(const float *from, float heading, float ahead)
{
    int m = 0;
    for (int k = 0; k < 6; k++) if (!ray_free(from, heading, ahead, kProbeH[k])) m |= 1 << k;
    return m;
}
/* Walkable terrain rises continuously and has an upward-facing surface.
   A curb or box has an abrupt change of height or a vertical front face. */
static int walkable_rise(const float *pos,float hd)
{
    float previous=0, first=0;
    for(int i=0;i<=5;i++){
        float d=0.26f*i;
        float top[3]={pos[0]+sinf(hd)*d,pos[1]+1.6f,pos[2]+cosf(hd)*d};
        float bottom[3]={top[0],pos[1]-0.8f,top[2]}, hit[3], normal[3];
        if(!eng_ray(top,bottom,hit,normal) || normal[1]<0.70f) return 0;
        if(i && fabsf(hit[1]-previous)>0.28f) return 0;
        if(!i) first=hit[1];
        previous=hit[1];
    }
    return previous-first>0.18f;
}
static int vault_face(const float *pos,float hd,int profile)
{
    if (!(profile&7) || (profile&0x30)) return 0;
    if (!walkable_rise(pos,hd)) return 1;
    /* A barrier on a slope can still have a vertical face. */
    for(int k=0;k<3;k++) if(profile&(1<<k)){
        float a[3]={pos[0],pos[1]+kProbeH[k],pos[2]};
        float z[3]={a[0]+1.3f*sinf(hd),a[1],a[2]+1.3f*cosf(hd)},h[3],n[3];
        if(eng_ray(a,z,h,n) && n[1]<0.65f) return 1;
    }
    return 0;
}
/* Follow the local floor under a soldier's shoulders. Keeping each span short
   lets the clearance rays follow a crest or a dip. */
static int foot_corridor(NavRayFn ray,const float *from,float dx,float dz,float *endY)
{
    float length=hypotf(dx,dz);
    if(length<0.02f){*endY=from[1];return 1;}
    int steps=(int)ceilf(length/0.85f);
    float sx=-dz/length*0.40f, sz=dx/length*0.40f;
    float y=from[1];
    for(int i=1;i<=steps;i++){
        float t=(float)i/steps, x=from[0]+dx*t, z=from[2]+dz*t;
        float top[3]={x,y+0.80f,z}, low[3]={x,y-0.90f,z}, hit[3], normal[3];
        if(!ray(top,low,hit,normal) || normal[1]<0.65f ||
           fabsf(hit[1]-y)>0.23f+length/steps*0.80f) return 0;
        float floor=hit[1];
        for(int side=-1;side<=1;side++) for(int level=0;level<2;level++){
            float height=level ? 1.45f : 0.5f;
            float b[3]={x+side*sx,floor+height,z+side*sz};
            float a[3]={b[0]-dx/steps,y+height,b[2]-dz/steps};
            if(ray(a,b,hit,normal)) return 0;
        }
        y=floor;
    }
    *endY=y;
    return 1;
}
static int walk_heading(const float *pos,float heading,float distance)
{
    float y;
    return foot_corridor(eng_ray,pos,sinf(heading)*distance,cosf(heading)*distance,&y);
}
/* Short same-floor claims, as in FloodBots stair_flow. A stalled leader
   cannot prevent followers from passing indefinitely. */
static int slope_yield(Bot *b,float heading,double now)
{
    if(now>=b->slopeProbe) {
        b->slopeProbe=now+0.2;
        float dx=sinf(heading),dz=cosf(heading);
        float a[3]={b->pos[0]+1.3f*dx,b->pos[1]+1.25f,b->pos[2]+1.3f*dz};
        float z[3]={a[0],a[1]-2.55f,a[2]},h[3],n[3];
        b->slopeSeen=0;
        if(eng_ray(a,z,h,n) && n[1]>=0.70f && fabsf(h[1]-b->pos[1])>0.23f) {
            b->slopeSeen=now; b->slopeX=dx; b->slopeZ=dz;
        }
    }
    if(!b->slopeSeen || now<b->slopeRelease) return 0;
    for(int i=0;i<MAX_BOTS;i++) {
        Bot *o=&g_bots[i];
        if(o==b || !o->used || o->team!=b->team || o->state!=BS_ALIVE || o->vehicle ||
           !o->slopeSeen || now-o->slopeSeen>0.32 || fabsf(o->pos[1]-b->pos[1])>1.15f) continue;
        float x=o->pos[0]-b->pos[0],z=o->pos[2]-b->pos[2],ahead=x*b->slopeX+z*b->slopeZ;
        if(ahead<0.1f || ahead>1.65f || fabsf(x*b->slopeZ-z*b->slopeX)>0.82f) continue;
        if(b->slopeX*o->slopeX+b->slopeZ*o->slopeZ<0.5f && b<o) continue;
        if(!b->slopeWait) b->slopeWait=now;
        if(now-b->slopeWait<0.95) return 1;
        b->slopeRelease=now+1.5;
        break;
    }
    b->slopeWait=0;
    return 0;
}
enum { STEER_FREE, STEER_VAULT, STEER_CROUCH };
/* An idle defender can hold its position while looking through a doorway or down a street. */
static float sight_distance(const Bot *b, float heading)
{
    float eye[3] = {b->pos[0], b->pos[1] + (b->crouched ? 1.0f : 1.55f), b->pos[2]};
    float end[3] = {eye[0] + 12 * sinf(heading), eye[1], eye[2] + 12 * cosf(heading)};
    float hit[3], normal[3];
    return eng_ray(eye, end, hit, normal) ? dist2d(eye, hit) : 12.0f;
}

/* Team marks are snapshots, never live positions through walls. Idle
   defenders can look at an approach, then have to acquire their own shot. */
static const float *nearby_mark(const Bot *b,double now)
{
    float best=110;
    const float *point=NULL;
    for(int i=0;i<MAX_BOTS;i++){
        const Bot *o=&g_bots[i];
        if(!o->used || o==b || o->spotTeam!=b->team || o->spotLevel!=g_world.levelSerial ||
           o->spottedAt<=0 || o->spottedAt>now || now-o->spottedAt>4) continue;
        float d=dist3(b->pos,o->spottedPos);
        if(d<4) continue;
        float score=d+7*(float)(now-o->spottedAt);
        if(score<best){ best=score; point=o->spottedPos; }
    }
    return point;
}
static float watch_heading(Bot *b, double now, float preferred)
{
    if (now < b->lookCheckAt) return b->lookHeading;
    b->lookCheckAt = now + 1.0;
    const float *mark=nearby_mark(b,now);
    if(mark) preferred=heading_to(b->pos,mark);
    b->lookHeading = preferred;
    float best = sight_distance(b, preferred);
    if (best >= 3.5f) return preferred;
    static const float turns[] = {0.65f, -0.65f, 1.25f, -1.25f, 2.1f, -2.1f, PI};
    for (unsigned i = 0; i < sizeof turns / sizeof turns[0]; i++) {
        float h = wrap_pi(preferred + turns[i]);
        float clear = sight_distance(b, h);
        if (clear > best + 0.5f) { best = clear; b->lookHeading = h; }
        if (best >= 10.0f) break;
    }
    return b->lookHeading;
}
/* Ray steering: straight ahead first - a low obstacle (ledge, wall, the wooden beams that stop cars) with
   free space above is vaulted (jump, keep pushing forward), a head-height bar is crouched under; otherwise
   a fan of directions is probed at knee, chest and head height and the free one closest to the wish wins. */
static float steer(Bot *b, double now, float wish, int *action)
{
    *action = STEER_FREE;
    /* Cache the clearance test, not a stale destination after a waypoint turn. */
    float change=fabsf(wrap_pi(wish-b->steerWish));
    if(now<b->steerAt && change<0.26f){
        *action=b->steerJump;
        return !b->steerBlocked && *action==STEER_FREE ? wish : b->steerYaw;
    }
    if(change>1.2f) b->wallSideUntil=0;
    b->steerWish=wish;
    b->steerAt = now + 0.2;
    float best = wish; int found = 0;
    int prof = obstacle_profile(b->pos, wish, 1.3f);
    if ((prof & 0x07) && !(prof & 0x30) && vault_face(b->pos,wish,prof)) {
        found=1; *action=STEER_VAULT;
    } else if (walk_heading(b->pos,wish,1.8f)) found=1;
    else if (!(prof & 0x07) && (prof & 0x30) && !(prof & 0x08)) { found = 1; *action = STEER_CROUCH; }   /* bar at head height */
    b->steerBlocked=!found;
    if(!found && now<b->wallSideUntil && fabsf(wrap_pi(b->steerYaw-wish))<1.62f &&
       walk_heading(b->pos,b->steerYaw,2.2f)){
        best=b->steerYaw; found=1;
    }
    if (!found) {
        static const float offs[] = {0.35f, -0.35f, 0.7f, -0.7f, 1.1f, -1.1f, 1.6f, -1.6f, 2.25f, -2.25f, PI};
        float side = now < b->wallSideUntil ? b->wallSide : 1.0f;
        for (unsigned k = 0; k < sizeof offs / sizeof offs[0]; k++) {
            float turn = offs[k] * side;
            float h = wrap_pi(wish + turn);
            if (walk_heading(b->pos,h,2.2f)) {
                best = h; found = 1;
                b->wallSide = turn < 0 ? -1.0f : 1.0f;
                b->wallSideUntil = now + 1.2;
                break;
            }
        }
    }
    if (!found && vault_face(b->pos,wish,prof)) *action = STEER_VAULT;   /* boxed in by low stuff: try jumping it */
    b->steerYaw = best; b->steerJump = *action;
    return best;
}

static int obstacle_ahead(Bot *b, float h);
/* Long shortcuts require a connected route. Near a corner the collision
   geometry is more precise than the nav grid, especially in a narrow doorway. */
static int line_clear(const float *a,const float *b)
{
    float d=dist2d(a,b),y;
    if(d>6.0f) return navg_direct_foot(a,b);
    return foot_corridor(eng_ray,a,b[0]-a[0],b[2]-a[2],&y) && fabsf(y-b[1])<0.65f;
}
/* Reposition after several completed bursts without visible progress.
   Route and floor checks are required on both sides of a firing position. */
static int change_firing_angle(Bot *b,double now)
{
    float h=heading_to(b->pos,b->lastContact),side=rt_randf()<0.5f?1:-1;
    float target[3]={b->lastContact[0],b->lastContact[1]+b->sightHeight,b->lastContact[2]};
    b->angleAt=now+4;
    for(int i=0;i<2;i++,side=-side){
        float dir=h+side*1.32f;
        float wish[3]={b->pos[0]+sinf(dir)*4,b->pos[1],b->pos[2]+cosf(dir)*4},p[3];
        if(!navg_snap(wish,p) || dist2d(wish,p)>1.2f || fabsf(p[1]-b->pos[1])>1.2f ||
           !line_clear(b->pos,p)) continue;
        float eye[3]={p[0],p[1]+1.55f,p[2]};
        if(!los_clear(eye,target,0.42f) || friendly_in_line(b,eye,target)) continue;
        memcpy(b->coverPoint,p,12); b->coverUntil=now+1.65;
        b->dryBursts=0; b->burstPending=0; b->burstUntil=0; b->settleAt=0;
        b->pauseUntil=now+0.30;
        return 1;
    }
    return 0;
}
static int path_nearest(const float *path,int n,const float *pos)
{
    int best=0;
    float distance=dist3(pos,path);
    for(int i=1;i<n && i<16;i++){
        const float *wp=path+3*i;
        float d=dist3(pos,wp);
        if(d<distance && line_clear(pos,wp)){best=i;distance=d;}
    }
    return best;
}
/* Near enough to turn only when the first part of the outgoing leg is clear.
   At the waypoint itself resume ordinary obstacle handling (doors and vaults). */
static int foot_turn(const float *pos,const float *wp,const float *next,float radius)
{
    float d=dist2d(pos,wp);
    if(fabsf(pos[1]-wp[1])>0.65f) return 0;
    if(d>=radius){
        /* Passed the turn along the outgoing segment. Check from here forward,
           never aim back at a preview behind us. Keep stair chains exact. */
        if(radius<1.5f || d>3.5f) return 0;
        float x=next[0]-wp[0], z=next[2]-wp[2], len=hypotf(x,z);
        if(len<0.1f || fabsf(next[1]-wp[1])>0.65f) return 0;
        float dx=pos[0]-wp[0], dz=pos[2]-wp[2], along=(dx*x+dz*z)/len;
        if(along<=0 || along>=len || fabsf(dx*z-dz*x)>1.15f*len) return 0;
        float t=fminf(1,(along+1.5f)/len), ahead[3];
        for(int j=0;j<3;j++) ahead[j]=wp[j]+t*(next[j]-wp[j]);
        return line_clear(pos,ahead);
    }
    if(d<0.25f) return 1;
    float t=fminf(1.0f,1.5f/fmaxf(dist2d(wp,next),0.01f)), preview[3];
    for(int i=0;i<3;i++) preview[i]=wp[i]+(next[i]-wp[i])*t;
    return line_clear(pos,preview);
}

#ifdef PHX_HARNESS
/* Synthetic wall in front of a standing soldier. Run only in the harness. */
static float fixtureHeight,fixtureDistance;
static int cover_ray(const float *from,const float *to,float *hit,float *normal)
{
    if(to[2]<=from[2] || fixtureDistance<=from[2] || fixtureDistance>=to[2]) return 0;
    float t=(fixtureDistance-from[2])/(to[2]-from[2]);
    for(int i=0;i<3;i++) hit[i]=from[i]+(to[i]-from[i])*t;
    normal[0]=normal[1]=0;normal[2]=-1;
    return hit[1]<fixtureHeight;
}
int cover_regression(void)
{
    static Bot b;
    float p[3]={0},enemy[3]={0,1.5f,20},heading=0;
    int move=0,duck=0;
    fixtureDistance=1.1f;
    fixtureHeight=0.7f;
    if(shelter_shape(cover_ray,p,enemy)!=OPEN_GROUND) return 1;
    fixtureHeight=1.2f;
    if(shelter_shape(cover_ray,p,enemy)!=LOW_COVER) return 2;
    fixtureHeight=2.4f;
    if(shelter_shape(cover_ray,p,enemy)!=HIDE_ONLY) return 3;
    fixtureDistance=10;
    if(shelter_shape(cover_ray,p,enemy)!=OPEN_GROUND) return 4;
    b.shelter=LOW_COVER;b.coverUntil=10;b.checkHideAt=10;b.reloadUntil=3;
    if(!use_shelter(&b,1,&move,&heading,&duck) || !duck || move) return 5;
    if(!use_shelter(&b,2,&move,&heading,&duck) || !duck) return 6;
    if(!use_shelter(&b,3.1,&move,&heading,&duck) || duck || !b.peeking) return 7;
    b.hurtUntil=4.5;
    if(!use_shelter(&b,3.3,&move,&heading,&duck) || !duck || !b.returns) return 8;
    if(!use_shelter(&b,4.6,&move,&heading,&duck) || duck || !b.peeking) return 9;
    b.hurtUntil=6;
    if(use_shelter(&b,4.8,&move,&heading,&duck) || b.shelter) return 10;
    b.shelter=CORNER_COVER;b.coverUntil=12;b.peeking=1;b.peekAt=9;b.peekPoint[0]=1.6f;
    b.coverHitAt=b.hurtUntil;
    if(!use_shelter(&b,7,&move,&heading,&duck) || !move || duck) return 11;
    b.visible=1; b.target=53;
    if(use_shelter(&b,7.1,&move,&heading,&duck)) return 12;
    return 0;
}
int perception_regression(void)
{
    static Bot b;
    b.aFlag=-1;
    BC2ObservedPlayer t={.pointer=7,.id=42,.health=100};
    see_contact(&b,&t,1.58f,1);
    if(!b.visible || b.sightHeight<1.5f || b.target!=7) return 1;
    b.burstPending=1; b.burstUntil=1.1;
    see_contact(&b,&t,1.2f,1.4);
    if(b.targetSince!=1 || b.dryBursts!=1) return 2;
    t.health=82;
    see_contact(&b,&t,1.2f,1.6);
    if(b.dryBursts) return 3;
    b.dryBursts=4;
    see_contact(&b,&t,1.2f,3.0);
    if(b.targetSince!=3 || b.dryBursts) return 4;
    t.id=43;
    see_contact(&b,&t,1.2f,3.2);
    if(b.targetId!=43 || b.targetSince!=3.2) return 5;
    if(enemy_score(&b,&t,6)>=enemy_score(&b,&t,15)) return 6;
    float roof[3]={11,6,7},street[3]={11,0,7};
    if(perch_failure(roof,1,1) || perch_failure(roof,1.2,1) || !perch_failure(roof,4,1)) return 7;
    if(perch_failure(street,5,0) || perch_failure(roof,185,0)) return 8;
    perch_failure(roof,186,-1);
    return 0;
}
int foot_corner_regression(void)
{
    extern float mockCornerGrade;
    for (int grade=-1;grade<=1;grade++) {
        mockCornerGrade=grade*0.45f;
        float pos[]={0.65f,0.65f*mockCornerGrade,0.45f};
        float bend[]={0.65f,pos[1],-1.4f};
        float next[]={-2,-2*mockCornerGrade,-1.4f};
        if(foot_turn(pos,bend,next,2)) return 1;
        pos[2]=-0.95f;
        if(!foot_turn(pos,bend,next,2) || !line_clear(pos,next)) return 2;
        if(!line_clear(next,pos)) return 3;
        float upstairs[]={pos[0],pos[1]+3,pos[2]};
        if(line_clear(pos,upstairs) || foot_turn(pos,upstairs,next,2)) return 4;
    }
    puts("Partition clearance, turn, reverse traversal and stacked floor passed on flat and both grades.");
    return 0;
}
#endif

static void cancel_foot_entry(Bot *b)
{
    if (b->rtJoinUntil && b->rtCandidateN >= 2) {
        nav_cancel_path((int)(b - g_bots));
        b->pathPending = 0;
    }
    b->rtJoinUntil = 0;
    b->rtCandidateN = 0;
    b->rtRejected = 0;
}

/* Returns 1 while the approach is queued. Movement can resume as soon as it is verified or we fall back. */
static int try_foot_entry(Bot *b, double now, const float *dest)
{
    int owner = (int)(b - g_bots);
    if (!b->rtJoinUntil) {
        b->rtJoinUntil = now + 2.5;
        memcpy(b->rtGoal, dest, sizeof b->rtGoal);
        memcpy(b->rtJoinFrom, b->pos, sizeof b->rtJoinFrom);
        b->rtPickAt = now + 10;
    }
    const int verify = g_cfg.verifyFootRoutes && navg_ready();
    while (b->rtRejected < FOOT_ENTRY_TRIES && now < b->rtJoinUntil) {
        float approach[MAX_PATH_PTS * 3];
        int steps = 0, deferred = 0, reachable;
        int newCandidate = !b->rtCandidateN;
        if (newCandidate) {
            b->rtCandidateN = rn_pick_foot(b->rtJoinFrom, dest, b->rtRejectedPos, b->rtRejected,
                                           b->rt, RN_PTS, &b->rtJoinDist, &b->rtId);
            if (b->rtCandidateN < 2) break;
        }
        const float *entry = b->rt;
        reachable = !verify || (newCandidate && fabsf(entry[1] - b->pos[1]) < 1.0f && navg_direct_foot(b->pos, entry));
        if (!reachable) {
            if (dist3(b->rtJoinFrom, b->pos) > 3.0f) memcpy(b->rtJoinFrom, b->pos, sizeof b->rtJoinFrom);
            b->pathPending = 0;
            steps = navg_path(owner, b->rtJoinFrom, entry, approach, MAX_PATH_PTS, &deferred);
            if (deferred) return 1;
            if (steps > 0 && !nav_last_partial()) {
                const float *last = &approach[(steps - 1) * 3];
                reachable = dist2d(last, entry) < 3.0f && fabsf(last[1] - entry[1]) < 1.3f && line_clear(last, entry);
            }
        }
        if (reachable) {
            if (steps > 0) {
                memmove(b->rt + steps * 3, b->rt, (size_t)b->rtCandidateN * 3 * sizeof(float));
                memcpy(b->rt, approach, (size_t)steps * 3 * sizeof(float));
            }
            b->rtN = b->rtCandidateN + steps;
            b->rtOn = 1;
            b->rtIdx = 0;
            b->rtSkipAt = b->rtClearAt = 0;
            b->pathLen = b->pathPending = 0;
            b->rtPickAt = now + 3;
            rn_foot_joined();
            static int logged;
            if (logged++ < 25 || g_cfg.verbose)
                rt_log("routes: %s joins foot route %d (%d approach points, %d entries rejected, %.0f m away)",
                       b->name, b->rtId, steps, b->rtRejected, b->rtJoinDist);
            cancel_foot_entry(b);
            return 0;
        }
        memcpy(b->rtRejectedPos[b->rtRejected++], entry, sizeof b->rtJoinFrom);
        b->rtCandidateN = 0;
    }
    if (b->rtRejected || b->rtCandidateN >= 2) {
        static int logged;
        if (logged++ < 20 || g_cfg.verbose)
            rt_log("routes: %s could not verify a foot route entrance (%d rejected), using the grid to the objective",
                   b->name, b->rtRejected);
    } else if (now < b->rtJoinUntil) {
        b->rtPickAt = now + 3;
    }
    cancel_foot_entry(b);
    return 0;
}

static void follow(Bot *b, double now, const float *dest, float *moveHeading, int *moving, float *remaining, float *wayDist)
{
    *moving = 0; *remaining = 0; *wayDist = 0;
    if(now<b->detourUntil && now>=b->islandUntil && !b->swimHave &&
       dist2d(b->pos,b->detour)<1.3f){
        b->detourUntil=0; b->pgAt=0; b->steerAt=0; b->wallSideUntil=0;
        b->rejoinAt=b->rtSkipAt=0;
    }
    if (b->rtLevel != g_world.levelSerial) {
        cancel_foot_entry(b);
        b->rtLevel = g_world.levelSerial;
        b->rtOn = 0;
        b->rtPickAt = 0;
    }
    if (b->rtJoinUntil && (!dest || dist3(b->rtGoal, dest) > 4)) cancel_foot_entry(b);
    b->inOn=0;
    if (!dest) return;
    float target[3]; memcpy(target, dest, 12);
    float dGoal = dist2d(b->pos, dest); *remaining = dGoal;
    /* 1.6.3: a way into a building (an M-COM upstairs, behind a door): walk the surveyed chain once on it; until then the
       grid route goes to the chain's start outside */
    {
        const float *ip = NULL; const unsigned char *idr = NULL; int in = indoor_route(dest, &ip, &idr);
        b->inOn = 0;
        if (in > 0 && !(dGoal < 1.5f && fabsf(dest[1] - b->pos[1]) < 1.5f)) {
            /* on it = near one of its legs (at that leg's height there): head for the leg's end */
            int k = -1; float bd = 1e9f;
            for (int i = 0; i < in; i++) {
                const float *a = &ip[i * 3], *c = &ip[(i + 1 < in ? i + 1 : i) * 3];
                float vx = c[0] - a[0], vz = c[2] - a[2], L2 = vx * vx + vz * vz, u = 0;
                if (L2 > 1e-4f) { u = ((b->pos[0] - a[0]) * vx + (b->pos[2] - a[2]) * vz) / L2; u = u < 0 ? 0 : u > 1 ? 1 : u; }
                float px = a[0] + vx * u, pz = a[2] + vz * u, py = a[1] + (c[1] - a[1]) * u;
                float dd = hypotf(b->pos[0] - px, b->pos[2] - pz), dy = fabsf(py - b->pos[1]);
                if (dd < (i == 0 ? 2.5f : 1.8f) && dy < 1.3f && dd + dy < bd) { bd = dd + dy; k = i + 1 < in ? (u > 0.98f || i == 0 ? i + 1 : i + 1) : i; }
            }
            if (k > 0 && dist2d(b->pos, &ip[(k - 1) * 3]) < 2.5f && fabsf(ip[(k - 1) * 3 + 1] - b->pos[1]) > 0.3f &&
                fabsf(ip[(k - 1) * 3 + 1] - b->pos[1]) < 1.3f && dist2d(b->pos, &ip[(k - 1) * 3]) > 0.45f) k--;   /* a stair step not yet climbed: that one first */
            if(b->inChain!=ip){b->inBanUntil=0;b->inIdxAt=now;}
            if (k >= 0 && now < b->inBanUntil) k = -1;   /* this way failed us a moment ago */
            if (b->inChain == ip && b->inIdx>=0 && b->inIdx<in-1 && k>b->inIdx &&
                dist3(b->pos,&ip[b->inIdx*3])<3.0f &&
                !foot_turn(b->pos,&ip[b->inIdx*3],&ip[(b->inIdx+1)*3],0.75f)) k=b->inIdx;
            if (k>=0 && !(b->inChain==ip && b->inIdx==k) && !idr[k] &&
                !line_clear(b->pos,&ip[k*3])) k=-1;
            if (k >= 0) {
                if (b->inChain==ip && b->inIdx>k && b->inIdx<in && b->inIdx-k<=2 &&
                    fabsf(ip[b->inIdx*3+1]-b->pos[1])<.65f && line_clear(b->pos,&ip[b->inIdx*3]))
                    k = b->inIdx;   /* (never step back along it - unless we fell off it) */
                if (b->inChain != ip || k != b->inIdx) b->inIdxAt = now;
                else if (now - b->inIdxAt > 10) {   /* no further along it in 10 s: let the usual unsticking have a go */
                    b->inBanUntil=now+4;b->inIdxAt=now;b->pathLen=0;b->pathAt=0;
                    static int bl; if (bl++ < 12) rt_log("indoor: %s made no progress on the way in at (%.0f, %.0f, %.0f) - replanning for 4 s", b->name, b->pos[0], b->pos[1], b->pos[2]);
                }
                while (k < in - 1 && dist2d(b->pos, &ip[k * 3]) < (fabsf(ip[(k + 1) * 3 + 1] - ip[k * 3 + 1]) > 0.1f ? 0.45f : 0.75f) && fabsf(ip[k * 3 + 1] - b->pos[1]) < 0.3f && foot_turn(b->pos,&ip[k*3],&ip[(k+1)*3],0.75f)) k++;   /* on the point, not beside or under it (a stair step) */
                if(k!=b->inIdx)b->inIdxAt=now; b->inChain = ip; b->inIdx = k; b->inOn = 1;
                memcpy(target, &ip[k * 3], 12);
#ifdef PHX_HARNESS
                if (getenv("INDBG") && now > b->inDbgAt) { b->inDbgAt = now + 1; rt_log("INDBG %s at (%.1f, %.1f, %.1f) on point %d/%d (%.1f, %.1f, %.1f)%s", b->name, b->pos[0], b->pos[1], b->pos[2], k, in, target[0], target[1], target[2], idr[k] ? " door" : ""); }
#endif
                if (idr[k] && dist2d(b->pos, target) < 1.8f && b->knifeLeft <= 0 && now > b->doorKnifeAt && obstacle_ahead(b, heading_to(b->pos, target))) {
                    b->knifeLeft = 3; b->knifeAt = now; b->knifeHeading = heading_to(b->pos, target); b->doorKnifeAt = now + 2.5;
                    static int dl; if (dl++ < 12) rt_log("indoor: %s knifes the door at (%.0f, %.0f, %.0f)", b->name, target[0], target[1], target[2]);
                }
                if (now < b->detourUntil) b->detourUntil = 0;
                *wayDist = dist2d(b->pos, target);
                if (k == in - 1 && dGoal < 0.9f && fabsf(dest[1] - b->pos[1]) < 1.5f) return;   /* there */
                *moveHeading = heading_to(b->pos, target); *moving = 1;
                if (!b->inLogged) { b->inLogged = 1; static int il; if (il++ < 16) rt_log("indoor: %s takes the surveyed way in (%d point(s))", b->name, in); }
                return;
            }
#ifdef PHX_HARNESS
            if (getenv("INDBG") && now > b->inDbgAt) { b->inDbgAt = now + 1; rt_log("INDBG %s at (%.1f, %.1f, %.1f) off the chain, start (%.1f, %.1f, %.1f)", b->name, b->pos[0], b->pos[1], b->pos[2], ip[0], ip[1], ip[2]); }
#endif
            /* not on it yet: the grid route to its start */
            if (now>=b->inBanUntil && (dist2d(b->pos,ip)>1.0f || fabsf(b->pos[1]-ip[1])>1.3f)) { dest = ip; dGoal = dist2d(b->pos, dest); memcpy(target, dest, 12); }
        } else b->inLogged = 0;
    }
    /* Join a saved route only after checking its entrance. A fight pauses the route and the bot rejoins ahead. */
    if (g_cfg.routes && dest && dGoal > 12 && !b->inOn) {
        if (dist3(b->rtGoal, dest) > 4) {
            if (b->rtJoinUntil) cancel_foot_entry(b);
            b->rtOn = 0;
        }
        if (!b->rtOn && (b->rtJoinUntil || now >= b->rtPickAt) && try_foot_entry(b, now, dest)) return;
        if (b->rtOn) {
            float floorTolerance = g_cfg.verifyFootRoutes ? 1.3f : 2.5f;
            while (b->rtIdx < b->rtN - 1 && foot_turn(b->pos,&b->rt[b->rtIdx*3],&b->rt[(b->rtIdx+1)*3],1.6f)) { b->rtIdx++; b->rtClearAt = 0; }
            if (now >= b->rtSkipAt) {   /* a later point closer and in clear sight (cut back in after a fight) */
                b->rtSkipAt = now + 0.5;
                for (int k = b->rtIdx + 1; k < b->rtN && k <= b->rtIdx + 8; k++)
                    if (dist2d(b->pos, &b->rt[k * 3]) + 1.0f < dist2d(b->pos, &b->rt[b->rtIdx * 3]) &&
                        fabsf(b->rt[k * 3 + 1] - b->pos[1]) < fminf(2.0f, floorTolerance) && line_clear(b->pos, &b->rt[k * 3])) { b->rtIdx = k; b->rtClearAt = 0; }
            }
            const float *wp = &b->rt[b->rtIdx * 3];
            if (b->rtIdx == b->rtN - 1 && dist2d(b->pos, wp) < 2.0f &&
                (!g_cfg.verifyFootRoutes || fabsf(b->pos[1] - wp[1]) < floorTolerance)) { b->rtOn = 0; b->rtPickAt = now + 20; }
            else {
                const float *a = b->rtIdx > 0 ? &b->rt[(b->rtIdx - 1) * 3] : wp;
                float vx = wp[0] - a[0], vz = wp[2] - a[2], L2 = vx * vx + vz * vz, u = L2 > 1e-4f ? ((b->pos[0] - a[0]) * vx + (b->pos[2] - a[2]) * vz) / L2 : 1;
                u = u < 0 ? 0 : u > 1 ? 1 : u;
                float off = hypotf(b->pos[0] - (a[0] + vx * u), b->pos[2] - (a[2] + vz * u));
                int onLeg = off < 3.0f && (!g_cfg.verifyFootRoutes ||
                            (b->rtIdx > 0 && fabsf(b->pos[1] - (a[1] + (wp[1] - a[1]) * u)) < 1.7f));
                if (!onLeg && now >= b->rtClearAt) { b->rtClearAt = now + 0.5; b->rtClear = fabsf(wp[1] - b->pos[1]) < 2.0f && line_clear(b->pos, wp); }
                if (onLeg || b->rtClear) {
                    memcpy(target, wp, 12);
                    if (now < b->detourUntil) memcpy(target, b->detour, 12);
                    *wayDist = dist2d(b->pos, target); *moveHeading = heading_to(b->pos, target); *moving = 1;
                    return;
                }
                dest = wp; dGoal = dist2d(b->pos, dest); memcpy(target, dest, 12);   /* off it and walled off: the grid way back to it */
            }
        }
    } else {
        cancel_foot_entry(b);
        if (dGoal <= 12) b->rtOn = 0;
    }
    /* 1.6.7: stay on the route. A fight (planted feet, strafing, a knife rush), a side-step or a push can leave a bot
       metres off its route; 1.6.6 then walked straight at its old waypoint, through whatever was in between. Twice a
       second: if a later waypoint is closer and in clear sight, skip to it; if the bot is more than 5 m off the
       current leg, or the way to its waypoint is walled off, plan again from where it stands (every 3 s at most). */
    if (navg_ready() && dGoal > 1.5f && b->pathLen && !b->pathPending && now >= b->rejoinAt && now >= b->detourUntil) {
        b->rejoinAt = now + 0.5;
        if (b->pathIdx >= b->pathLen) b->pathIdx = b->pathLen - 1;
        for (int k = b->pathIdx + 1; k < b->pathLen && k <= b->pathIdx + 6; k++)
            if (dist2d(b->pos, &b->path[k * 3]) + 1.0f < dist2d(b->pos, &b->path[b->pathIdx * 3]) && fabsf(b->path[k * 3 + 1] - b->pos[1]) < 2.0f && line_clear(b->pos, &b->path[k * 3])) b->pathIdx = k;
        const float *a = b->pathIdx > 0 ? &b->path[(b->pathIdx - 1) * 3] : b->pathFrom, *c = &b->path[b->pathIdx * 3];
        float vx = c[0] - a[0], vz = c[2] - a[2], L2 = vx * vx + vz * vz, u = L2 > 1e-4f ? ((b->pos[0] - a[0]) * vx + (b->pos[2] - a[2]) * vz) / L2 : 1;
        u = u < 0 ? 0 : u > 1 ? 1 : u;
        float off = hypotf(b->pos[0] - (a[0] + vx * u), b->pos[2] - (a[2] + vz * u));
        int walled = off > 1.5f && fabsf(c[1] - b->pos[1]) < 1.5f && !line_clear(b->pos, c);
        if ((off > 5.0f || walled) && now - b->rejoinPlanAt > 3.0) {
            b->rejoinPlanAt = now; b->pathAt = now - 100; memcpy(b->pathFrom, b->pos, 12);   /* forces a new route below */
            static int rl; if (rl++ < 30 || g_cfg.verbose) rt_log("move: %s is %.0f m off its route%s - a new route from here", b->name, off, walled ? " and walled off from it" : "");
        }
    }
    /* 1.6.7: routes at every distance. 1.6.6 only planned when the goal was over 6 m away and walked the last 6 m
       straight - into the wall between it and a flag point or an M-COM. Now a goal 1.5-6 m away is walked straight
       only when that straight line IS the route (clear at knee and chest height, no floor change); anything else gets a
       planned route, however close. */
    int shortClear = dGoal <= 6 && fabsf(dest[1] - b->pos[1]) < 1.0f && line_clear(b->pos, dest);
    if (shortClear) { b->pathLen = b->pathPending = 0; }   /* in sight now: no detour via old waypoints */
    /* path refresh (a moving destination - a squad leader, a human - is re-planned at most every 2 s) */
    int otherFloor=fabsf(dest[1]-b->pos[1])>1.6f;
    if (navg_ready() && (dGoal > 1.5f || otherFloor) && !shortClear) {
        float drift = dist3(b->pathGoal, dest);
        int needNew = !b->pathLen || fabsf(b->pathGoal[1]-dest[1])>1.6f || (drift > 3 && (drift > 12 || now - b->pathAt > 2)) || now - b->pathAt > 25;
        if (needNew || b->pathPending) {
            float out[MAX_PATH_PTS * 3]; int deferred = 0;
            if (!b->pathPending || dist2d(b->pathFrom, b->pos) > 25) memcpy(b->pathFrom, b->pos, 12);   /* (a request restarts when its start moves) */
            int n = navg_path((int)(b - g_bots), b->pathFrom, dest, out, MAX_PATH_PTS, &deferred);
            if(b->owOn && dest==b->owSpot && !deferred && n<MAX_PATH_PTS &&
               (n<=0 || (dist2d(&out[3*(n-1)],dest)<6 && dest[1]-out[3*(n-1)+1]>=2)) &&
               navg_main_area(b->pos) && perch_failure(dest,now,1)){
                b->owOn=0; b->owNext=now+30; b->pathLen=b->pathPending=0;
                b->pathAt=0; *moving=0; return;
            }
            if (n > 0) { memcpy(b->path, out, (size_t)n * 12); b->pathLen = n; b->pathIdx = path_nearest(b->path, n, b->pos); memcpy(b->pathGoal, dest, 12); b->pathAt = now; b->pathPending = 0; b->pgAt = 0; }
            else if (deferred) b->pathPending = 1;
            else { b->pathPending = 0; b->pathLen = 0; b->pathAt = now; memcpy(b->pathGoal, dest, 12);
                if (dGoal < 45) indoor_request(dest, "no grid route to it");   /* 1.6.3 */
                /* 1.6.9: no route because the bot stands on an island of the grid (rubble, a ledge, a roof, a bank the map
                   never linked): walk to the nearest ground on the connected map - however far - and plan from there,
                   instead of walking straight at the goal off any route */
                if (now > b->islandAt && !navg_main_area(b->pos)) {
                    b->islandAt = now + 6;
                    if (navg_main_near(b->pos, 150, b->island) && dist2d(b->island, b->pos) > 1.0f) {
                        memcpy(b->detour, b->island, 12); b->detourUntil = now + fminf(30.0f, 4.0f + dist2d(b->pos, b->island) / 2.5f); b->islandUntil = b->detourUntil;
                        static int il; if (il++ < 20 || g_cfg.verbose) rt_log("move: %s has no route from (%.0f, %.0f, %.0f) - off the connected map; back to it %.0f m away first", b->name, b->pos[0], b->pos[1], b->pos[2], dist2d(b->pos, b->island));
                    }
                } }
        }
    }
    if (b->pathLen) {
        int before = b->pathIdx;
        while (b->pathIdx < b->pathLen - 1 && foot_turn(b->pos,&b->path[b->pathIdx*3],&b->path[(b->pathIdx+1)*3],2.0f)) b->pathIdx++;
        if (b->pathIdx != before) b->pgAt = 0;   /* new waypoint: restart the progress check */
        memcpy(target, &b->path[b->pathIdx * 3], 12);
        if (b->pathIdx == b->pathLen - 1 && dist3(b->pos, target) < 1.5f && line_clear(b->pos,dest)) { b->pathLen = 0; memcpy(target, dest, 12); }
    }
    if (now < b->islandUntil && dist2d(b->pos, b->island) < 1.5f) { b->islandUntil = 0; b->detourUntil = 0; b->pathAt = 0; b->pathLen = 0; }   /* 1.6.9: on the map again - a route from here */
    if (now < b->detourUntil) memcpy(target, b->detour, 12);
    *wayDist = dist2d(b->pos, target);
    if (*wayDist < 1.2f && dGoal < 2.0f && !otherFloor) return;
    /* Partial route ends before the goal: request an extension from here.
       Keep stuck recovery active for blocked doors and offset objectives. */
    if (*wayDist<1.0f && now>=b->detourUntil && !otherFloor && b->pathLen &&
        b->pathIdx==b->pathLen-1 && fabsf(target[1]-b->pos[1])<0.65f){
        if(now-b->rejoinPlanAt>1.5){
            b->pathAt=now-100; b->rejoinPlanAt=now;
        }
        memcpy(target,dest,12); *wayDist=dGoal;
    }
    if(otherFloor && *wayDist<1.2f && now>=b->detourUntil &&
       b->pathLen && b->pathIdx==b->pathLen-1 && now-b->pathAt>=2.2){
        b->pathLen=0; b->pathAt=0;
        indoor_request(dest,"route ended on a different floor");
        return;
    }
    *moveHeading = heading_to(b->pos, target);
    *moving = 1;
}

static int obstacle_ahead(Bot *b, float h) { return !ray_free(b->pos, h, 1.7f, 0.45f) || !ray_free(b->pos, h, 1.7f, 1.1f); }

/* Stuck = no progress towards the current waypoint. Jitter or recovery strafing does not reset it.
   Escalation: knife the obstacle (fences and other destructible cover break) -> strafe/back off and jump ->
   mark the cells blocked and re-plan -> side-step detour -> another objective. */
static void stuck_check(Bot *b, double now, int moving, float moveHeading, float wayDist)
{
    if (!moving || b->knifeLeft > 0) { memcpy(b->progressPos, b->pos, 12); b->progressAt = now; b->pgAt = 0; return; }
    if (b->pgAt == 0 || wayDist < b->pgBest - 0.8f) { b->pgBest = wayDist; b->pgAt = now; }
    int noProgress = now - b->pgAt > 3.0;
    if (now - b->progressAt < 1.0 && !noProgress) return;
    float moved = dist2d(b->pos, b->progressPos);
    memcpy(b->progressPos, b->pos, 12); b->progressAt = now;
    if (!noProgress && moved > 0.6f) { if (now - b->recoverUntil > 6) b->stuckCount = 0; return; }
    b->pgAt = now; b->pgBest = wayDist;
    if (now < b->recoverUntil || now < b->detourUntil - 3) return;
    b->stuckCount++;
    if (b->stuckCount == 1 && g_cfg.learn && b->lspot < 0) {   /* remember the spot; what gets us through is learned */
        b->lspot = learn_stuck_event(b->pos, moveHeading); b->lspotAt = now; memcpy(b->lspotPos, b->pos, 12); b->lspotHeading = moveHeading; b->lastAct = -1;
    }
    if (b->stuckCount == 1 && obstacle_ahead(b, moveHeading)) {
        b->knifeLeft = 3; b->knifeAt = now; b->knifeHeading = moveHeading;   /* fence or similar right in front */
        b->lastAct = LA_KNIFE;
    } else {
        b->recoverUntil = now + 1.0; b->recoverStrafe = rt_randf() < 0.5f ? -1.0f : 1.0f; b->recoverBack = b->stuckCount >= 2;
        b->lastAct = b->recoverBack ? LA_BACK : LA_DETOUR;
        if(vault_face(b->pos,moveHeading,obstacle_profile(b->pos,moveHeading,1.3f)) && now-b->vaultAt>1.4){
            press(b,BC2_EiaJump); b->vaultAt=now; b->lastAct=LA_JUMP;
        }
    }
    if (b->stuckCount == 2) navg_reprobe(b->pos, 6.0f);   /* look again: a wall blown open, rubble, a wreck */
    if (b->stuckCount >= 3) {
        /* AltBotMod V18: never block links where a soldier is in the way (a teammate in a doorway) or on stairs -
           blocking a stairwell kept every bot on one floor */
        int crowded = 0, stairs = 0;
        for (int i = 0; i < g_world.obs.count && !crowded; i++) { const BC2ObservedPlayer *p = &g_world.obs.players[i];
            if (p->pointer != b->player && p->soldierValid && p->transformValid && p->health > 0 && dist2d(p->position, b->pos) < 1.8f && fabsf(p->position[1] - b->pos[1]) < 2.0f) crowded = 1; }
        if (b->pathLen && b->pathIdx < b->pathLen && fabsf(b->path[b->pathIdx * 3 + 1] - b->pos[1]) > 0.8f) stairs = 1;
        if (b->inOn) stairs = 1;   /* on a surveyed way in: never cut the grid there */
        float ahead[3] = {b->pos[0] + sinf(moveHeading) * 3, b->pos[1], b->pos[2] + cosf(moveHeading) * 3};
        if (!crowded && !stairs) navg_blocked(b->pos, ahead);
        b->pathLen = 0; b->pathAt = 0;
    }
    if (b->stuckCount >= 3) {   /* side-step: a point 8-14 m to one side that is reachable by ray */
        for (int k = 0; k < 6; k++) {
            float h = moveHeading + (k & 1 ? 1.0f : -1.0f) * randr(1.1f, 2.2f), d = randr(8, 14);
            if (ray_free(b->pos, h, d, 1.0f) && walk_heading(b->pos,h,3)) {
                b->detour[0] = b->pos[0] + sinf(h) * d; b->detour[1] = b->pos[1]; b->detour[2] = b->pos[2] + cosf(h) * d;
                b->detourUntil = now + 4.5; b->lastAct = LA_DETOUR; break;
            }
        }
    }
    if (b->stuckCount >= 6) {   /* this spot will not let us through: re-plan around it; only repeated failures change the flag */
        b->stuckCount = 0; b->detourUntil = 0; b->pathLen = 0; b->pathAt = 0;
        if (now - b->giveUpAt > 90) b->giveUps = 0;
        b->giveUps++; b->giveUpAt = now;
        b->owOn = 0; b->viaOn = 0;   /* a sniper spot / flank route that cannot be reached is dropped */
        if (b->rtOn) { rn_foot_failed(b->rtId); b->rtOn = 0; b->rtPickAt = now + 15; }   /* 1.7.0 */
        if (b->lspot >= 0) { learn_stuck_result(b->lspot, -1, 0); b->lspot = -1; }
        if (b->giveUps >= 2 && learn_near_water(b->pos, 40)) {   /* 1.6: wading round a harbour (Valparaiso's defenders) - start again */
            rt_log("bot %s: stuck at the water's edge near (%.0f, %.0f, %.0f) - redeploying it", b->name, b->pos[0], b->pos[1], b->pos[2]);
            b->giveUps = 0; b->redeploy = 1; b->frozenSince = now;
        } else if (b->giveUps >= 3 && b->aFlag >= 0 && now - b->trapAt < 200 && dist2d(b->pos, b->trapPos) < 15) {
            /* 1.8.4: the same spot a second time - it is trapped there (live: one bot logged it 4 times in 3 minutes
               within 3 m, another flag never got it out) - start again */
            rt_log("bot %s: trapped near (%.0f, %.0f, %.0f) - redeploying it", b->name, b->pos[0], b->pos[1], b->pos[2]);
            b->giveUps = 0; b->redeploy = 1; b->frozenSince = now; b->trapAt = 0;
        } else if (b->giveUps >= 3 && b->aFlag >= 0) {
            b->trapAt = now; memcpy(b->trapPos, b->pos, 12);
            rt_log("bot %s: can't get through near (%.0f, %.0f, %.0f) three times - another flag for 40 s", b->name, b->pos[0], b->pos[1], b->pos[2]);
            b->avoidCp = b->aFlag; b->avoidUntil = now + 40; b->giveUps = 0;
            b->goalCp = -1; b->haveGoal = 0; b->aFlag = -1; b->aRole = OBJ_NONE; g_directorAt = 0;
        } else if (g_cfg.verbose) rt_log("bot %s: blocked near (%.0f, %.0f, %.0f) - re-planning", b->name, b->pos[0], b->pos[1], b->pos[2]);
    }
}

/* ---------------------------------------------------------------- equipment */
enum { EQ_IDLE, EQ_SELECTING, EQ_USING, EQ_RELEASING, EQ_RETURNING };
static uint32_t slot_data(uint32_t soldier, int slot)
{
    uint32_t start, end, weapon, data;
    if (slot < 0 || slot >= 16 || !eng_u32(soldier + 0x2d8, &start) || !eng_ptr(start) ||
        !eng_u32(soldier + 0x2dc, &end) || end < start || end-start > 64 ||
        (unsigned)slot >= (end-start)/4 || !eng_u32(start + slot*4, &weapon) ||
        !eng_ptr(weapon) || !eng_u32(weapon+4, &data)) return 0;
    return data;
}
/* Read both the loaded magazine and the reserve. A zero reserve alone still
   leaves a usable gun. A missing firing object means unknown ammunition. */
static int slot_rounds(uint32_t soldier,int slot,int *loaded,int *reserve)
{
    uint32_t begin,end,weapon,firing;
    if (!eng_u32(soldier+0x2d8,&begin) || !eng_ptr(begin) || !eng_u32(soldier+0x2dc,&end) ||
        end<begin || end-begin>64 || (unsigned)slot>=(end-begin)/4 ||
        !eng_u32(begin+slot*4,&weapon) || !eng_ptr(weapon) ||
        !eng_u32(weapon+0x10,&firing) || !eng_ptr(firing)) return 0;
    int counts[2];
    if (!eng_read(firing+0x7c,counts,sizeof counts) || counts[0]<0 || counts[0]>4096 ||
        counts[1]<0 || counts[1]>4096) return 0;
    *loaded=counts[0]; *reserve=counts[1]; return 1;
}
#include "lead.inc"
#include "marksmanship.inc"
static void inspect_inventory(Bot *b,double now)
{
    uint32_t launcher=slot_data(b->soldier,2),tool=slot_data(b->soldier,5),side=slot_data(b->soldier,1);
    uint32_t primary=slot_data(b->soldier,0);
    if (b->primaryData!=primary || b->inventoriedLife!=b->soldier || b->launcherData!=launcher || b->toolData!=tool || b->sideData!=side) {
        uint32_t kit=0,begin=0,end=0;
        b->canSense=0;
        b->flame=flame_primary(b->primaryFamily);
        memset(b->gunKey,0,sizeof b->gunKey);b->scoped=0;b->aimProfile=-1;b->aimUntil=0;b->practiceCredit=0;
        b->hasAT=b->hasGL=b->canRepair=b->canRevive=b->hasPistol=0;
        if (eng_u32(b->player+PL_SOLDIER_DAT,&kit) && eng_ptr(kit) &&
            eng_u32(kit+SED_WEAPON_UNLOCKS+8,&begin) && eng_u32(kit+SED_WEAPON_UNLOCKS+12,&end) &&
            eng_ptr(begin) && end>=begin && end-begin<=160*12 && (end-begin)%12==0) {
            for (uint32_t e=begin;e<end;e+=12) {
                uint32_t asset,data,slot;
                if (!eng_u32(e,&slot) || (slot!=0 && slot!=2 && slot!=5 && slot!=1) || !eng_u32(e+4,&asset) ||
                    !eng_ptr(asset) || !eng_u32(asset+0x50,&data) || !data ||
                    data!=(slot==0?primary:slot==2?launcher:slot==5?tool:side)) continue;
                char path[160]; if (!eng_string(asset+ASSET_NAME,path,sizeof path)) continue;
                const char *name=strrchr(path,'/'); name=name?name+1:path;
                if(slot<=1){
                    primary_family(path,b->gunKey[slot]);
                    for(char *s=b->gunKey[slot];*s;s++)if(isspace((unsigned char)*s))*s='_';
                    if(!slot){b->flame=flame_primary(name);b->scoped=scoped_weapon(b->gunKey[0]);}
                }
                if (slot==5) b->canSense=strstr(name,"MotionSensor")!=NULL;
                if (slot==1) b->hasPistol=!strstr(name,"Tracer");
                if (slot==5) b->canRepair=strstr(name,"PowerTool")!=NULL || strstr(name,"Repair")!=NULL;
                if (slot==2) {
                    if (g_cfg.verbose) rt_log("inventory: %s slot 2 %s",b->name,name);
                    b->hasAT=strstr(name,"RPG") || strstr(name,"Gustaf") || strstr(name,"M136") || strstr(name,"LAW") || strstr(name,"M72");
                    b->hasGL=(strstr(name,"_rgl_") || strstr(name,"M79")) && !strstr(name,"smk") && !strstr(name,"shg");
                    b->canRevive=strstr(name,"Defib")!=NULL;
                }
            }
            if (g_cfg.verbose)
                rt_log("inventory: %s team %d flame=%d GL=%d AT=%d sensor=%d defib=%d",
                       b->name,b->team,b->flame,b->hasGL,b->hasAT,b->canSense,b->canRevive);
            b->primaryData=primary; b->inventoriedLife=b->soldier; b->launcherData=launcher; b->toolData=tool; b->sideData=side;
        }
    }
    int loaded,reserve;
    b->primaryEmpty=slot_rounds(b->soldier,0,&loaded,&reserve) && !loaded && !reserve;
    if (!b->primaryEmpty) b->seekingDrop=0;
    b->combatSlot=b->primaryEmpty && b->hasPistol && slot_rounds(b->soldier,1,&loaded,&reserve) && loaded+reserve>0;
    if (b->hasAT || b->hasGL) {
        int old=b->rockets;
        b->rockets=slot_rounds(b->soldier,2,&loaded,&reserve)?loaded+reserve:0;
        if (b->hasAT && old>0 && !b->rockets) bot_chat(b,now,CHAT_ROCKETS,NULL);
    }
    if (b->primaryEmpty && now>=b->requestAt) {
        bot_chat(b,now,CHAT_LOW_AMMO,NULL); b->requestAt=now+18;
    }
    int equipped=eng_soldier_weapon(b->soldier);
    if (b->eqState==0 && equipped==b->combatSlot && slot_rounds(b->soldier,equipped,&loaded,&reserve) &&
        !loaded && reserve>0 && now>=b->reloadUntil) { press(b,BC2_EiaReload); b->reloadUntil=now+1.5; }
    b->inventoryAt=now+0.5;
}
typedef struct AmmoDrop { uint32_t entity,level,owner; int team,kind; float pos[3]; double seen; uint64_t notified; } AmmoDrop;
static AmmoDrop ammoDrops[96];
void bots_note_drop(uint32_t bag,unsigned team,uint32_t owner,int kind)
{
    if (team<1 || team>4) return;
    int idx=0; double now=rt_now();
    for (int i=0;i<96;++i) {
        if (ammoDrops[i].entity==bag) { idx=i; break; }
        if (ammoDrops[i].seen<ammoDrops[idx].seen) idx=i;
    }
    AmmoDrop *d=&ammoDrops[idx];
    if (!eng_entity_position(bag,d->pos)) return;
    if (d->entity!=bag || d->owner!=owner || d->kind!=kind || d->level!=g_world.levelSerial || now-d->seen>4)
        d->notified=0;
    d->kind=kind; d->owner=owner;
    d->entity=bag; d->level=g_world.levelSerial; d->team=(int)team; d->seen=now;
}
static const AmmoDrop *nearest_ammo(const Bot *b,double now,float radius)
{
    const AmmoDrop *best=NULL;
    for (int i=0;i<96;++i) {
        const AmmoDrop *d=&ammoDrops[i];
        if (!d->entity || d->kind!=BAG_AMMO || d->team!=b->team || d->level!=g_world.levelSerial || now-d->seen>2) continue;
        float range=dist3(b->pos,d->pos);
        if (range<radius) { best=d; radius=range; }
    }
    return best;
}
static int needs_supply(const Bot *b, const BC2ObservedPlayer *p, int kind)
{
    if (!p->inGame || !p->soldierValid || !p->transformValid || p->entry || p->pointer == b->player ||
        (int)p->team != b->team || p->health <= 0) return 0;
    if (kind == BAG_MED) return p->health < (g_cfg.hardcore ? 54 : 90);
    uint32_t weapon;
    int ammo = eng_primary_reserve(p->controllable, &weapon);
    return kind == BAG_AMMO && ammo >= 0 && ammo <= 10;
}
static void find_supply_target(Bot *b,double now)
{
    b->supplyKind = BAG_NONE; b->routeBag=0; b->stagedBag=0;
    float best = 1e9f;
    for (int slot = 0; slot < 16; ++slot) {
        uint32_t data = slot_data(b->soldier, slot);
        if (!data) continue;
        int kind = BAG_NONE;
        for (int team=1; team<=4 && !kind; ++team)
            for (int k=0; k<g_world.kitCount[team] && !kind; ++k) {
                const KitInfo *kit = &g_world.kits[team][k];
                if (data == kit->bagData[BAG_MED]) kind=BAG_MED;
                if (data == kit->bagData[BAG_AMMO]) kind=BAG_AMMO;
            }
        if (!kind) continue;
        int routeDue=b->haveGoal && b->pathLen>1 && now>=b->routeBagAt && dist3(b->pos,b->routeBagPos)>32;
        if (!b->supplyKind && kind==BAG_AMMO && (b->primaryEmpty || routeDue) && !nearest_ammo(b,now,24)) {
            b->routeBag=1; b->supplyKind=kind; b->supplySlot=slot; b->supplyData=data;
        }
        for (int i=0; i<g_world.obs.count; ++i) {
            const BC2ObservedPlayer *p = &g_world.obs.players[i];
            float distance = dist3(b->pos, p->position);
            if (distance>(p->isAI?22:55) || !p->inGame || !p->soldierValid || !p->transformValid ||
                p->entry || p->health<=0 || p->pointer==b->player || (int)p->team!=b->team) continue;
            int needed=needs_supply(b,p,kind);
            int stage=!needed && !p->isAI && distance<20 && now>=b->humanBagAt;
            if (!needed && !stage) continue;
            float score=distance+(p->isAI?90:stage?60:0);
            if (score>=best) continue;
            b->stagedBag=stage;
            best = score; b->routeBag=0;
            b->supplyPlayer=p->pointer; b->supplyId=p->id; b->supplySoldier=p->controllable;
            b->supplyKind=kind; b->supplySlot=slot; b->supplyData=data;
        }
    }
}
static const BC2ObservedPlayer *supply_target(Bot *b)
{
    int idx = world_find_player(b->supplyPlayer,b->supplyId);
    if (idx < 0) return NULL;
    const BC2ObservedPlayer *p = &g_world.obs.players[idx];
    if (p->controllable!=b->supplySoldier) return NULL;
    if (b->stagedBag && !p->isAI && p->inGame && p->soldierValid && p->transformValid &&
        !p->entry && p->health>0 && (int)p->team==b->team) return p;
    return needs_supply(b,p,b->supplyKind) ? p : NULL;
}
static int eq_start(Bot *b, double now, int selectAction, double useFor, int pitchMode, float pitch, int backAction)
{
    if (!g_cfg.equipment || b->eqState != EQ_IDLE) return 0;
    int slot=selectAction==BC2_EiaDynamicGadget1?5:2;
    uint32_t data=slot_data(b->soldier,slot);
    if (!data || data!=(slot==5?b->toolData:b->launcherData) || !eng_soldier_set_weapon(b->soldier,slot)) return 0;
    b->eqExpectedSlot=slot; b->eqExpectedData=data; b->supplyKind=BAG_NONE;
    b->eqState = EQ_SELECTING; b->eqAt = now; b->eqSelect = selectAction; b->eqUseFor = useFor;
    b->eqPitchMode = pitchMode; b->eqPitch = pitch; b->eqBackAction = backAction;
    return 1;
}
/* returns 1 while equipment owns the trigger */
static int eq_update(Bot *b, double now)
{
    if (b->supplyKind && (b->eqState == EQ_SELECTING || b->eqState == EQ_USING)) {
        const BC2ObservedPlayer *p = b->routeBag ? NULL : supply_target(b);
        int valid = (b->routeBag || (p && dist3(b->pos,p->position) <= 4)) &&
            eng_soldier_weapon(b->soldier) == b->supplySlot && slot_data(b->soldier,b->supplySlot) == b->supplyData;
        if (!valid || (b->eqState == EQ_USING && now-b->eqAt > b->eqUseFor)) {
            b->levels[BC2_EiaFire] = 0;
            b->eqState = EQ_RELEASING; b->eqAt = now;
            return 1;
        }
        if (b->eqState==EQ_USING) {
            static unsigned fired[3];
            if (fired[b->supplyKind]++<4) rt_log("supplies: %s uses verified gadget %d",b->name,b->supplySlot);
            b->levels[BC2_EiaFire]=1;
            return 1;
        }
    }
    if (!b->supplyKind && (b->eqState==EQ_SELECTING || b->eqState==EQ_USING) &&
        (eng_soldier_weapon(b->soldier)!=b->eqExpectedSlot || slot_data(b->soldier,b->eqExpectedSlot)!=b->eqExpectedData)) {
        b->levels[BC2_EiaFire]=0; b->eqState=EQ_RETURNING; b->eqAt=now;
        eng_soldier_set_weapon(b->soldier,b->combatSlot); return 1;
    }
    switch (b->eqState) {
    case EQ_SELECTING: if (now - b->eqAt > 0.8) { b->eqState = EQ_USING; b->eqAt = now; } return 1;
    case EQ_USING:
        b->levels[BC2_EiaFire] = 1;
        if (now - b->eqAt > b->eqUseFor) {
            b->levels[BC2_EiaFire]=0;
            b->eqState = EQ_RETURNING; b->eqAt = now;
            /* back to the primary by selecting it (1.6): SwitchPrimaryWeapon steps to the NEXT weapon - from the launcher
               that is the repair tool, which engineers then carried into fights */
            if (b->eqBackAction == BC2_EiaSwitchPrimaryWeapon && b->soldier && eng_soldier_set_weapon(b->soldier, 0)) {}
            else press(b, b->eqBackAction);
        }
        return 1;
    case EQ_RELEASING:
        b->levels[BC2_EiaFire]=0;
        if (now-b->eqAt>0.85) {
            eng_soldier_set_weapon(b->soldier,b->combatSlot);
            b->supplyKind=BAG_NONE; b->eqState=EQ_RETURNING; b->eqAt=now;
        }
        return 1;
    case EQ_RETURNING: if (now - b->eqAt > 0.7) b->eqState = EQ_IDLE; return 1;
    default: return 0;
    }
}

/* ---------------------------------------------------------------- revive */
static const BC2ObservedPlayer *downed_teammate(Bot *b, float maxd)
{
    const BC2ObservedPlayer *best = NULL; float bd = maxd;
    for (int i = 0; i < g_world.obs.count; i++) {
        const BC2ObservedPlayer *p = &g_world.obs.players[i];
        if (p->pointer==b->player || (int)p->team != b->team || !p->soldierValid || !p->transformValid || p->health > 0) continue;
        float d = dist3(b->pos, p->position) + (p->isAI ? 12 : 0); if (d < bd) { bd = d; best = p; }
    }
    return best;
}
/* human teammates within r (hurt below hurtBelow, if > 0) */
static int humans_near(Bot *b, float r, float hurtBelow)
{
    int n = 0;
    for (int i = 0; i < g_world.obs.count; i++) {
        const BC2ObservedPlayer *p = &g_world.obs.players[i];
        if (p->isAI || (int)p->team != b->team || !p->soldierValid || !p->transformValid || p->health <= 0 || p->entry) continue;
        if (hurtBelow > 0 && p->health >= hurtBelow) continue;
        if (dist2d(b->pos, p->position) < r) n++;
    }
    return n;
}
/* ---------------------------------------------------------------- vehicles (0.7.1, experimental)
   Passengers: a bot near a ground vehicle with a teammate driving gets in a free seat and rides towards
   its flag, getting out close to it (or when the ride stops). Drivers (Vehicles=2): a bot whose flag is
   far takes an empty ground vehicle near it, waits a moment for passengers, learns the controls with a
   short test (which input steers, which way), then drives the route to its flag and gets out there.
   Seats are entered through ServerPlayer::enterVehicle and left through the same call ChangeVehicle uses.
   Helicopters, boats and emplacements are never used. */
enum { HS_TEST_LIFT, HS_TEST_PITCH, HS_TEST_ROLL, HS_TEST_YAW, HS_CLIMB, HS_CRUISE, HS_LAND, HS_GROUND, HS_LOITER, HS_EXIT };
typedef struct DriveCalib { uint32_t data; int ok, steerAction; float steerSign, fwdSign; float collSign, pitchSign, rollSign, yawSign; int crashes, rollAction, yawAction, tryAlt, air, fails, presetGround, presetHeli, pvScore, pvBack; } DriveCalib;
static DriveCalib g_calib[48]; static int g_calibN;
static uint32_t g_vehClaim[MAX_VEH]; static int g_vehClaimBot[MAX_VEH]; static double g_vehClaimUntil[MAX_VEH];

static DriveCalib *calib_for(uint32_t data, int create)
{
    for (int i = 0; i < g_calibN; i++) if (g_calib[i].data == data) return &g_calib[i];
    if (!create || g_calibN >= (int)(sizeof g_calib / sizeof *g_calib)) return NULL;
    DriveCalib *c = &g_calib[g_calibN++]; memset(c, 0, sizeof *c); c->data = data; return c;
}
static int veh_tracked(const char *n)
{
    static const char *k[] = {"M1A2", "ABRAMS", "T90", "T-90", "BMD", "BRADLEY", "M3A3", "BMP", "M48", "T54", "T-54", "TANK"};
    char u[64]; int i = 0; for (; n[i] && i < 63; i++) u[i] = (char)toupper((unsigned char)n[i]); u[i] = 0;
    for (unsigned j = 0; j < sizeof k / sizeof *k; j++) if (strstr(u, k[j])) return 1;
    return 0;
}
static int veh_aa(const char *n)
{
    char u[64]; int i = 0; for (; n[i] && i < 63; i++) u[i] = (char)toupper((unsigned char)n[i]); u[i] = 0;
    return strstr(u, "VADS") || strstr(u, "TUNGUSKA") || strstr(u, "2S6");
}
static int veh_armoured(const char *n)
{
    static const char *k[] = {"M1A2", "ABRAMS", "T90", "T-90", "BMD", "BRADLEY", "M3A3", "BMP", "M48", "T54", "T-54", "TANK", "APC", "IFV", "BTR", "M113", "CV90"};
    char u[64]; int i = 0; for (; n[i] && i < 63; i++) u[i] = (char)toupper((unsigned char)n[i]); u[i] = 0;
    for (unsigned j = 0; j < sizeof k / sizeof *k; j++) if (strstr(u, k[j])) return 1;
    return 0;
}
static const VehicleInfo *veh_info(uint32_t e) { for (int i = 0; i < g_world.vehCount; i++) if (g_world.veh[i].entity == e) return &g_world.veh[i]; return NULL; }
static int veh_claimed(uint32_t e, Bot *b, double now)
{
    for (int i = 0; i < MAX_VEH; i++) if (g_vehClaim[i] == e && now < g_vehClaimUntil[i] && g_vehClaimBot[i] != (int)(b - g_bots)) return 1;
    return 0;
}
static void veh_claim(uint32_t e, Bot *b, double now, double secs)
{
    int slot = -1;
    for (int i = 0; i < MAX_VEH; i++) if (g_vehClaim[i] == e || now >= g_vehClaimUntil[i]) { slot = i; if (g_vehClaim[i] == e) break; }
    if (slot >= 0) { g_vehClaim[slot] = e; g_vehClaimBot[slot] = (int)(b - g_bots); g_vehClaimUntil[slot] = now + secs; }
}
/* 1.6.8: a vehicle its crew left for want of a route (no drivable route, waited 25 s, no progress) is left alone for a
   while. 1.6.7 let the next bot - or the same one, "back to the ride we came in" - board it again 6 s later, wait 25 s
   and get out: the vehicle parked at a freshly taken flag held its team there for the rest of the round. 1.6.10: 45 s
   (was 90) - with routes kept and the planner no longer restarting, a vehicle left once is often drivable soon after. */
static uint32_t g_vehBan[MAX_VEH]; static double g_vehBanUntil[MAX_VEH];
static int veh_banned(uint32_t e, double now) { for (int i = 0; i < MAX_VEH; i++) if (g_vehBan[i] == e && now < g_vehBanUntil[i]) return 1; return 0; }
static void veh_ban(uint32_t e, double now, double secs)
{
    if (!e) return;
    int slot = 0; for (int i = 0; i < MAX_VEH; i++) { if (g_vehBan[i] == e) { slot = i; break; } if (g_vehBanUntil[i] < g_vehBanUntil[slot]) slot = i; }
    g_vehBan[slot] = e; g_vehBanUntil[slot] = now + secs;
}
/* crews (1.0.1): live 1.0 had RU bots deploy at the flags while their T-90s and Mi-28 sat at the base. A bot whose flag
   is far away may deploy at the spawn next to an idle vehicle of its team and take it (up to 3 drivers and every
   helicopter per team). */
static DriveCalib *calib_for(uint32_t data, int create);
static int rush_vehicle_assignment(const Bot *b)
{
    if (b->aFlag < 0 || b->aFlag >= g_world.cpCount) return 0;
    const CapturePoint *cp = &g_world.cps[b->aFlag];
    return cp->isObj && !cp->locked;
}

static int crew_spawn(Bot *b, const int *cand, int n, const float *to)
{
    int rush = rush_vehicle_assignment(b);
    if (g_cfg.vehicles < 2 || b->cls == CLS_RECON || (rush && g_world.cps[b->aFlag].armed)) return -1;
    double now = rt_now();
    int drivers = 0; for (int k = 0; k < MAX_BOTS; k++) if (g_bots[k].used && g_bots[k].team == b->team && g_bots[k].vehRole == VR_DRIVER) drivers++;
    int bestK = -1; float bestD = 1e30f; uint32_t bestV = 0;
    for (int i = 0; i < g_world.vehCount; i++) {
        const VehicleInfo *v = &g_world.veh[i];
        if (v->team != b->team || v->seats < 1) continue;
        const DriveCalib *cc = calib_for(v->data, 0);
        int heli = v->kind == VK_HELI || (cc && cc->air);
        if (heli ? !g_cfg.helicopters : (v->kind != VK_GROUND && v->kind != VK_UNKNOWN)) continue;
        if (!heli && !navg_ready()) continue;   /* 1.6.8: no drive map yet */
        if (!heli && drivers >= 5) continue;
        if (cc && (cc->ok < 0 || cc->crashes >= 3)) continue;
        if (eng_vehicle_occupant(v->entity, 0) || veh_claimed(v->entity, b, now) || veh_banned(v->entity, now)) continue;
        VehicleInfo nv; if (!world_vehicle_read(v->entity, &nv)) continue;
        for (int k = 0; k < n; k++) {
            const SpawnPoint *sp = &g_world.spawns[cand[k]]; if (!sp->posValid) continue;
            float d = dist2d(sp->pos, nv.pos);
            if (d > (heli ? 120 : 75) || (!heli && dist2d(sp->pos, to) < (rush ? 30 : 180))) continue;
            if (heli) d -= 150; /* crew the empty team aircraft before a closer truck */
            if (d < bestD) { bestD = d; bestK = cand[k]; bestV = v->entity; }
        }
    }
    if (bestK < 0 || (!rush && rt_randf() > (veh_armoured(veh_info(bestV) ? veh_info(bestV)->name : "") || (veh_info(bestV) && veh_info(bestV)->kind == VK_HELI) ? 0.95f : 0.6f))) return -1;
    b->lastVeh = bestV; veh_claim(bestV, b, now, 40); b->vehCheckAt = 0; b->crewBoard = 1;
    return bestK;
}
static int player_team(uint32_t p) { for (int i = 0; i < g_world.obs.count; i++) if (g_world.obs.players[i].pointer == p) return (int)g_world.obs.players[i].team; return 0; }
static int veh_armoured(const char *n);
/* 1.8.3: crewed enemy tanks and IFVs make engineers (launchers) much more likely - live 1.8.2, a human in a T-90 met
   25 engineers in 137 deployments and was hardly ever rocketed */
static int enemy_vehicle_count(int team)
{
    int n = 0;
    for (int i = 0; i < g_world.vehCount; i++) {
        const VehicleInfo *v = &g_world.veh[i];
        for (int s2 = 0; s2 < v->seats; s2++) { uint32_t o = eng_vehicle_occupant(v->entity, s2); int tm = o ? player_team(o) : 0; if (tm > 0 && tm != team) { n++; break; } }
    }
    return n;
}
static int life_class(const Bot *b)
{
    int vehicles = enemy_vehicle_count(b->team);
    if (vehicles > 0) {
        int eng = 0, all = 0;
        for (int i = 0; i < MAX_BOTS; i++) if (g_bots[i].used && g_bots[i].team == b->team && &g_bots[i] != b) { all++; eng += g_bots[i].cls == CLS_ENGINEER; }
        float want = fminf(0.55f, 0.3f + 0.1f * vehicles);
        if (eng < all * want && rt_randf() < 0.7f) return CLS_ENGINEER;
    }
    return (int)(rt_rand() % CLS_COUNT);
}
static Bot *bot_of_player(uint32_t p) { for (int i = 0; i < MAX_BOTS; i++) if (g_bots[i].used && g_bots[i].player == p) return &g_bots[i]; return NULL; }

/* on foot: decide whether to board something; sets b->vehicle/seat/vehRole (boarding) */
static int name_has(const char *,const char *);
static int is_attack_helicopter(const char *);
#include "aircrew.inc"
static int veh_on_ground(const float *pos)
{
    float up[3] = {pos[0], pos[1] + 1.0f, pos[2]}, down[3] = {pos[0], pos[1] - 3.5f, pos[2]}, h[3], n[3];
    return eng_ray(up, down, h, n);
}
/* ---------------------------------------------------------------- boats (1.5)
   The navigation grid has no water on the Vietnam maps (the rays go through it), so a boat finds its way by looking:
   water is where the riverbed is well below the hull (or the ray hits a flat surface at the hull's height). The driver
   steers for the heading with the longest run of water that still points at the flag, and beaches it near the flag. */
static int boat_water_at(float x, float z, float wy)
{
    float a[3] = {x, wy + 3.0f, z}, c[3] = {x, wy - 6.0f, z}, h[3], n[3];
    if (!eng_ray(a, c, h, n)) return 1;                        /* nothing within 6 m under the surface: deep water */
    if (h[1] < wy - 0.9f) return 1;                            /* riverbed well below the boat */
    if (fabsf(h[1] - wy) < 0.35f && n[1] > 0.97f) return 1;    /* the water surface itself */
    return 0;
}
static float boat_run(const float *from, float hd, float wy, float maxLen)
{
    float len = 0;
    for (float d = 4; d <= maxLen; d += 4) { if (!boat_water_at(from[0] + sinf(hd) * d, from[2] + cosf(hd) * d, wy)) break; len = d; }
    float a[3] = {from[0], wy + 1.2f, from[2]}, e[3] = {from[0] + sinf(hd) * len, wy + 1.2f, from[2] + cosf(hd) * len}, h[3], n[3];
    if (len > 0 && eng_ray(a, e, h, n)) len = fmaxf(0, fminf(len, dist2d(a, h) - 2));   /* rocks, piers, bridges at deck height */
    return len;
}
static int boat_useful(const VehicleInfo *v, const float *flag)
{
    VehicleInfo nv; if (!world_vehicle_read(v->entity, &nv)) return 0;
    if (dist2d(nv.pos, flag) < 120) return 0;
    float to = heading_to(nv.pos, flag);
    for (int k = -2; k <= 2; k++) if (boat_run(nv.pos, to + k * 0.5f, nv.pos[1], 40) >= 28) return 1;
    return 0;
}
/* vehicle health (1.5): +0x34 like a soldier's; the most seen for each vehicle is taken as its full health */
static uint32_t g_vhE[96]; static float g_vhMax[96];
/* Tell a human when they are within reach of a physical bot-deployed bag.
   This runs on the next player tick, outside the bag update callback. */
static void announce_nearby_bags(double now)
{
    static double checkAt,heardAt[64];
    if (!g_cfg.botChat || now<checkAt) return;
    checkAt=now+0.4;
    for (int i=0;i<g_world.obs.count;++i) {
        const BC2ObservedPlayer *p=&g_world.obs.players[i];
        if (p->isAI || !p->inGame || p->entry || !p->soldierValid || !p->transformValid ||
            p->health<=0 || p->id>=64 || now<heardAt[p->id]) continue;
        uint64_t bit=1ULL<<p->id;
        for (unsigned k=0;k<sizeof ammoDrops/sizeof *ammoDrops;++k) {
            AmmoDrop *d=&ammoDrops[k];
            if (!d->entity || d->level!=g_world.levelSerial || d->team!=(int)p->team ||
                now-d->seen>1.5 || (d->notified&bit) || dist3(p->position,d->pos)>8) continue;
            Bot *owner=bot_of_player(d->owner);
            if (owner && owner->team==d->team && eng_send_chat(p->pointer,owner->name,
                d->kind==BAG_MED?"Medkit on the ground near you.":"Ammo box on the ground near you.",0)) {
                d->notified|=bit; heardAt[p->id]=now+12;
                rt_log("supplies: %s notified human slot %u of %s %.1f m away",owner->name,p->id,
                    d->kind==BAG_MED?"medkit":"ammo box",dist3(p->position,d->pos));
                break;
            }
        }
    }
}
/* Previous completed rounds only. A trial is a firing window against one soldier.
   Use matched enemy kill credits, never disappearance or an assumed hit. */
static int range_band(float d){return d<30?0:d<70?1:2;}
static int crew_group(const VehicleInfo *v,int seat){
    if(!v)return 9;
    if(v->kind==VK_HELI)return seat?8:7;
    if(v->kind==VK_EMPLACE)return 10;
    return veh_armoured(v->name)?(seat?6:5):9;
}
static float range_cost(int group,float distance){
    static int loaded;static float cost[11][3];
    if(!loaded){
        loaded=1;char path[1200];rt_nav_cache_path("combat-prior",path,1200);
        char *ext=strrchr(path,'.');if(ext)strcpy(ext,".txt");
        FILE *fp=fopen(path,"r");int g,j,n=0;float f;
        if(fp){while(fscanf(fp,"%d%d%f",&g,&j,&f)==3)
            if(g>=0&&g<11&&j>=0&&j<3&&f>=.94f&&f<=1.06f){cost[g][j]=f;n++;}
            fclose(fp);rt_log("combat prior: %d range adjustments",n);}
    }
    float k=cost[group][range_band(distance)];return k>0?k:1;
}
static void trial_fire(Bot *b,double now,int group,float distance,uint32_t player){
    if(!player || !b->soldier)return;
    if(b->trialTarget==player && b->trialLife==b->soldier && b->trialGroup==group && now-b->trialAt<1)return;
    mark_fire(b,group,distance,player);
    b->trialAt=now;b->trialGroup=group;b->trialBand=range_band(distance);
    b->trialTarget=player;b->trialLife=b->soldier;
    rt_log("combat window %d %d",group,b->trialBand);
}
void bots_credit_enemy_kill(uint32_t killer,uint32_t victim)
{
    Bot *b=bot_of_player(killer);
    uint32_t team,vt;
    if (!killer || !victim || !b || !b->score.object || !eng_u32(victim,&vt) || vt!=RB(VA_PLAYER_VT) ||
        !eng_u32(victim+PL_TEAM,&team) || !team || team==(unsigned)b->team) return;
    if (b->vehicle && b->vehRole && b->seat>=0 && b->vFireAt>0 && rt_now()-b->vFireAt<1.5) {
        const VehicleInfo *v=veh_info(b->vehicle);
        if(v && b->seat<v->seats && eng_vehicle_occupant(v->entity,b->seat)==b->player)
            { rt_log("crew result %d %d %d",b->team,b->seat,b->vgCat); rt_log("crew kill %08x %s team %d seat %d at %.1f %.1f victim %08x last input %.2f",v->entity,v->name,b->team,b->seat,v->pos[0],v->pos[2],victim,rt_now()-b->vFireAt); }
    }
    if(b->trialTarget==victim && b->trialLife==b->soldier && rt_now()-b->trialAt<=1.5){
        mark_kill(b);rt_log("combat credit %d %d",b->trialGroup,b->trialBand);b->trialTarget=0;
    }
    eng_credit_bot_kill(&b->score);
}
void bots_supply_received(int kind, uint32_t receiver, uint32_t soldier, uint32_t bag)
{
    Bot *b = bot_of_player(receiver);
    double now = rt_now();
    if (!b || soldier != b->soldier || (b->lastBag == bag && now-b->lastThanks < 60)) return;
    b->thanking=kind; b->thankedSoldier=soldier; b->thanksUntil=now+7;
    b->lastBag=bag; b->lastThanks=now;
}
static float veh_max_health(const VehicleInfo *v)
{
    int k = 0; for (; k < 96; k++) if (g_vhE[k] == v->entity) break;
    if (k == 96) { k = (int)(rt_rand() % 96); for (int j = 0; j < 96; j++) if (!g_vhE[j]) { k = j; break; } g_vhE[k] = v->entity; g_vhMax[k] = 0; }
    if (v->healthOk && v->health > g_vhMax[k]) g_vhMax[k] = v->health;
    return g_vhMax[k];
}
static int veh_needs_repair(const VehicleInfo *v, float below)
{
    if (!v->healthOk) return 0;
    float mx = veh_max_health(v);
    return mx > 1 && v->health < mx * below && v->health > 0;
}
static uint32_t repair_target(Bot *b, float range)
{
    uint32_t best = 0; float bd = range;
    for (int i = 0; i < g_world.vehCount; i++) {
        const VehicleInfo *v = &g_world.veh[i];
        if (v->kind != VK_GROUND && v->kind != VK_UNKNOWN && v->kind != VK_HELI && v->kind != VK_BOAT && v->kind != VK_EMPLACE) continue;
        VehicleInfo nv; if (!world_vehicle_read(v->entity, &nv)) continue;
        float d = dist2d(b->pos, nv.pos); if (d > bd || fabsf(nv.pos[1] - b->pos[1]) > 3) continue;
        int mineSide = v->team == b->team, enemyIn = 0;
        for (int s2 = 0; s2 < nv.seats; s2++) { uint32_t o = eng_vehicle_occupant(v->entity, s2); if (!o) continue; int tm = player_team(o); if (tm == b->team) mineSide = 1; else if (tm > 0) enemyIn = 1; }
        if (!mineSide || enemyIn || !veh_on_ground(nv.pos)) continue;
        if (!veh_needs_repair(&nv, 0.8f)) continue;
        /* standing still (parked at a flag, waiting): it moved under 1 m since the last scan of it */
        if (dist2d(nv.pos, v->pos) > 1.5f) continue;
        bd = d; best = v->entity;
    }
    return best;
}
/* stationary weapons (1.5): a bot near an empty one takes it when no enemy is close to it and there is something to
   shoot at from it - defending a flag, or enemies further out than 40 m */
static void emplacement_consider(Bot *b, double now, int engaging, float tdist)
{
    if (!g_cfg.emplacements || !g_cfg.vehicles || b->vehRole || b->reviveP || now < b->emplUntil) return;
    b->emplUntil = now + 2.0;
    if (engaging && tdist < 40) return;   /* close fights are fought on foot */
    int bestV = -1; float bestD = 22;
    for (int i = 0; i < g_world.vehCount; i++) {
        const VehicleInfo *v = &g_world.veh[i];
        if (v->kind != VK_EMPLACE || (v->team && v->team != b->team)) continue;
        float d = dist2d(b->pos, v->pos); if (d > bestD || fabsf(v->pos[1] - b->pos[1]) > 4) continue;
        if (eng_vehicle_occupant(v->entity, 0) || veh_claimed(v->entity, b, now) || !eng_vehicle_seat_allowed(v->entity, b->player, 0)) continue;
        if (v->entity == b->emplSkipEnt && now < b->emplSkipUntil) continue;
        int nClose = 0, nFar = 0, seen = 0; float gunEye[3] = {v->pos[0], v->pos[1] + 1.6f, v->pos[2]};
        for (int k = 0; k < g_world.obs.count; k++) { const BC2ObservedPlayer *t = &g_world.obs.players[k];
            if (t->team < 1 || (int)t->team == b->team || !t->soldierValid || !t->transformValid || t->health <= 0) continue;
            float e = dist2d(t->position, v->pos); if (e < 30) nClose++; else if (e < 220) { nFar++;
                /* 1.8.4: only a gun that can see one of them (an enemy behind a hill is nothing to shoot) */
                if (!seen && nFar <= 4) { float tp[3] = {t->position[0], t->position[1] + 1.2f, t->position[2]}; if (los_clear(gunEye, tp, 1.5f)) seen = 1; } } }
        if (nClose || (!seen && !b->holding && !engaging)) continue;
        bestD = d; bestV = i;
    }
    if (bestV < 0 || rt_randf() > 0.6f) return;
    b->vehicle = g_world.veh[bestV].entity; b->seat = 0; b->vehRole = VR_GUNNER; b->vehEnterUntil = now + 12; b->vehSince = 0;
    veh_claim(b->vehicle, b, now, 20);
}
static void vehicle_consider(Bot *b, double now, int engaging)
{
    if (!g_cfg.vehicles || engaging || b->reviveP || now < b->vehCheckAt || b->aFlag < 0 || b->aFlag >= g_world.cpCount) return;
    b->vehCheckAt = now + 1.5;
    if (b->vehRole) return;
    float distFlag = dist2d(b->pos, g_world.cps[b->aFlag].pos);
    int rush = rush_vehicle_assignment(b);
    if (rush && g_world.cps[b->aFlag].armed) return;
    if (distFlag < (rush ? 30 : 60) && !b->crewBoard) return;
    int bestV = -1, bestSeat = -1, bestRole = 0; float bestD = 1e30f;
    for (int i = 0; i < g_world.vehCount; i++) {
        const VehicleInfo *v = &g_world.veh[i];
        const DriveCalib *ac = calib_for(v->data, 0);
        int heli = v->kind == VK_HELI || (ac && ac->air), ground = !heli && (v->kind == VK_GROUND || v->kind == VK_UNKNOWN);   /* unnamed ones are tested by driving */
        if (!heli && v->kind == VK_BOAT && g_cfg.boats) ground = 1;   /* boats: only when there is water towards the flag (below) */
        if (!(ground || (heli && g_cfg.helicopters))) continue;
        if (veh_banned(v->entity, now)) continue;   /* 1.6.8: no route from where it stands - walk the route instead */
        int mine = v->entity == b->lastVeh;
        /* 1.6.10: the other side's vehicles are theirs - unless it is standing empty (abandoned): BC2 lets anyone take an
           empty vehicle, and 1.6.9 bots walked past every enemy tank left by the road */
        int empty = 1; for (int s2 = 0; s2 < v->seats && s2 < 8; s2++) if (eng_vehicle_occupant(v->entity, s2)) { empty = 0; break; }
        if (v->team && v->team != b->team && !mine && !(empty && !heli && v->kind != VK_EMPLACE)) continue;
        /* back to the ride we came in, from further away; 1.6.10: an empty vehicle (to drive) from up to 100 m, armour 140 m -
           60 m left the vehicles abandoned out on the map standing all round */
        float d = dist2d(b->pos, v->pos), reach = mine ? 120 : heli ? 80 : 60;
        if (empty && !heli && g_cfg.vehicles >= 2) reach = fmaxf(reach, veh_armoured(v->name) ? 140.0f : 100.0f);
        if (d > reach || (rush && !mine && d > distFlag * 0.65f)) continue;
        if (v->kind == VK_BOAT) {   /* (cached a few seconds per boat and flag: it costs rays) */
            static uint32_t be[16]; static int bf[16], bu[16]; static double bt[16]; int k = 0, slot = -1;
            for (; k < 16; k++) if (be[k] == v->entity && bf[k] == b->aFlag) break;
            if (k == 16 || now > bt[k]) { if (k == 16) { slot = (int)(rt_rand() % 16); k = slot; } be[k] = v->entity; bf[k] = b->aFlag; bt[k] = now + 6; bu[k] = boat_useful(v, g_world.cps[b->aFlag].pos); }
            if (!bu[k]) continue;
        }
        uint32_t driver = eng_vehicle_occupant(v->entity, 0);
        if (!driver && g_cfg.vehicles >= 2 && !veh_claimed(v->entity,b,now) && eng_vehicle_seat_allowed(v->entity,b->player,0)) {
            const DriveCalib *cc = calib_for(v->data, 0); if (cc && (cc->ok < 0 || cc->crashes >= 3)) continue;
            if (heli) {
                if ((!mine && distFlag < (rush ? 30 : 80)) || !veh_on_ground(v->pos)) continue;
            } else {
                if (!navg_ready() && v->kind != VK_BOAT) continue;   /* 1.6.8: no drive map yet (first round on a map) - no route to drive */
                /* 1.6.10: 60 / 70 m (was 80 / 110): Panama Canal's flags are 94-166 m apart, so the vehicle that appears at a
                   flag just taken was mostly left standing - the next flag was "too close" to be worth driving to */
                if (distFlag < (rush ? 30 : veh_armoured(v->name) ? 60 : 70)) { if (g_cfg.verbose && d < 30 && now > b->pathFailLogAt) { b->pathFailLogAt = now + 30;
                    rt_log("vehicles: %s leaves '%s' %.0f m away - its flag %c is only %.0f m off", b->name, v->name, d, 'A' + b->aFlag, distFlag); } continue; }
                int drivers = 0; for (int k = 0; k < MAX_BOTS; k++) if (g_bots[k].used && g_bots[k].team == b->team && g_bots[k].vehRole == VR_DRIVER) drivers++;
                if (drivers >= 5 || (!rush && !mine && !veh_armoured(v->name) && rt_randf() > 0.8f)) continue;   /* armour is always taken */
            }
            if (mine && b->crewBoard) { bestV=i; bestD=d; bestSeat=0; bestRole=VR_DRIVER; break; }
            if (d < bestD) { bestD = d; bestV = i; bestSeat = 0; bestRole = VR_DRIVER; }
        }
    }
    if (bestV < 0) return;
    b->vehicle = g_world.veh[bestV].entity; b->seat = bestSeat; b->vehRole = bestRole; b->vehEnterUntil = now + (bestD > 40 ? 30 : 14); b->vehSince = 0;
    if (bestRole == VR_DRIVER) veh_claim(b->vehicle, b, now, 35);
}

/* on foot, boarding: walk to the vehicle, get in when close. Returns the walk target or NULL. */
static const float *vehicle_board(Bot *b, double now)
{
    if (!b->vehRole || b->vehSince) return NULL;
    const VehicleInfo *v = veh_info(b->vehicle);
    if(v && b->vehRole==VR_PASSENGER && air_gun(v,b->seat)){
        uint32_t pilot=eng_vehicle_occupant(v->entity,0);
        if(!pilot || player_team(pilot)!=b->team || eng_player_controlled(pilot)!=v->entity)v=NULL;
    }
    if (!v || now > b->vehEnterUntil || eng_vehicle_occupant(v->entity, b->seat) || (b->vehRole == VR_PASSENGER && !eng_vehicle_occupant(v->entity, 0))) {
        b->vehRole = VR_NONE; b->vehicle = 0; b->vehCheckAt = now + 8; return NULL;
    }
    /* a crew that deployed at the vehicle's spawn gets straight in (the HQ spawns sit up to ~75 m from the vehicles and
       1.1's crews spent a minute walking down to them); if the game wants us closer, walk */
    int fast = b->crewBoard && dist2d(b->pos, v->pos) < 90;
    b->crewBoard = 0;
    if(b->vehRole==VR_PASSENGER && air_gun(v,b->seat)){
        if(dist3(b->pos,v->pos)>4.5f)return v->pos;
        if(!eng_vehicle_seat_allowed(v->entity,b->player,b->seat))return v->pos;
    }else if (!fast && dist2d(b->pos, v->pos) > 4.5f) return v->pos;
    if (eng_enter_vehicle(b->player, v->entity, b->seat)) {
        b->vehSince = now; b->vehEnterUntil = 0; b->vehProgressAt = now; b->vehProgressDist = 1e30f; b->steerCalib = 0; b->reverseUntil = 0; b->unpinTries = 0;
        b->pathLen = 0; b->pathPending = 0; b->pathAt = 0; memcpy(b->pathFrom, v->pos, 12); b->noRouteSince = 0; b->routeWaitSince = 0;   /* 1.6.6 */
        memcpy(b->calibStart, v->pos, 12); b->calibAt = now;
        rt_log("vehicles: %s gets in '%s' as %s (seat %d)", b->name, v->name, b->vehRole == VR_DRIVER ? "driver" : air_gun(v,b->seat)?"gunner":"passenger", b->seat);
        if (b->vehRole == VR_DRIVER) veh_claim(v->entity, b, now, 600);
    } else if (fast) { return v->pos;   /* too far for the game: walk over */
    } else {
        static int fails; if (fails++ < 6) rt_log("vehicles: %s could not enter '%s' seat %d", b->name, v->name, b->seat);
        b->vehRole = VR_NONE; b->vehicle = 0; b->vehCheckAt = now + 15;
    }
    return NULL;
}

static void leave_seat(Bot *b, double now, const char *why, int driverless)
{
    /* never out of a vehicle in the air (1.1: a bot got out of a helicopter mid-flight and floated off): a pilot lands
       first, a passenger waits for the ground */
    { VehicleInfo av; if (b->vehicle && world_vehicle_read(b->vehicle, &av)) {
        float up[3] = {av.pos[0], av.pos[1] + 0.5f, av.pos[2]}, dn[3] = {av.pos[0], av.pos[1] - 4.0f, av.pos[2]}, h[3], n[3];
        if (!driverless && !(av.kind==VK_BOAT && b->vehRole==VR_PASSENGER) && !eng_ray(up, dn, h, n)) {
            if (b->airHoldLogged++ < 1) rt_log("vehicles: %s stays in - in the air (%s)", b->name, why);
            if (b->vehRole == VR_DRIVER && b->hState != HS_EXIT) { b->hState = HS_EXIT; b->hStateAt = now; }
            return;
        } } }
    b->airHoldLogged = 0;
    b->lastVeh = b->vehicle; b->vehZoneAt = 0; b->vehWaitUntil = 0; b->vehParkAt = 0;
    int ok = eng_exit_vehicle(b->player);
    if (!ok) press(b, BC2_EiaChangeVehicle);
    if (!ok && !driverless && ++b->exitFails >= 4) {   /* the game does not let go of it: give up on the vehicle state */
        rt_log("vehicles: %s could not get out of the vehicle (%s) - left as it is", b->name, why);
        b->exitFails = 0; b->vehRole = VR_NONE; b->vehicle = 0; b->vehSince = 0; b->vehCheckAt = now + 60; b->lastVeh = 0;
        b->exitBlockUntil = now + 45;   /* ride it out quietly for a while (1.1 retried every 3 s forever) */
        return;
    }
    if (ok || b->exitFails == 1) rt_log("vehicles: %s gets out (%s)%s", b->name, why, ok ? "" : " - exit call refused, pressing ChangeVehicle");
    if (ok) { b->exitFails = 0; b->vehRole = VR_NONE; b->vehicle = 0; b->vehCheckAt = now + 6; b->pathLen = 0; b->stuckCount = 0; b->frozenSince = now; }
    else b->vehEnterUntil = now + 1.0;   /* retry shortly */
}

static void vehicle_leave(Bot *b, double now, const char *why)
{
    leave_seat(b, now, why, 0);
}

/* ---------------------------------------------------------------- shooting from vehicles (1.0.1)
   Targets: enemy soldiers on foot and enemy-crewed vehicles in sight. Turrets: the first bot in each seat of a vehicle
   type finds its turret (turret.c: which transform turns when it moves an input, and which input / which way), then
   aims it with a P controller on the turret's angle relative to the hull and fires when it is on target. A seat
   without a turret that can be found falls back: a ground vehicle's driver turns the hull onto the target. */
float tur_rel0(int i); float tur_pit0(int i);
typedef struct TurretCal { uint32_t data, calVeh; int seat, state, yawAct, pitchAct, havePitch; float yawSign, pitchSign, yawOff, pitchOff; TurPath yaw, pitch;
    int fails, guessTries;
    int pitchRetry; double retryAt, lastUsed, reportAt, brakeUntil, waitSince;
} TurretCal;
static TurretCal g_turCal[MAX_VEH*3];
static int g_turOwner=-1;
static double g_turOwnerAt;

/* A second tank of the same type must never suspend a ready driver's gun. */
static TurretCal *turcal_for(const VehicleInfo *vi,int seat,int create,double now)
{
    static unsigned level;
    if (level!=g_world.levelSerial) {
        memset(g_turCal,0,sizeof g_turCal);
        level=g_world.levelSerial;
        g_turOwner=-1;
        tur_done();
    }
    TurretCal *oldest=NULL;
    for (unsigned i=0;i<sizeof g_turCal/sizeof *g_turCal;i++) {
        TurretCal *t=&g_turCal[i];
        if (t->data==vi->data && t->calVeh==vi->entity && t->seat==seat) {
            t->lastUsed=now;
            return t;
        }
        if (!oldest || t->lastUsed<oldest->lastUsed) oldest=t;
    }
    if (!create || (oldest->calVeh && now-oldest->lastUsed<5)) return NULL;
    *oldest=(TurretCal){.data=vi->data,.calVeh=vi->entity,.seat=seat,.lastUsed=now};
    return oldest;
}

static int same_axis(const TurPath *a,const TurPath *b)
{
    return a->row==b->row && a->local==b->local && a->depth==b->depth &&
           !memcmp(a->off,b->off,(a->depth+1)*sizeof a->off[0]);
}

/* Only use a settled reference for this exact model, seat and transform. */
static int reference_axis(const TurretCal *t,const TurPath *path,float *offset)
{
    for (unsigned i=0;i<sizeof g_turCal/sizeof *g_turCal;i++) {
        const TurretCal *other=&g_turCal[i];
        if (other!=t && other->state==1 && other->data==t->data && other->seat==t->seat &&
            !other->guessTries && same_axis(path,&other->yaw)) {
            *offset=other->yawOff;
            return 1;
        }
    }
    return 0;
}
/* line of sight from a vehicle: the ray starts outside its own hull (from inside it hit the vehicle itself, so 1.1's
   gunners never saw anyone) */
static int veh_los(const float *eye, const float *target, float targetRadius)
{
    float d[3] = {target[0] - eye[0], target[1] - eye[1], target[2] - eye[2]}, len = sqrtf(d[0] * d[0] + d[1] * d[1] + d[2] * d[2]);
    if (len < 7) return los_clear(eye,target,fminf(targetRadius,len*0.35f));
    float k = fminf(5.5f, len * 0.4f) / len, st[3] = {eye[0] + d[0] * k, eye[1] + d[1] * k, eye[2] + d[2] * k};
    return los_clear(st, target, targetRadius);
}
/* 1.7.7: candidates nearest first, and at most VT_LOS line-of-sight checks a pick. 1.7.6 checked every enemy closer than
   the best so far in roster order - with tank guns reaching 450 m that would be dozens of rays 3x a second per gunner.
   Enemy vehicles count as 0.7x as far (armour first). */
#include "crew.inc"
#include "mg325.inc"
#define VT_LOS 5
static int vehicle_target(Bot *b, const float *pos, float range, float *out, int *isVeh, int groundOnly)
{
    struct { float d, c[3], r; uint32_t ref; int veh; } cand[96]; int cn = 0;
    const VehicleInfo *own=veh_info(b->vehicle);
    int tank=own && veh_tracked(own->name);
    Bot *partner=NULL;
    if(own && own->seats>1 && (tank || own->kind==VK_HELI)){
        partner=bot_of_player(eng_vehicle_occupant(own->entity,b->seat==0?1:0));
        if(partner && (partner==b || partner->vehicle!=b->vehicle || partner->team!=b->team ||
           partner->state!=BS_ALIVE || partner->engageUntil<=roadTime))partner=NULL;
    }
    int airGunner=groundOnly && air_gun(own,b->seat);
    int mg=armour_mg(own,b->seat);
    float eye[3] = {pos[0], pos[1] + 2.2f, pos[2]};
    if(mg)for(int j=0;j<3;j++)eye[j]=pos[j]+own->up[j]*mg_height(own->name);
    for (int i = 0; i < g_world.obs.count && cn < 96; i++) {
        const BC2ObservedPlayer *t = &g_world.obs.players[i];
        if (t->team < 1 || (int)t->team > nteams() || (int)t->team == b->team || !t->soldierValid || !t->transformValid || t->health <= 0) continue;
        if (t->entry) continue; /* Track the occupied vehicle at its live position. */
        float d = dist3(t->position, pos); if (d > range || d < 3) continue;
        if(d>25)d*=range_cost(crew_group(own,b->seat),d);
        if(mg || tank || airGunner || groundOnly) {
            Bot *op=t->isAI?bot_of_player(t->pointer):NULL;
            int danger=op && op->hasAT && op->rockets>0 && op->atOn && op->atVeh==b->vehicle;
            int duplicate=partner && !partner->tTgtVeh && partner->tTgtRef==t->pointer;
            int held=!b->tTgtVeh && b->tTgtRef==t->pointer,firing=aiming_at_hull(t,pos);
            d=crew_score(d,tank && b->seat==0,danger,firing,held,duplicate);
            if(mg)d=mg_priority(d,dist3(t->position,pos),danger,firing,held);
        }
        cand[cn].d = d; cand[cn].c[0] = t->position[0]; cand[cn].c[1] = t->position[1] + 1.2f; cand[cn].c[2] = t->position[2];
        cand[cn].r = 0.65f; cand[cn].ref = t->pointer; cand[cn].veh = 0; cn++;
    }
    for (int i = 0; i < g_world.vehCount && cn < 96; i++) {
        const VehicleInfo *v = &g_world.veh[i];
        if (mg && veh_armoured(v->name)) continue;
        if (groundOnly && (v->kind==VK_HELI || v->kind==VK_FIXED)) continue;
        if (v->kind == VK_FIXED && v->seats <= 1) continue;
        uint32_t occ = 0; for (int s2 = 0; s2 < v->seats && !occ; s2++) occ = eng_vehicle_occupant(v->entity, s2);
        if (!occ) continue;
        int tm = player_team(occ); if (tm < 1 || tm == b->team) continue;
        VehicleInfo now; if (!world_vehicle_read(v->entity, &now)) continue;
        float d = dist3(now.pos, pos) * 0.7f; if (d > range || d < 3) continue;
        /* Give pilots clear vehicle targets and tank drivers enemy armour
           priority when sorting otherwise eligible targets for visibility. */
        /* Finish slewing onto a vehicle when alternatives are similarly ranked. */
        if (b->tTgtVeh && b->tTgtRef==v->entity)
            d*=tank && roadTime>=b->tac.gunLockAt && roadTime-b->tac.gunLockAt<1.4 ? 0.62f : 0.82f;
        if (tank && b->seat==0 && veh_armoured(v->name)) d-=range;
        else if ((groundOnly && !airGunner) || (tank && veh_armoured(v->name))) d*=0.35f;
        cand[cn].d = mg ? range*2+d : d; cand[cn].c[0] = now.pos[0]; cand[cn].c[1] = now.pos[1] + 1.5f; cand[cn].c[2] = now.pos[2];
        cand[cn].r = 4.5f; cand[cn].ref = v->entity; cand[cn].veh = 1; cn++;
    }
    if (airGunner) {
        /* Prefer a target the gun can follow on this pass. A vehicle behind
           the helicopter must not monopolize the turret while infantry is ahead. */
        VehicleInfo live;
        if (world_vehicle_read(own->entity,&live)) {
            for (int i=0; i<cn; ++i) {
                float forward=0;
                for (int j=0; j<3; ++j) forward+=(cand[i].c[j]-pos[j])*live.fwd[j];
                if(air_guns(own)==2){
                    float side=0;for(int j=0;j<3;j++)side+=(cand[i].c[j]-pos[j])*live.right[j];
                    if((b->seat==1?side:-side)<0)cand[i].d*=4;
                }else if (forward<0) cand[i].d*=3;
            }
        }
    }
    for (int k = 0, checks = 0; k < cn && checks < ((airGunner || mg) ? 2*VT_LOS : tank && b->seat==0 ? VT_LOS+2 : VT_LOS); k++) {
        int m = k; for (int j = k + 1; j < cn; j++) if (cand[j].d < cand[m].d) m = j;   /* (next nearest) */
        if (m != k) { __typeof__(cand[0]) tmp = cand[k]; cand[k] = cand[m]; cand[m] = tmp; }
        checks++;
        if (!veh_los(eye, cand[k].c, cand[k].r)) continue;
        if(!crew_clear(b,eye,cand[k].c,dist3(pos,cand[k].c)/(groundOnly && !airGunner?150.0f:500.0f),
                       groundOnly && !airGunner?7.0f:0))continue;
        memcpy(out, cand[k].c, 12); *isVeh = cand[k].veh; b->tTgtRef = cand[k].ref; b->tTgtVeh = cand[k].veh;
        return 1;
    }
    return 0;
}
/* direction from the gun to the target as angles in the hull frame */
static void hull_angles(const VehicleInfo *vi, const float *from, const float *to, float flip, float *rel, float *pit)
{
    float d[3] = {(to[0] - from[0]) * flip, (to[1] - from[1]) * flip, (to[2] - from[2]) * flip};
    float l0 = d[0] * vi->right[0] + d[1] * vi->right[1] + d[2] * vi->right[2];
    /* 1.8.1: up is up - 1.0.1 to 1.8.0 flipped the height too on a vehicle whose hull axis runs backwards (flip -1), so
       its gun went up for a target below it and down for one above: "they aim too high" */
    float l1 = ((to[0] - from[0]) * vi->up[0] + (to[1] - from[1]) * vi->up[1] + (to[2] - from[2]) * vi->up[2]);
    float l2 = d[0] * vi->fwd[0] + d[1] * vi->fwd[1] + d[2] * vi->fwd[2];
    *rel = atan2f(l0, l2); *pit = atan2f(l1, hypotf(l0, l2));
}
/* returns 1 while the seat's turret test is running (a driver holds still for it) */
static int turret_calibrating(Bot *b) { return b->tStage > 0 && g_turOwner == (int)(b - g_bots); }
static void turret_release(Bot *b) { if (g_turOwner == (int)(b - g_bots)) { g_turOwner = -1; tur_done(); } b->tStage = 0; }

/* the turret test for this bot's seat; returns the calibration once known */
/* VIEW: the seat's own aim direction (the input's yaw / pitch, what the mouse moves) - BC2 turrets may simply follow it */
#define TUR_VIEW_YAW 100
#define TUR_VIEW_PITCH 101
static void tur_apply(Bot *b, int act, float v)
{
    if (act == TUR_VIEW_YAW) { b->yaw = b->tBaseYaw + v; while (b->yaw < 0) b->yaw += TWO_PI; while (b->yaw >= TWO_PI) b->yaw -= TWO_PI; }
    else if (act == TUR_VIEW_PITCH) b->pitch = fmaxf(-1.2f, fminf(1.2f, b->tBasePitch + v * 0.5f));
    else if (act >= 0 && act < BC2_EiaUndefined) b->levels[act] = v;
}
static TurretCal *turret_think(Bot *b, double now, const VehicleInfo *vi, int seat, int steerAct)
{
    TurretCal *t = turcal_for(vi,seat,1,now);
    if (!t) return NULL;
    /* Finish an active pass before braking for an optional turret test. */
    if(seat==0 && b->bypassN && !turret_calibrating(b))return t->state>0?t:NULL;
    if(t->state==1 && !t->havePitch && seat==0 && veh_tracked(vi->name) &&
       now>=t->retryAt && b->tSpeed<1 && (now>b->engageUntil || now-b->vFireAt>4) && g_turOwner<0){
        t->pitchRetry=1;t->state=0;
    }
    int mg=armour_mg(vi,seat);
    /* Give the main gun first use of a quiet hull. Avoid starving the
       gunner when the driver keeps a distant contact indefinitely. */
    if(seat==1 && !t->state && !b->tStage && vi->kind==VK_GROUND && veh_tracked(vi->name)){
        Bot *driver=bot_of_player(eng_vehicle_occupant(vi->entity,0));
        if(driver && driver->vehicle==vi->entity && driver->engageUntil>now){
            if(!t->waitSince)t->waitSince=now;
            if(now-t->waitSince<4 || (driver->tTgtVeh && dist3(vi->pos,driver->tTarget)<65))return NULL;
        }
    }
    if (t->state) { if (b->tStage) turret_release(b); return t->state > 0 ? t : NULL; }
    /* 1.8.3: a light vehicle's driver has no gun (live: 'Cav' counted as armour - its driver ran the turret test again
       and again, sitting still in the seat each time, and blocked every other vehicle's test meanwhile) */
    /* (1.8.4: not a stationary gun - its seat 0 is the gunner; 1.8.3 skipped their test too) */
    if (seat == 0 && vi->kind != VK_HELI && vi->kind != VK_EMPLACE && !veh_armoured(vi->name) && !veh_aa(vi->name)) {
        t->state = -1; rt_log("vehicles: '%s' seat 0 - light vehicle, the driver just drives (no turret test)", vi->name[0] ? vi->name : "?"); return NULL; }
    if (now < t->retryAt) return NULL;   /* 1.8.0: a failed test is tried again later (on another vehicle, after a pause) */
    int me = (int)(b - g_bots);
    if (g_turOwner >= 0 && g_turOwner != me && now - g_turOwnerAt < 40 && g_bots[g_turOwner].used && g_bots[g_turOwner].vehicle) return NULL;   /* someone else is testing */
    int heli = vi->kind == VK_HELI;
    if (!heli && seat == 0 && b->tSpeed > 1.5f) {
        if (b->tStage) turret_release(b);
        if (veh_armoured(vi->name) && (t->brakeUntil==0 || now>t->brakeUntil+15))
            t->brakeUntil=now+2.0;
        return NULL;
    }
    /* Prefer a quiet start, then complete the hull-relative three-push
       measurement. Restarting at each acceleration starves moving crews. */
    if (!heli && seat==1 && b->tSpeed>2.5f && !turret_calibrating(b)) {
        if (!t->waitSince) t->waitSince=now;
        if (now-t->waitSince<(mg?3:10)) return NULL;
    }
    t->waitSince=0;
    if (heli) { const DriveCalib *hc = calib_for(vi->data, 0); if (!hc || hc->ok <= 0) return NULL; }   /* helicopters: after the pilot's own test */
    if (g_turOwner != me) { g_turOwner = me; g_turOwnerAt = now; b->tStage = 0; tur_done(); }
    /* live 1.2: the Abrams, T-90 and AH-64 gunner turrets turn with Roll and elevate with Pitch - tried first */
    static const int yawList[2][5] = {{BC2_EiaRoll, TUR_VIEW_YAW, BC2_EiaCameraYaw, BC2_EiaYaw, -1}, {BC2_EiaRoll, TUR_VIEW_YAW, BC2_EiaYaw, BC2_EiaCameraYaw, -1}};
    static const int pitchList[4] = {BC2_EiaPitch, TUR_VIEW_PITCH, BC2_EiaCameraPitch, -1};
    const int *yl = yawList[seat == 0 ? 0 : 1];
    double tt = now - b->tAt;
    switch (b->tStage) {
    case 0: case 1: {
        int abrams=seat==0 && (name_has(vi->name,"ABRAMS") || name_has(vi->name,"M1A2"));
        int expanded=abrams || (mg && t->fails>0);
        int r = tur_search(vi->entity, vi->pos, expanded?48:120,expanded);
        if (r < 0) { if(mg){t->fails++;t->retryAt=now+4;}
            else if (!heli && veh_armoured(vi->name) && seat<=1) t->retryAt=now+12+seat*3;
            else if (++t->fails>=3 || (seat!=1 || heli)) t->state=-1;
            else t->retryAt=now+45; rt_log("vehicles: '%s' seat %d - no turret transform found (%s)", vi->name, seat, t->state ? "holding fire" : "tried again later"); turret_release(b); return NULL; }
        if (r == 0) { b->tStage = 1; return NULL; }

        t->havePitch = 0; t->pitchOff = 0;   /* (a re-test starts clean: 1.7.9 kept the last test's elevation part) */
        if (!b->tLogged++) rt_log("vehicles: '%s' seat %d - %d candidate transform(s), testing the turret inputs", vi->name, seat, r);
        if(t->pitchRetry==1){
            float r0,p0;t->pitchRetry=0;
            if(tur_read(vi->entity,&t->yaw,vi,&r0,&p0)){
                b->tStage=5;b->tAct=b->tBase=0;b->tAt=now;
                tur_reset_noise();tur_baseline(vi->entity,vi);return NULL;
            }
        }
        /* 1.8.2: first look straight ahead along the hull and give a turret that follows the aim 1.5 s to come round:
           live, IFV turrets were found "turned 149 / 160 / -123 degrees when tested" (left where the gunner had been
           looking), and the forward offset guessed from that put their guns 30-60 degrees off the target */
        { const DriveCalib *dc = calib_for(vi->data, 0); float fh = vi->heading + (dc && dc->fwdSign < 0 ? PI : 0);
          b->yaw = yaw_from_heading(fh); b->pitch = 0; }
        b->tStage = 2; b->tAct = 0; b->tAt = now + (mg?.18:1.3); tur_baseline(vi->entity, vi); return NULL; }
    case 2:   /* settle (the last input still lands for a frame or two), then drop anything that moves by itself */
        if (tt < 0) return NULL;
        if (tt < 0.2) { b->tBase = 0; return NULL; }
        if (!b->tBase) { b->tBase = 1; tur_baseline(vi->entity, vi); return NULL; }
        if (tt < (mg?.36:.6)) return NULL;
        tur_mark_noisy(vi->entity, vi, 0.04f, 0);
        b->tBaseYaw = b->yaw; b->tBasePitch = b->pitch;
        while (yl[b->tAct] >= 0 && yl[b->tAct] == steerAct) b->tAct++;
        if (yl[b->tAct] < 0 || (mg && b->tAct>0 && t->fails<2)) {
            /* 1.8.0: three tries before giving up on the seat for the round (live: the Abrams's main gun failed once - a
               moving or shaken vehicle - and its driver turned the hull at targets for the rest of the round) */
            /* (a tank's or IFV's main gun; 1.8.4: and a ground vehicle's machine-gun seat (seat 1) - live 1.8.2, every T-90 and
               Abrams MG seat failed one test, tested on the move, and fired blind for the rest of the round) */
            if(mg){t->fails++;t->retryAt=now+4;}
            else if (!heli && veh_armoured(vi->name) && seat<=1) t->retryAt=now+12+seat*3;
            else if (++t->fails>=3 || (seat!=1 || heli)) t->state=-1;
            else t->retryAt=now+45;
            rt_log("vehicles: '%s' seat %d - no input turned a turret%s", vi->name, seat, t->state ? "" : " - tried again later");
            turret_release(b); return NULL; }
        b->tStage = 3; b->tAt = now; return NULL;
    case 3: {
        tur_apply(b, yl[b->tAct], 0.6f);
        float amt; int c = tur_moved(vi->entity, vi, 0, &amt);
        if (c >= 0 && fabsf(amt) > (mg?.095f:.15f)) { b->tCand = c; b->tD1 = amt; b->tStage = 4; b->tAt = now; return NULL; }
        if (tt > (mg?.85:1.6)) { tur_apply(b, yl[b->tAct], 0); b->tAct++; b->tStage = 2; b->tAt = now; tur_baseline(vi->entity, vi); }
        return NULL; }
    case 4: {   /* back the other way: it has to follow */
        tur_apply(b, yl[b->tAct], yl[b->tAct] == TUR_VIEW_YAW ? 0.0f : -0.6f);
        float back = tur_change(vi->entity, vi, b->tCand, 0);
        if (fabsf(back) < fabsf(b->tD1) * 0.4f) { b->tStage = 10; b->tAt = now; return NULL; }   /* and once more the first way */
        if (tt > (mg?.85:2.0)) { tur_apply(b, yl[b->tAct], 0); b->tAct++; b->tStage = 2; b->tAt = now; tur_baseline(vi->entity, vi); }
        return NULL; }
    case 10: {   /* third push: something else moving by chance (another seat's turret) does not follow three times */
        tur_apply(b, yl[b->tAct], 0.6f);
        float again = tur_change(vi->entity, vi, b->tCand, 0);
        if (again * b->tD1 > 0 && fabsf(again) > fabsf(b->tD1) * 0.7f) {
            tur_apply(b, yl[b->tAct], 0);
            const TurPath *pp = tur_path(b->tCand); if (!pp) { t->state = -1; turret_release(b); return NULL; }
            t->yaw = *pp; t->yawAct = yl[b->tAct]; t->yawSign = b->tD1 > 0 ? 1.0f : -1.0f;
            /* 1.6.4: the part's own forward axis need not be the gun's (a model turned 90 or 180 degrees): BC2 spawns turrets
               facing the hull's front, so where this part pointed before the test (to the nearest quarter turn) is "ahead".
               1.6.3 took the part's axis as the barrel - tanks fired sideways or behind */
            { float r0 = tur_rel0(b->tCand), q = r0 > 90 ? 0 : roundf(r0 / 1.5707963f) * 1.5707963f;
              /* 1.8.0: a turret someone already turned (a second IFV, a vehicle a human used) does not stand at a quarter
                 turn: its offset is not where it points now - the one found on a vehicle tested fresh is kept */
              float reference;
              if (reference_axis(t,pp,&reference)) t->yawOff=reference;
              else if (r0<=90 && fabsf(r0-q)<0.2f) { t->yawOff=q; t->guessTries=0; }
              else if (t->guessTries<2) {
                  t->guessTries++; tur_apply(b,yl[b->tAct],0); t->retryAt=now+8;
                  turret_release(b); return NULL;
              } else t->yawOff=q;
              if (fabsf(t->yawOff) > 0.01f) rt_log("vehicles: '%s' seat %d - turret part is turned %.0f degrees from the gun - corrected", vi->name, seat, t->yawOff * 57.2958f); }
            rt_log("vehicles: '%s' seat %d - turret turns with %s (%+.0f), transform depth %d at +0x%x", vi->name, seat, t->yawAct == TUR_VIEW_YAW ? "the aim (view)" : t->yawAct == BC2_EiaCameraYaw ? "CameraYaw" : t->yawAct == BC2_EiaYaw ? "Yaw" : "Roll", t->yawSign, pp->depth, pp->off[pp->depth]);
            tur_reset_noise();
            b->tStage = 5; b->tAct = 0; b->tAt = now; tur_baseline(vi->entity, vi); return NULL;
        }
        if (tt > (mg?.85:2.0)) { tur_apply(b, yl[b->tAct], 0); b->tAct++; b->tStage = 2; b->tAt = now; tur_baseline(vi->entity, vi); }
        return NULL; }
    case 11: case 12: case 13: {
        /* Establish a quiet baseline, then command opposite pitch pulses.
           Read each pose once per phase instead of polling every frame. */
        float dir=b->tAct?-1.f:1.f;
        int phase=b->tStage-10;
        if(tt<(phase==1?.16:phase==2?.48:.61)){
            tur_apply(b,BC2_EiaPitch,phase==1?0:phase==2?.8f*dir:-.8f*dir);return NULL;
        }
        float sign;
        int ok=tur_elevation(vi->entity,vi,phase,dir,&t->pitch,&sign);
        if(phase<3){
            b->tStage++;b->tAt=now;
            tur_apply(b,BC2_EiaPitch,phase==1?.8f*dir:-.8f*dir);return NULL;
        }
        tur_apply(b,BC2_EiaPitch,0);
        if(ok){
            t->pitchAct=BC2_EiaPitch;t->pitchSign=sign;t->pitchOff=0;t->havePitch=1;
            rt_log("elevation: %s %08x axis %d response %+.0f depth %d offset %x",vi->name,vi->entity,t->pitch.row,sign,t->pitch.depth,t->pitch.off[t->pitch.depth]);
            b->tStage=8;return NULL;
        }
        if(!b->tAct){b->tAct=1;b->tAt=now;b->tStage=5;return NULL;}
        rt_log("elevation: %s %08x no reversible axis out of %d poses",vi->name,vi->entity,tur_count());
        b->tStage=8;t->pitchRetry=0;
        return NULL;
    }
    case 5:
        if((mg || (seat==0 && (name_has(vi->name,"ABRAMS") || name_has(vi->name,"M1A2")))) &&
           steerAct!=BC2_EiaPitch){
            if(tt<.25)return NULL;
            tur_elevation(vi->entity,vi,0,1,NULL,NULL);
            b->tAt=now;b->tStage=11;return NULL;
        }
        if (tt < 0.2) { b->tBase = 0; return NULL; }
        if (!b->tBase) { b->tBase = 1; tur_reset_noise();tur_baseline(vi->entity, vi); return NULL; }
        if (tt < 0.6) return NULL;
        tur_mark_noisy(vi->entity, vi, 0.03f, 1);
        b->tBaseYaw = b->yaw; b->tBasePitch = b->pitch;
        while(pitchList[b->tAct]>=0 && pitchList[b->tAct]==steerAct)b->tAct++;
        b->tStage = pitchList[b->tAct] >= 0 ? 6 : 8; b->tAt = now; return NULL;
    case 6: {   /* up, then down: a gun resting at its lowest (or highest) elevation does not move one way (1.4 tried one way only:
                   "no elevation found" on the T-54, the Gaz-69 and the Huey) */
        float push = tt < 1.0 ? 0.8f : -0.8f;   /* (1.8.0: longer and harder - IFV guns elevate slowly: "no elevation found") */
        tur_apply(b, pitchList[b->tAct], push);
        float amt; int c = tur_moved(vi->entity, vi, 1, &amt);
        if (c >= 0 && fabsf(amt) > 0.035f) { b->tCand = c; b->tD1 = amt; b->tPush = push; b->tStage = 7; b->tAt = now; tur_baseline(vi->entity, vi); return NULL; }
        if (tt > 2.1) { tur_apply(b, pitchList[b->tAct], 0); b->tAct++; b->tStage = 5; b->tAt = now; tur_baseline(vi->entity, vi); }
        return NULL; }
    case 7: {   /* the other way: it has to follow back */
        tur_apply(b, pitchList[b->tAct], -b->tPush);
        float back = tur_change(vi->entity, vi, b->tCand, 1);
        if (back * b->tD1 < 0 && fabsf(back) > 0.02f) {
            const TurPath *pp = tur_path(b->tCand);
            if (pp) { t->pitch = *pp; t->pitchAct = pitchList[b->tAct]; { float p0 = tur_pit0(b->tCand); t->pitchOff = p0 > 90 || fabsf(p0) < 1.2f ? 0 : p0; }   /* 1.8.1: only a part modelled pointing up or down (60 deg+): a gun someone left raised 20 degrees became an "offset" and the bot then aimed 20 degrees high */ t->pitchSign = (b->tD1 > 0) == (b->tPush > 0) ? 1.0f : -1.0f; t->havePitch = 1;
                rt_log("vehicles: '%s' seat %d - gun elevates with %s (%+.0f)", vi->name, seat, t->pitchAct == TUR_VIEW_PITCH ? "the aim (view)" : t->pitchAct == BC2_EiaCameraPitch ? "CameraPitch" : "Pitch", t->pitchSign); }
            b->tStage = 8; return NULL;
        }
        if (tt > 2.4) { tur_apply(b, pitchList[b->tAct], 0); b->tAct++; b->tStage = 5; b->tAt = now; tur_baseline(vi->entity, vi); }
        return NULL; }
    default:
        if (!t->havePitch && seat<=1 && veh_armoured(vi->name)) {
            if(seat==0 && veh_tracked(vi->name)){
                /* Preserve the measured traverse. Only permit settled, nearly
                   level shots until we can recheck elevation at a quiet stop. */
                t->retryAt=now+10; t->state=1;t->calVeh=vi->entity;
                turret_release(b);b->tIy=b->tIp=b->viewOffY=b->viewOffP=0;
                rt_log("vehicles: %s driver using level fallback until next quiet stop %08x",vi->name,vi->entity);
                return t;
            }
            if(mg)t->fails++;
            t->retryAt=now+(mg?4:15);
            turret_release(b);
            rt_log("vehicles: %s elevation unresolved, retrying after %.0f seconds",vi->name,t->retryAt-now);
            return NULL;
        }
        /* A yaw-only mount can point sideways. If the same measured
           vector also follows elevation, a quarter turn would make it
           parallel to the elevation axle. Do not freeze a test turn in
           as the permanent gunner offset. */
        if((seat==1 || air_gun(vi,seat) || (seat==0 && veh_tracked(vi->name))) && t->havePitch && same_axis(&t->yaw,&t->pitch) &&
           fabsf(fabsf(t->yawOff)-PI*0.5f)<0.02f){
            const DriveCalib *dc=calib_for(vi->data,0);
            t->yawOff=dc && dc->fwdSign<0 ? PI : 0;
            t->guessTries=1;
            rt_log("vehicles: %s gunner traverse and elevation share one axis; corrected side offset",vi->name);
        }
        t->state = 1; t->calVeh = vi->entity; turret_release(b);
        t->fails=0;
        b->tIy=b->tIp=b->viewOffY=b->viewOffP=0;
        rt_log("vehicles: '%s' seat %d - turret ready%s", vi->name, seat, t->havePitch ? "" : " (no elevation found: holding fire)"); b->tLogged = 0;
        return t;
    }
}

/* aim this seat's weapon at the best target and fire. Returns 1 when a target is engaged. */
/* another bot in this vehicle is running its turret test: hold still so its measurement is clean */
static int enemy_heli(Bot *b, const VehicleInfo *self, float range, float *out, uint32_t *ent);
static int veh_test_running(uint32_t veh, const Bot *b)
{
    return g_turOwner >= 0 && g_turOwner != (int)(b - g_bots) && g_bots[g_turOwner].used && g_bots[g_turOwner].vehicle == veh && g_bots[g_turOwner].tStage > 1;
}
/* 1.8.4: what the vehicle guns did, per minute in the log: 0 tank/IFV main gun, 1 machine-gun / gunner seat with a
   calibrated turret, 2 gunner seat firing where it looks (no turret found), 3 stationary gun, 4 helicopter */
/* The live observer has no per-shooter hit event. Only the instrumented
   simulator starts trials; live servers can load an explicitly installed profile. */
typedef struct AimTrial { int samples, hits, baselineHits, phase, direction; float lead; } AimTrial;
static AimTrial jeepAim[3];
static int aimLoaded;
static void aim_path(char path[1200])
{
    rt_nav_cache_path("hmmwv-seat1",path,1200);
    char *ext = strrchr(path,'.'); if (ext) strcpy(ext,".aim");
}
static float jeep_lead(const VehicleInfo *vi,int seat,float range,int *band)
{
    *band=-1;
    if (seat!=1 || !strstr(vi->name,"HMMWV")) return 1;
    if (!aimLoaded) {
        char path[1200]; aim_path(path); FILE *fp=fopen(path,"r");
        float value[3]={1,1,1};
        if (fp) {
            if (fscanf(fp,"PHX-AIM-1 %f %f %f",value,value+1,value+2)!=3)
                for(int i=0;i<3;i++) value[i]=1;
            fclose(fp);
        }
        for(int i=0;i<3;i++) {
            jeepAim[i].lead=value[i]>=0.75f && value[i]<=1.25f ? value[i] : 1;
            jeepAim[i].direction=1;
        }
        aimLoaded=1;
    }
    *band=range<50 ? 0 : range<100 ? 1 : 2;
    AimTrial *a=&jeepAim[*band];
    return fmaxf(0.75f,fminf(1.25f,a->lead + a->phase*a->direction*0.1f));
}
#ifdef PHX_HARNESS
void bots_gunner_feedback(uint32_t player,uint32_t vehicle,int seat,int hit)
{
    Bot *b=bot_of_player(player);
    if (!b || seat!=1 || b->vehicle!=vehicle || b->seat!=seat || !b->aimSample) return;
    AimTrial *a=&jeepAim[b->aimSample-1];
    b->aimSample=0;
    a->hits+=hit;
    if (++a->samples<300) return;
    if (!a->phase) { a->baselineHits=a->hits; a->phase=1; }
    else {
        if (a->hits>a->baselineHits+10) {
            a->lead=fmaxf(0.75f,fminf(1.25f,a->lead+a->direction*0.1f));
            char path[1200]; aim_path(path); FILE *fp=fopen(path,"w");
            if(fp){fprintf(fp,"PHX-AIM-1 %.2f %.2f %.2f\n",jeepAim[0].lead,jeepAim[1].lead,jeepAim[2].lead);fclose(fp);}
        } else a->direction=-a->direction;
        a->phase=0;
    }
    a->samples=a->hits=0;
}
#endif
/* Recheck ownership and position between target searches. Seat records can
   survive a dismount, and an observed soldier can die or enter a vehicle. */
static int live_gun_target(Bot *b, const VehicleInfo *self, float range)
{
    if (!b->tTgtRef) return 0;
    if (b->tTgtVeh) {
        VehicleInfo v;
        if (b->tTgtRef == self->entity || !world_vehicle_read(b->tTgtRef, &v) ||
            dist3(self->pos, v.pos) * 0.7f > range) return 0;
        for (int seat = 0; seat < v.seats; ++seat) {
            uint32_t p = eng_vehicle_occupant(v.entity, seat);
            if (!p || eng_player_controlled(p) != v.entity) continue;
            int team = player_team(p);
            if (team < 1 || team > nteams() || team == b->team) return 0;
            memcpy(b->tTarget, v.pos, sizeof b->tTarget);
            b->tTarget[1] += 1.5f;
            return 1;
        }
        return 0;
    }
    for (int i = 0; i < g_world.obs.count; ++i) {
        const BC2ObservedPlayer *p = &g_world.obs.players[i];
        if (p->pointer != b->tTgtRef) continue;
        if (p->team < 1 || (int)p->team > nteams() || (int)p->team == b->team ||
            p->entry || !p->soldierValid || !p->transformValid || p->health <= 0 ||
            dist3(self->pos, p->position) > range) return 0;
        memcpy(b->tTarget, p->position, sizeof b->tTarget);
        b->tTarget[1] += 1.2f;
        return 1;
    }
    return 0;
}

/* Average displacement across several game ticks so repeated snapshots do not erase lead. */
static void track_gun_target(Bot *b, double now)
{
    double dt = now - b->tgtSeenAt;
    if (b->trackRef != b->tTgtRef || !b->tgtSeenAt || dt > 0.5 ||
        dist3(b->tTarget, b->tgtPrev) > (b->tTgtVeh ? 110 : 16) * dt + 2) {
        memset(b->tgtVel, 0, sizeof b->tgtVel);
    } else {
        if (dt < 0.10) return;
        for (int j = 0; j < 3; j++)
            b->tgtVel[j] = (b->tTarget[j] - b->tgtPrev[j]) / (float)dt;
    }
    b->trackRef = b->tTgtRef;
    memcpy(b->tgtPrev, b->tTarget, sizeof b->tgtPrev);
    b->tgtSeenAt = now;
}

#ifdef PHX_HARNESS
int vehicle_aim_regression(void)
{
    static Bot bot;
    VehicleInfo a={.entity=100,.data=200},other={.entity=101,.data=200};
    a.right[0]=a.up[1]=a.fwd[2]=1;
    float front[3]={0,1,12},base[3]={0},yaw,pitch;
    hull_angles(&a,base,front,1,&yaw,&pitch);
    if (fabsf(yaw)>0.001f || pitch<=0) return 1;
    front[2]=-12;
    hull_angles(&a,base,front,-1,&yaw,&pitch);
    if (fabsf(yaw)>0.001f || pitch<=0) return 1;
    TurretCal *driver=turcal_for(&a,0,1,1);
    if (!driver) return 1;
    driver->state=1;
    TurretCal *second=turcal_for(&other,0,1,2), *mg=turcal_for(&a,1,1,2);
    if (!mg || !second || second==mg || second->state || mg->state ||
        turcal_for(&a,0,0,3)!=driver || driver->state!=1) return 1;
    memset(g_turCal,0,sizeof g_turCal);
    const float origin[3] = {0, 0, 0};
    const float motions[][3] = {{0,0,0},{12,0,0},{0,0,-14},{0,0,18},{8,4,16}};
    const float speeds[] = {150,300,600};
    int cases = 0;
    for (int m = 0; m < 5; m++) {
        ++bot.tTgtRef;
        bot.tTgtVeh = 1;
        for (int j = 0; j < 3; j++) bot.tTarget[j] = j == 2 ? 200 : 0;
        double start = 1 + m;
        track_gun_target(&bot, start);
        if (dist3(origin, bot.tgtVel) != 0) return 1;
        for (int j = 0; j < 3; j++) bot.tTarget[j] += motions[m][j] * 0.125f;
        track_gun_target(&bot, start + 0.125);
        for (int w = 0; w < 3; w++) {
            float t = vehicle_intercept_time(origin, bot.tTarget, bot.tgtVel, speeds[w]);
            float atImpact[3];
            for (int j = 0; j < 3; j++) atImpact[j] = bot.tTarget[j] + motions[m][j] * t;
            if (!(t > 0 && fabsf(dist3(origin, atImpact) - speeds[w] * t) < 0.01f)) return 1;
            cases++;
        }
    }
    track_gun_target(&bot, 5.25);
    if (dist3(origin, bot.tgtVel) != 0) return 1;
    printf("Passed %d vehicle intercept cases plus target switch and stop checks.\n", cases);
    return 0;
}
#endif

static int name_has(const char *n,const char *sub);
/* Seat-zero alternate weapons from the stock BC2 vehicle blueprints. */
static int blast_clear(Bot *b,const float *impact);
#include "armour323.inc"
enum { VSEC_NONE, VSEC_COAX, VSEC_MISSILE, VSEC_FLAME };
static int use_vehicle_secondary(const VehicleInfo *vi, int seat, const VehicleInfo *target,
                                 int vehicleTarget, float distance)
{
    if (seat != 0 || vi->kind != VK_GROUND) return 0;
    if (vehicleTarget && (!target || (target->kind != VK_GROUND && target->kind != VK_BOAT) ||
                          veh_armoured(target->name))) return 0;
    if (name_has(vi->name,"M1A2") || name_has(vi->name,"ABRAMS") || name_has(vi->name,"T90") ||
        name_has(vi->name,"T-90") || name_has(vi->name,"AA-BMD3")) return VSEC_COAX;
    if (name_has(vi->name,"M48") || name_has(vi->name,"T54") || name_has(vi->name,"T-54"))
        return distance < 18 ? VSEC_FLAME : VSEC_NONE;
    return vehicleTarget && distance > 30 && (name_has(vi->name,"M3A3") ||
           name_has(vi->name,"BRADLEY") || name_has(vi->name,"BMD3") || name_has(vi->name,"BMD-3")) ? VSEC_MISSILE : VSEC_NONE;
}

static int vehicle_shoot_inner(Bot *b, double now, const VehicleInfo *vi, int seat, int steerAct, float flip);
static int vehicle_shoot(Bot *b, double now, const VehicleInfo *vi, int seat, int steerAct, float flip)
{
    /* a soldier we shot at in the last 1.5 s is down: ours */
    if (b->tTgtRef && !b->tTgtVeh && now - b->vFireAt < 1.5)
        for (int i = 0; i < g_world.obs.count; i++) { const BC2ObservedPlayer *op = &g_world.obs.players[i];
            if (op->pointer == b->tTgtRef) { if (op->health <= 0 || !op->soldierValid) { g_vgKill[b->vgCat]++; b->tTgtRef = 0; b->vFireAt = 0; } break; } }
    b->aimSample=0;
    int r = vehicle_shoot_inner(b, now, vi, seat, steerAct, flip);
    if ((b->levels[BC2_EiaFire] > 0 || b->levels[BC2_EiaAltFire] > 0) && r) {
        const TurretCal *t = turcal_for(vi,seat,0,now);
        int cat = vi->kind == VK_HELI ? 4 : vi->kind == VK_EMPLACE ? 3 : (seat == 0 && veh_armoured(vi->name)) ? 0 : (t && t->state > 0) ? 1 : 2;
        static double last[MAX_BOTS]; int me = (int)(b - g_bots); double d = now - last[me]; last[me] = now;
        if (d > 0 && d < 0.2) g_vgFire[cat] += d;
        if(!b->tTgtVeh)trial_fire(b,now,crew_group(vi,seat),dist3(vi->pos,b->tTarget),b->tTgtRef);
        if ((air_gun(vi,seat) || (veh_armoured(vi->name) && seat==1)) && b->tTgtRef && now-b->vFireAt>0.5) {
            const VehicleInfo *target=b->tTgtVeh ? veh_info(b->tTgtRef) : NULL;
            if (!b->tTgtVeh || (target && target->kind!=VK_HELI && target->kind!=VK_FIXED)) {
                static unsigned logged[5];
                if (g_cfg.verbose || logged[b->team]++<12)
                    rt_log("gunner fire: %s in %s seat %d at %s",b->name,vi->name,seat,target?target->name:"infantry");
            }
        }
        if (veh_armoured(vi->name) && now>=b->gunReport) {
            b->gunReport=now+3;
            rt_log("tank trigger: %s %08x seat %d %s",vi->name,vi->entity,seat,
                seat?"MG":b->levels[BC2_EiaAltFire]>0?"secondary":"cannon");
        }
        b->vgCat = cat; b->vFireAt = now;
    }
    return r;
}
static int vehicle_shoot_inner(Bot *b, double now, const VehicleInfo *vi, int seat, int steerAct, float flip)
{
    /* speed of the vehicle (turret test waits for a stop on the ground) */
    { float d = dist3(vi->pos, b->tPrevPos); memcpy(b->tPrevPos, vi->pos, 12); b->tSpeed = b->tSpeed * 0.8f + fminf(d * 30.0f, 40) * 0.2f; }
    TurretCal *t = turret_think(b, now, vi, seat, steerAct);
    if (turret_calibrating(b))return 0;
    if (veh_test_running(vi->entity,b)) {
        if(!t || seat!=0 || vi->kind!=VK_GROUND || !veh_tracked(vi->name))return 0;
        if(g_bots[g_turOwner].seat==1 && now-g_turOwnerAt<3.5 &&
           !(b->tTgtVeh && b->tTgtRef && dist3(vi->pos,b->tTarget)<65))return 0;
        /* Keep looking while the MG tests. If a threat appears, interrupt
           that test before issuing inputs so it cannot learn the main gun. */
        if(now<b->shootAt)return 0;
        float pos[3];int vehTarget;
        if(!vehicle_target(b,vi->pos,450,pos,&vehTarget,0)){
            b->shootAt=now+.20;return 0;
        }
        Bot *other=&g_bots[g_turOwner];
        TurretCal *mg=turcal_for(vi,other->seat,0,now);
        if(mg){mg->retryAt=now+5;mg->fails++;}
        turret_release(other);
        b->tTgtRef=0;
    }
    const TurPath *yp=t?&t->yaw:NULL, *pp=t?&t->pitch:NULL;
    int hp=t && t->havePitch;
    float tp[3]; int isVeh = 0;
    /* 1.7.7: tank and IFV guns reach further - a main gun 450 m (enemy vehicles count as 0.7x as far, so armour out to
       ~640 m), other ground gun seats 300 m; helicopters as before. The aim already allows for the shell's drop. */
    float range = vi->kind == VK_HELI ? 400 : (seat == 0 && veh_armoured(vi->name)) ? 450 : seat == 0 ? 260 : 300;
    int remoteMG=armour_mg(vi,seat);
    int tankDriver=seat==0 && vi->kind==VK_GROUND && veh_tracked(vi->name);
    CoverShot *cs=&coverShots[b-g_bots];
    if(cs->level!=g_world.levelSerial || cs->veh!=vi->entity || !tankDriver)
        *cs=(CoverShot){.level=g_world.levelSerial,.veh=vi->entity};
    if (now >= b->shootAt) {
        cs->breach=0;
        b->shootAt=now+(remoteMG?mg_scan(b->tTgtRef!=0):gun_scan(vi->kind==VK_GROUND && veh_tracked(vi->name),b->tTgtRef!=0));
        float hp[3];
        uint32_t previous = b->tTgtRef, he = 0;
        if (vi->kind == VK_HELI && air_guns(vi)<2 && !veh_on_ground(vi->pos) && enemy_heli(b, vi, 450, hp, &he)) {
            memcpy(b->tTarget, hp, 12); b->engageUntil = now + 1.0; b->tTgtRef = he; b->tTgtVeh = 1;
        } else if (vehicle_target(b, vi->pos, range, tp, &isVeh, vi->kind==VK_HELI)) {
            if (now > b->engageUntil + 3 && dist3(vi->pos, tp) > 260) { static int lr; if (lr++ < 30 || g_cfg.verbose) rt_log("vehicles: %s in '%s' engages %s %.0f m away", b->name, vi->name, isVeh ? "an enemy vehicle" : "an enemy", dist3(vi->pos, tp)); }
            memcpy(b->tTarget, tp, 12); b->engageUntil = now + 1.0;
            if(tankDriver){
                cs->ref=isVeh?0:b->tTgtRef;cs->seen=now;memcpy(cs->last,tp,12);
            }
        } else if(tankDriver && !b->tTgtVeh && cover_face(cs,vi,b,now)){
            cs->breach=1;b->engageUntil=cs->seen+1.35;
        } else { b->tTgtRef = 0; b->engageUntil = 0; }
        if (previous != b->tTgtRef) {
            b->shellUntil=0;
            b->tac.gunLockAt=now;b->tgtSeenAt=0;b->settledGunAt=0;b->tIy=b->tIp=0;
            b->viewOffY=b->viewOffP=0;
        }
    }
    if (now >= b->engageUntil || !live_gun_target(b, vi, range)) {
        b->settledGunAt=0;
        b->engageUntil = 0; b->tTgtRef = 0; b->tgtSeenAt = 0;
        /* no target: bring the turret back to the front */
        if (t && t->yawAct < BC2_EiaUndefined) { float r, p; if (tur_read(vi->entity, yp, vi, &r, &p)) b->levels[t->yawAct] = fmaxf(-1, fminf(1, t->yawSign * wrap_pi(0 - wrap_pi(r - t->yawOff)) * 2.0f)); }
        b->viewOffY *= 0.98f; b->viewOffP *= 0.98f;
        return 0;
    }
    if(cs->breach){
        if(cs->ref!=b->tTgtRef || dist3(cs->wall,b->tTarget)>3.5f || now<cs->next){
            b->shootAt=0;return 0;
        }
        memcpy(b->tTarget,cs->wall,12);memset(b->tgtVel,0,sizeof b->tgtVel);b->tgtSeenAt=0;
    }else track_gun_target(b, now);
    memcpy(tp, b->tTarget, 12);
    int secondary = use_vehicle_secondary(vi, seat, b->tTgtVeh ? veh_info(b->tTgtRef) : NULL,
                                          b->tTgtVeh, dist3(vi->pos,tp));
    if(cs->breach)secondary=VSEC_NONE;
    float targetRange=dist3(vi->pos,tp);
    if(tankDriver && !b->tTgtVeh && secondary==VSEC_COAX && targetRange>=17 && blast_clear(b,tp)) secondary=VSEC_NONE;
    float flightTime=0,impact[3];
    int action = secondary ? BC2_EiaAltFire : BC2_EiaFire;
    {   /* lead the target and hold over for the drop: main guns / heavy guns ~300 m/s, machine guns ~600 m/s */
        float speed = seat == 0 && !secondary ? 300.0f : 600.0f;
        float tf = vehicle_intercept_time(vi->pos, tp, b->tgtVel, speed);
        int band;
        if (secondary == VSEC_MISSILE || secondary == VSEC_FLAME) tf = 0;
        tf *= jeep_lead(vi,seat,dist3(vi->pos,tp),&band);
        b->aimSample=band+1;flightTime=tf;
        for (int j = 0; j < 3; j++) tp[j] += b->tgtVel[j] * tf;
        memcpy(impact,tp,12);
        if(seat==1 || air_gun(vi,seat))tp[1]+=4.905f*tf*tf;
        /* 1.8.1: hold-over for shells only (main guns), half of it and from 100 m: the full drop of a 300 m/s round put
           every shot 2-5 m high at 200-300 m, and machine guns got it too */
        float dd = dist3(vi->pos, tp);
        if (!secondary && seat == 0 && veh_armoured(vi->name) && dd > 100) { float t2 = (dd - 100) / 300.0f; tp[1] += 0.25f * 9.81f * t2 * t2; }
    }
    float gun[3] = {vi->pos[0] + vi->up[0] * 2.4f, vi->pos[1] + vi->up[1] * 2.4f, vi->pos[2] + vi->up[2] * 2.4f};
    if(remoteMG)for(int j=0;j<3;j++)gun[j]=vi->pos[j]+vi->up[j]*mg_height(vi->name);
    int mainGun = !secondary && seat == 0 && vi->kind != VK_HELI && veh_armoured(vi->name);
    float wantRel, wantPit; hull_angles(vi, gun, tp, flip, &wantRel, &wantPit);
    if (!t) return 0; /* Do not rotate an unmeasured gun before taking its baseline. */
    b->yaw = yaw_from_heading(heading_to(gun, tp)); b->pitch = atan2f(tp[1] - gun[1], dist2d(gun, tp)) * (float)g_cfg.pitchSign;

    float r, p; if (!tur_read(vi->entity, yp, vi, &r, &p)) {
        t->state=0; t->retryAt=now+1;
        return 1;
    }
    r = wrap_pi(r - t->yawOff);
    float ey = wrap_pi(wantRel - r);
    float slew = fabsf(wrap_pi(r - b->tPrevRel)); b->tPrevRel = r;
    if (t->yawAct == TUR_VIEW_YAW) {
        /* the turret follows the aim: aim at the target, plus a small learned offset once the turret has settled */
        if (slew < 0.004f && fabsf(ey) < 0.5f) b->viewOffY = fmaxf(-0.6f, fminf(0.6f, b->viewOffY + ey * 0.15f * t->yawSign));
        b->yaw += b->viewOffY; while (b->yaw < 0) b->yaw += TWO_PI; while (b->yaw >= TWO_PI) b->yaw -= TWO_PI;
    } else {
        /* PI on a rate input: the integral takes out the lag on a moving target / moving vehicle */
        if(tankDriver && ey*b->tIy<0)b->tIy=0;
        if (fabsf(ey) < 0.15f) b->tIy = fmaxf(-0.4f, fminf(0.4f, b->tIy + ey * 0.033f * 4.0f)); else b->tIy = 0;
        b->levels[t->yawAct] = fmaxf(-1, fminf(1, t->yawSign * (ey * 2.5f + b->tIy)));
    }
    int pitchRead = 0;
    float ep = 0;
    if (hp) { float r2, p2; if (tur_read(vi->entity, pp, vi, &r2, &p2)) { pitchRead = 1; p2 -= t->pitchOff;
            /* A rear-facing pose pitches down when the muzzle pitches up.
               Normalize both feedback and command to the Abrams Pitch axis. */
            if(tankDriver && t->pitchAct==BC2_EiaPitch && t->pitchSign<0 &&
               (name_has(vi->name,"ABRAMS") || name_has(vi->name,"M1A2")))p2=-p2;
            ep = wantPit - p2;
            if (t->pitchAct == TUR_VIEW_PITCH) {
                if (slew < 0.004f && fabsf(ep) < 0.4f) b->viewOffP = fmaxf(-0.4f, fminf(0.4f, b->viewOffP + ep * 0.15f * t->pitchSign));
                b->pitch = fmaxf(-1.2f, fminf(1.2f, b->pitch + b->viewOffP));
            } else {
                if(tankDriver && ep*b->tIp<0)b->tIp=0;
                if (fabsf(ep) < 0.15f) b->tIp = fmaxf(-0.4f, fminf(0.4f, b->tIp + ep * 0.033f * 4.0f)); else b->tIp = 0;
                b->levels[t->pitchAct] = fmaxf(-1, fminf(1, ((tankDriver && t->pitchAct==BC2_EiaPitch && (name_has(vi->name,"ABRAMS") || name_has(vi->name,"M1A2")))?1.f:t->pitchSign) * (ep * 3.0f + b->tIp)));
            } } }
    float distance = fmaxf(1, dist3(gun, tp));
    float tolerance = fminf(0.08f, (b->tTgtVeh ? 1.6f : 0.65f) / distance + 0.003f);
    if (hp && !pitchRead) {
        t->state=0; t->retryAt=now+1;
        return 1;
    }
    int tankWeapon=vi->kind==VK_GROUND && veh_armoured(vi->name);
    if(seat==1 || air_gun(vi,seat)) tolerance=fminf(0.065f,(b->tTgtVeh ? 1.75f : 0.78f)/distance);
    if(tankDriver && !b->tTgtVeh && mainGun)
        tolerance=fminf(0.075f,0.90f/distance+0.001f);
    if(tankDriver)
        tolerance=fminf(tolerance,(b->tTgtVeh?1.55f:mainGun?1.05f:0.65f)/distance);
    int aligned=pitchRead && hypotf(ey*cosf(wantPit),ep)<tolerance;
    if(!hp && tankDriver && !cs->breach){
        if(fabsf(ey)>tolerance || slew>0.009f || fabsf(wantPit)*distance>(b->tTgtVeh?1.3f:.85f) || distance>95)
            b->settledGunAt=0;
        else if(!b->settledGunAt) b->settledGunAt=now;
        else aligned=now-b->settledGunAt>=0.12;
    }
    /* Let the velocity estimator see a second sample before committing
       a long shot. Close threats still get an immediate response. */
    if(now-b->tac.gunLockAt<(remoteMG?mg_delay(distance):shot_delay(tankDriver,distance)))aligned=0;
    float radius=b->tTgtVeh ? 4.5f : 0.65f;
    int clear=aligned && (tankWeapon ? veh_los(gun,b->tTarget,radius) :
                         los_clear(gun,b->tTarget,b->tTgtVeh?2.0f:0.65f));
    if(clear && cs->breach && !blast_clear(b,impact))clear=0;
    if(clear && dist2d(impact,b->tTarget)>1.0f && !veh_los(gun,impact,radius))clear=0;
    if(clear && !crew_clear(b,gun,impact,flightTime,(mainGun || secondary==VSEC_MISSILE)?6.0f:0))clear=0;
    if(clear && tankDriver && !b->tTgtVeh){
        if(mainGun && (distance<16 || !blast_clear(b,b->tTarget))) clear=0;
        for(int i=0;clear && i<g_world.obs.count;i++){
            const BC2ObservedPlayer *a=&g_world.obs.players[i];
            if((int)a->team!=b->team || !a->transformValid || !a->soldierValid || a->entry ||
               a->pointer==b->player || a->health<=0) continue;
            float pos[3]={a->position[0],a->position[1]+1,a->position[2]},v[3],q[3];
            float tAlong=0;
            for(int j=0;j<3;j++){v[j]=tp[j]-gun[j];tAlong+=(pos[j]-gun[j])*v[j];}
            tAlong/=distance*distance;
            if(tAlong<=0 || tAlong>=1) continue;
            for(int j=0;j<3;j++) q[j]=gun[j]+tAlong*v[j];
            if(dist3(pos,q)<1.7f)clear=0;
        }
    }
    if (tankWeapon && now>=t->reportAt) {
        t->reportAt=now+5;
        rt_log("tank aim: %s %08x seat %d %s yaw error %.2f pitch error %.2f offset %.0f range %.0f %s",
               vi->name,vi->entity,seat,seat?"MG":secondary?"secondary":"cannon",
               ey*57.2958f,ep*57.2958f,t->yawOff*57.2958f,distance,
               !pitchRead && !aligned?"elevation unavailable":!aligned?"tracking":clear?"aligned":"blocked");
    }
    if (clear) {
        if (mainGun) {
            if (g_cfg.verbose && now-b->vFireAt>0.5)
                rt_log("driver fire: %s at %s %.1f m",vi->name,
                       b->tTgtVeh && veh_info(b->tTgtRef) ? veh_info(b->tTgtRef)->name : "contact",distance);
            /* Recheck alignment and safety on every held frame. Against armour
               repeat a short trigger pulse so native reload decides readiness. */
            if(tankDriver && now<b->shellUntil && b->shellRef==b->tTgtRef)
                b->levels[action]=1;
            else if(!tankDriver || now>=b->nextShell) {
                b->levels[action] = 1;
                if(tankDriver){
                    int rapid=name_has(vi->name,"BRADLEY") || name_has(vi->name,"BMD") ||
                        name_has(vi->name,"M3A3") || name_has(vi->name,"BMP");
                    b->shellRef=b->tTgtRef;b->shellUntil=now+(rapid?.065:.10);
                    b->nextShell=now+(rapid?.11:.15);
                    if(cs->breach){
                        cs->next=now+10;cs->ref=0;b->shootAt=now;b->shellUntil=0;
                        rt_log("armour: %s thin cover trigger at %.1fm",vi->name,distance);
                    }
                    if(g_cfg.verbose && now>=b->triggerLog){ b->triggerLog=now+1;rt_log("tank trigger: %s main at %s %.0fm",vi->name,cs->breach?"cover":b->tTgtVeh?"vehicle":"infantry",distance);}
                }
            }
        }
        else if(remoteMG && !b->tTgtVeh){
            if(mg_burst(now,&b->burstUntil,distance))b->levels[action]=1;
            if(now>=b->triggerLog){
                rt_log("mg infantry: %s team %d %08x range %.0f trigger %d",vi->name,b->team,vi->entity,distance,b->levels[action]>0);
                b->triggerLog=now+1;
            }
        }
        else { if (now > b->burstUntil + (tankWeapon?.12:.25)) b->burstUntil = now + randr(0.4f, 1.1f); if (now < b->burstUntil) b->levels[action] = 1; }
    }
    return 1;
}
/* a hull-fixed gun (helicopter rockets, a tank without a found turret): fire when the nose is on the target */
static int nose_on(const VehicleInfo *vi, const float *tp, float flip, float tolH, float tolP)
{
    float rel, pit; float gun[3] = {vi->pos[0], vi->pos[1] + 1.0f, vi->pos[2]};
    hull_angles(vi, gun, tp, flip, &rel, &pit);
    return fabsf(rel) < tolH && fabsf(pit) < tolP;
}

/* ---------------------------------------------------------------- helicopters (1.0, experimental)
   A bot pilot learns the controls with a short test (which input lifts, which pitches / rolls / turns the
   helicopter, and which way), then flies by holding altitude over the ground, levelling the cyclic and pointing the
   nose at the next point: lift off, climb to ~35 m above the ground, cruise to the flag, put down 40-70 m short of
   it for passengers, take off again and circle the flag shooting what the nose points at, then go on to the next
   flag. A pilot that cannot control it lands and gets out; three crashes of a type stop bots using it. */
static float ground_below(const float *p, float *agl)
{
    float a[3] = {p[0], p[1] - 0.5f, p[2]}, c[3] = {p[0], p[1] - 300.0f, p[2]}, h[3], n[3];
    if (eng_ray(a, c, h, n)) { *agl = p[1] - h[1]; return h[1]; }
    /* nothing below: sitting on the ground (the origin is at the skids) - look from just above it */
    float a2[3] = {p[0], p[1] + 1.0f, p[2]}, c2[3] = {p[0], p[1] - 1.5f, p[2]};
    if (eng_ray(a2, c2, h, n)) { *agl = fmaxf(0, p[1] - h[1]); return h[1]; }
    *agl = 100; return p[1] - 100;
}
static void heli_set(Bot *b, int st, double now) { b->hState = st; b->hStateAt = now; }
/* an enemy helicopter in the air and in sight, within range */
static int enemy_heli(Bot *b, const VehicleInfo *self, float range, float *out, uint32_t *ent)
{
    float best = range; int found = 0;
    float eye[3] = {self->pos[0], self->pos[1] + 1.0f, self->pos[2]};
    for (int i = 0; i < g_world.vehCount; i++) {
        const VehicleInfo *v = &g_world.veh[i];
        if (v->entity == self->entity) continue;
        const DriveCalib *cc = calib_for(v->data, 0);
        if (v->kind != VK_HELI && !(cc && cc->air)) continue;
        uint32_t pil = eng_vehicle_occupant(v->entity, 0); if (!pil) continue;
        int tm = player_team(pil); if (tm < 1 || tm == b->team) continue;
        VehicleInfo nv; if (!world_vehicle_read(v->entity, &nv) || veh_on_ground(nv.pos)) continue;
        float d = dist3(nv.pos, self->pos); if (d > best) continue;
        float c[3] = {nv.pos[0], nv.pos[1] + 1.0f, nv.pos[2]};
        if (!veh_los(eye, c, 6.0f)) continue;
        best = d; memcpy(out, c, 12); found = 1; if (ent) *ent = v->entity;
    }
    return found;
}
static int heli_land_spot(const float *flag, const float *from, float *out)
{
    /* open, flat ground 40-70 m short of the flag on the side we come from, nothing overhead */
    float dx = from[0] - flag[0], dz = from[2] - flag[2], l = hypotf(dx, dz); if (l < 1) { dx = 1; dz = 0; l = 1; }
    dx /= l; dz /= l;
    for (int k = 0; k < 14; k++) {
        float a = (k / 2) * 0.35f * (k & 1 ? 1 : -1), r = 40 + (k % 3) * 15.0f;
        float c = cosf(a), s2 = sinf(a), ux = dx * c - dz * s2, uz = dx * s2 + dz * c;
        float want[3] = {flag[0] + ux * r, flag[1] + 40, flag[2] + uz * r}, top[3] = {want[0], want[1] + 60, want[2]}, g[3], n[3];
        if (!eng_ray(top, (float[3]){want[0], want[1] - 120, want[2]}, g, n) || n[1] < 0.93f) continue;   /* flat */
        float up2[3] = {g[0], g[1] + 1.5f, g[2]}, sky[3] = {g[0], g[1] + 50, g[2]}, h2[3], n2[3];
        if (eng_ray(up2, sky, h2, n2)) continue;   /* roof / tree overhead */
        int clear = 1;
        for (int d = 0; d < 4 && clear; d++) { float ang = d * 1.5708f; float a2[3] = {g[0], g[1] + 2.0f, g[2]}, b2[3] = {g[0] + sinf(ang) * 9, g[1] + 2.0f, g[2] + cosf(ang) * 9};
            if (eng_ray(a2, b2, h2, n2)) clear = 0; }
        if (!clear) continue;
        memcpy(out, g, 12); return 1;
    }
    return 0;
}
/* Air and water transit use their own approach line. Recover the line after
   avoiding terrain; landing, combat and water clearance keep their own controls. */
static float transit_heading(Bot *b,const VehicleInfo *v,const float *end,float look)
{
    if(b->cruiseVehicle!=v->entity || dist2d(b->cruiseEnd,end)>2){
        b->cruiseVehicle=v->entity;memcpy(b->cruiseStart,v->pos,12);memcpy(b->cruiseEnd,end,12);
    }
    float dx=end[0]-b->cruiseStart[0], dz=end[2]-b->cruiseStart[2], len=hypotf(dx,dz);
    if(len<1) return heading_to(v->pos,end);
    float along=((v->pos[0]-b->cruiseStart[0])*dx+(v->pos[2]-b->cruiseStart[2])*dz)/len;
    float t=fminf(1,fmaxf(0,(along+look)/len));
    float next[3]={b->cruiseStart[0]+dx*t,end[1],b->cruiseStart[2]+dz*t};
    return heading_to(v->pos,next);
}

static int is_attack_helicopter(const char *name)
{
    return name_has(name,"AH64") || name_has(name,"AH-64") || name_has(name,"APACHE") ||
        name_has(name,"MI28") || name_has(name,"MI-28") || name_has(name,"HAVOC") || name_has(name,"HAVOK");
}

static void heli_brain(Bot *b, double now, float dt, const VehicleInfo *vi, int f, float distFlag, double inFor)
{
    DriveCalib *c = calib_for(vi->data, 1);
    if (!c) { vehicle_leave(b, now, "calibration table full"); return; }
    c->air = 1;   /* it flies: whatever the scan calls it later, it is a helicopter */
    if (!c->ok && !c->presetHeli) {
        /* the BC2 helicopters all fly the same way (live 1.0-1.2 tests of the AH-64 and Mi-28: Throttle +1 climbs, +Pitch
           noses down, +Roll lifts the right side, +Yaw turns towards -heading): take off straight away; a crash with
           these runs the full control test next time */
        c->presetHeli = 1; c->ok = 1; c->collSign = 1; c->pitchSign = -1; c->rollSign = 1; c->yawSign = -1;
        rt_log("vehicles: '%s' - using the known BC2 helicopter controls", vi->name);
    }
    int gunship=is_attack_helicopter(vi->name);
    float agl; float gy = ground_below(vi->pos, &agl); (void)gy;
    float sdt = dt > 0.005f ? dt : 1.0f / 30;
    float pitch = asinf(fmaxf(-1, fminf(1, vi->fwd[1]))), roll = asinf(fmaxf(-1, fminf(1, vi->right[1])));
    float heading = atan2f(vi->fwd[0], vi->fwd[2]);
    float vy = (vi->pos[1] - b->hPrevY) / sdt, pr = (pitch - b->hPrevPitch) / sdt, rr = (roll - b->hPrevRoll) / sdt, yr = wrap_pi(heading - b->hPrevHeading) / sdt;
    float vx = (vi->pos[0] - b->hPrevPos[0]) / sdt, vz = (vi->pos[2] - b->hPrevPos[2]) / sdt;
    if (inFor < 0.2) { vy = pr = rr = yr = vx = vz = 0; }
    b->hPrevY = vi->pos[1]; b->hPrevPitch = pitch; b->hPrevRoll = roll; b->hPrevHeading = heading; memcpy(b->hPrevPos, vi->pos, 12);
    if(wait_aircrew(b,vi,now,inFor,agl,sqrtf(vx*vx+vy*vy+vz*vz),fmaxf(fabsf(roll),fabsf(pitch))))return;
    double t = now - b->hStateAt;
    if (inFor < 0.1 || b->hStateAt <= 0) { heli_set(b, c->ok > 0 ? HS_CLIMB : HS_TEST_LIFT, now); b->hBias = 0; b->hHaveLand = 0; t = 0; }
    /* a crash on the way (upside down / hitting the ground fast) is counted against this type */
    if (fabsf(roll) > 1.2f || fabsf(pitch) > 1.2f) {
        if (b->hState != HS_EXIT) { c->crashes++; rt_log("vehicles: %s lost control of '%s' (pitch %.2f roll %.2f) - %d crash(es) with this type", b->name, vi->name, pitch, roll, c->crashes);
            if (c->presetHeli == 1) { c->presetHeli = 2; c->ok = 0; c->collSign = c->pitchSign = c->rollSign = c->yawSign = 0; c->rollAction = c->yawAction = 0; rt_log("vehicles: '%s' - testing its controls next time", vi->name); } }
        heli_set(b, HS_EXIT, now);
    }
    /* --- the controllers --- */
    float wantAlt = 0, wantPitch = 0, wantHeading = heading; int altHold = 0, land = 0, rawCyclic = 0;
    float steer = 0;
    if (b->hState == HS_TEST_LIFT) {
        /* full collective until it rises 3 m; if it does not, try the other way */
        float dir = t < 5 ? 1.0f : -1.0f;
        b->levels[BC2_EiaThrottle] = dir;
        if (agl > 3.0f && vy > 0.3f) { c->collSign = dir; rt_log("vehicles: helicopter test - '%s' lifts with Throttle %+.0f", vi->name, dir); heli_set(b, HS_TEST_PITCH, now); }
        else if (t > 10) { c->ok = -1; rt_log("vehicles: helicopter test - '%s' does not lift with Throttle - bots will not fly it", vi->name); heli_set(b, HS_EXIT, now); }
        return;
    }
    if (b->hState >= HS_TEST_PITCH && b->hState <= HS_TEST_YAW) {
        altHold = 1; wantAlt = 14;
        static float start[MAX_BOTS];
        int bi = (int)(b - g_bots);
        float cur = b->hState == HS_TEST_PITCH ? pitch : b->hState == HS_TEST_ROLL ? roll : heading;
        if (agl < 10) b->hStateAt = now;
        if (agl < 10 || t < 1.0) start[bi] = cur;            /* value just before the test input */
        else if (t < 1.6) rawCyclic = b->hState;            /* test input applied below */
        else {
            float dv = b->hState == HS_TEST_YAW ? wrap_pi(cur - start[bi]) : cur - start[bi];
            float sign = fabsf(dv) < 0.02f ? 0 : dv > 0 ? 1.0f : -1.0f;
            const char *nm = b->hState == HS_TEST_PITCH ? "Pitch (nose up)" : b->hState == HS_TEST_ROLL ? "Roll (right side up)" : "Yaw (heading)";
            if (sign == 0 && b->hState != HS_TEST_PITCH && !c->tryAlt) {
                /* the rudder / bank may be on the A-D (Strafe) input instead: try that once */
                c->tryAlt = 1; rt_log("vehicles: helicopter test - '%s' did not respond to %s - trying Strafe", vi->name, nm); heli_set(b, b->hState, now);
            } else if (sign == 0) { c->ok = -1; rt_log("vehicles: helicopter test - '%s' did not respond to %s - bots will not fly it, landing", vi->name, nm); heli_set(b, HS_EXIT, now); }
            else {
                int act = c->tryAlt ? BC2_EiaStrafe : b->hState == HS_TEST_ROLL ? BC2_EiaRoll : BC2_EiaYaw;
                if (b->hState == HS_TEST_PITCH) c->pitchSign = sign; else if (b->hState == HS_TEST_ROLL) { c->rollSign = sign; c->rollAction = act; } else { c->yawSign = sign; c->yawAction = act; }
                c->tryAlt = 0;
                rt_log("vehicles: helicopter test - '%s' +input %d changes %s by %+.2f", vi->name, b->hState == HS_TEST_PITCH ? BC2_EiaPitch : act, nm, dv);
                if (b->hState == HS_TEST_YAW) { c->ok = 1; rt_log("vehicles: helicopter '%s' calibrated - bots will fly it", vi->name); heli_set(b, HS_CLIMB, now); }
                else heli_set(b, b->hState + 1, now);
            }
        }
    }
    const float *goal = f >= 0 ? g_world.cps[f].pos : vi->pos;
    if (f != b->hFlag) {   /* new job from the director: forget the old landing spot, fly there */
        b->hFlag = f; b->hHaveLand = 0;
        if (b->hState == HS_LOITER || b->hState == HS_CRUISE) { heli_set(b, HS_CLIMB, now); b->vehProgressAt = now; }
    }
    switch (b->hState) {
    case HS_CLIMB:
        altHold = 1; wantAlt = 35; wantHeading = heading_to(vi->pos, goal);
        if (agl > 25) heli_set(b, HS_CRUISE, now);
        break;
    case HS_CRUISE: {
        altHold = 1; wantAlt = 35;
        /* terrain ahead: look 60 m along the way and climb over it */
        float ah[3] = {vi->pos[0] + sinf(heading) * 60, vi->pos[1], vi->pos[2] + cosf(heading) * 60}, agl2; float g2 = ground_below((float[3]){ah[0], vi->pos[1] + 80, ah[2]}, &agl2);
        if (g2 + 30 > vi->pos[1] - agl + wantAlt) wantAlt = g2 + 30 - (vi->pos[1] - agl);
        if (!b->hHaveLand && f >= 0) b->hHaveLand = heli_land_spot(goal, vi->pos, b->hLand);
        const float *to = b->hHaveLand ? b->hLand : goal;
        float d = dist2d(vi->pos, to);
        wantHeading = transit_heading(b,vi,to,60);
        float fwdSpeed = vx * sinf(heading) + vz * cosf(heading), want = fminf(28.0f, d * 0.18f);
        if (fabsf(wrap_pi(wantHeading - heading)) > 0.5f) want = 3;
        wantPitch = -fmaxf(-0.25f, fminf(0.30f, (want - fwdSpeed) * 0.03f));
        int passengers = 0; for (int s2=1+air_guns(vi); s2<vi->seats; s2++) if(eng_vehicle_occupant(vi->entity,s2))passengers++;
        if (d < 25 && fabsf(fwdSpeed) < 6) { if (b->hHaveLand && passengers) heli_set(b, HS_LAND, now); else { heli_set(b, HS_LOITER, now); b->hLoiterUntil = now + randr(60, 100); } }
        if (now - b->vehProgressAt > 60) { rt_log("vehicles: %s is not getting closer in '%s' - landing", b->name, vi->name); heli_set(b, HS_LAND, now); b->hHaveLand = 0; }
        break; }
    case HS_LAND:
        land = 1; wantHeading = heading;
        if (agl < 1.6f && fabsf(vy) < 1.0f) heli_set(b, HS_GROUND, now);
        break;
    case HS_GROUND: {
        land = 1;
        int passengers = 0; for (int s2=1+air_guns(vi); s2<vi->seats; s2++) if(eng_vehicle_occupant(vi->entity,s2))passengers++;
        if (c->ok <= 0 || now - b->vehProgressAt > 90 || f < 0) { heli_set(b, HS_EXIT, now); break; }
        if (t > 4 && (!passengers || t > 15)) { heli_set(b, HS_CLIMB, now);   /* a passenger that stays (a human) does not ground it */ b->hHaveLand = 0; b->vehProgressAt = now; b->hLoiterUntil = now + randr(60, 100); }
        break; }
    case HS_LOITER: {
        /* over the flag: attack runs on what is there - dive at the target nose-first, fire the rockets when the nose
           is on it, break away past 70 m and come round again; nothing there: circle the flag at 45 m */
        altHold = 1; wantAlt = 45;
        float fwdSpeed = vx * sinf(heading) + vz * cosf(heading);
        float tp[3]; int isVeh = 0;
        if (!gunship && now >= b->shootAt) { b->shootAt = now + 0.33; if (vehicle_target(b, vi->pos, 320, tp, &isVeh, 0)) { memcpy(b->tTarget, tp, 12); b->engageUntil = now + 1.5; } }
        if (!gunship && now < b->engageUntil && dist2d(b->tTarget, goal) < 260) {
            float d = dist2d(vi->pos, b->tTarget);
            if (b->runOut) {
                wantHeading = heading_to(b->tTarget, vi->pos); wantPitch = -0.25f; wantAlt = 40;
                if (d > 190) b->runOut = 0;
            } else {
                wantHeading = heading_to(vi->pos, b->tTarget);
                float elev = atan2f(b->tTarget[1] - vi->pos[1], d);
                wantPitch = fmaxf(-0.55f, fminf(0.05f, elev)); wantAlt = 32;
                if (fabsf(wrap_pi(wantHeading - heading)) > 0.4f) wantPitch = -fmaxf(-0.2f, fminf(0.2f, (6 - fwdSpeed) * 0.03f));   /* turn in first */
                if (d < 70) b->runOut = 1;
                { float tf = dist3(vi->pos, b->tTarget) / 150.0f, aimp[3] = {b->tTarget[0], b->tTarget[1] + 0.5f * 9.81f * tf * tf, b->tTarget[2]};
                  if (nose_on(vi, aimp, 1.0f, 0.02f + 3.0f / fmaxf(30, d), 0.03f + 3.0f / fmaxf(30, d))) b->levels[BC2_EiaFire] = 1; }
            }
        } else {
            b->runOut = 0;
            b->hOrbit += sdt * 0.12f;
            float op[3] = {goal[0] + cosf(b->hOrbit) * 80, goal[1], goal[2] + sinf(b->hOrbit) * 80};
            wantHeading = heading_to(vi->pos, op);
            wantPitch = -fmaxf(-0.2f, fminf(0.2f, (12 - fwdSpeed) * 0.03f));
        }
        b->vehProgressAt = now;
        if (now > b->hLoiterUntil) { heli_set(b, HS_CLIMB, now); b->hHaveLand = 0; }
        if (f >= 0 && g_world.cps[f].owner == b->team && now > b->hLoiterUntil - 30 && now > b->engageUntil) b->hLoiterUntil = now;   /* flag taken, nothing to shoot: next */
        break; }
    case HS_EXIT:
        land = 1;
        if (agl < 1.8f && fabsf(vy) < 1.5f) { vehicle_leave(b, now, "landed"); return; }
        break;
    default: break;
    }
    int groundRocket=0;
    int patrol=gunship && !land && (b->hState==HS_CRUISE || b->hState==HS_LOITER);
    /* air to air (1.2): an enemy helicopter up and in sight within 500 m takes priority. Stand off at 150-320 m at its
       height, nose on it, rockets when lined up - the gunner (seat 1) engages it too. */
    if (!land && now >= b->breakUntil && (b->hState == HS_CRUISE || b->hState == HS_LOITER) && agl > 12) {
        if (now >= b->airAt) {
            uint32_t enemy = 0;
            b->airAt = now + 0.3; b->airOn = enemy_heli(b, vi, 500, b->airPt, &enemy);
            if (enemy != b->airEnemy) b->airSeenAt = 0;
            b->airEnemy = enemy;
            if (b->airOn) {
                float k = b->airSeenAt > 0 && now - b->airSeenAt < 1.0 ? 1.0f / (float)(now - b->airSeenAt) : 0;
                for (int j = 0; j < 3; j++) b->airVel[j] = k ? b->airVel[j] * 0.5f + (b->airPt[j] - b->airPrev[j]) * k * 0.5f : 0;
                memcpy(b->airPrev, b->airPt, 12); b->airSeenAt = now;
            } else b->airSeenAt = 0;
        }
        if (b->airOn) {
            /* lead: rockets ~150 m/s */
            for (int j = 0; j < 3; j++) b->airPt[j] = b->airPrev[j] + b->airVel[j] * (float)(now - b->airSeenAt);
            float tf = vehicle_intercept_time(vi->pos, b->airPt, b->airVel, 150.0f);
            for (int j = 0; j < 3; j++) b->airPt[j] = b->airPrev[j] + b->airVel[j] * ((float)(now - b->airSeenAt) + tf);
            b->airPt[1] += 0.5f * 9.81f * tf * tf;   /* rockets fall: 1.2 aimed straight at the other helicopter and hit low */
            float d = dist2d(vi->pos, b->airPt), fwdSpeed = vx * sinf(heading) + vz * cosf(heading);
            float groundY = vi->pos[1] - agl;
            altHold = 1; land = 0; wantAlt = fmaxf(30, fminf(70, b->airPt[1] - groundY));
            wantHeading = heading_to(vi->pos, b->airPt);
            if (d > 320) wantPitch = -0.22f;
            else if (d < 150) wantPitch = 0.12f;
            else wantPitch = fmaxf(-0.15f, fminf(0.15f, atan2f(b->airPt[1] - vi->pos[1], d) * 0.5f - fwdSpeed * 0.02f));
            if(d>=150 && d<=320 && fabsf(fwdSpeed)<9 && tf>0)
                wantPitch=fmaxf(-0.22f,fminf(0.22f,atan2f(b->airPt[1]-vi->pos[1]-1,d)));
            float cone=fminf(0.045f,2.35f/fmaxf(40,d));
            if (now>=b->rocketNext && tf>0 && d<380 && nose_on(vi,b->airPt,1,cone,cone) &&
                veh_los(vi->pos,b->airPrev,3.5f)){
                b->levels[BC2_EiaFire]=1;
                b->rocketNext=now+0.28;
            }
            b->vehProgressAt = now;
            if (!b->airLogged) { b->airLogged = 1; static int dfLogs; if (dfLogs++ < 20) rt_log("vehicles: %s engages an enemy helicopter %.0f m away", b->name, d); }
        }
    } else b->airOn = 0;
    if (!b->airOn) b->airLogged = 0;
    if (!b->airOn && patrol && now>=b->breakUntil && now>=b->shootAt) {
        b->shootAt=now+0.25;
        b->engageUntil=vehicle_target(b,vi->pos,420,b->tTarget,&b->tTgtVeh,1)?now+0.40:0;
    }

    if (gunship && !land && (b->hState==HS_CRUISE || b->hState==HS_LOITER)) {
        if (b->rocketPulses>=3) {
            b->breakUntil=now+5; b->breakHeading=escape_heading(vi,heading); b->rocketPulses=0; b->engageUntil=0;
        }
        if (!b->airOn && now>=b->breakUntil && now<b->engageUntil && live_gun_target(b,vi,420)) {
            track_gun_target(b, now);
            float d=dist2d(vi->pos,b->tTarget);
            if (d<70 || agl<20) {
                b->breakUntil=now+5; b->breakHeading=escape_heading(vi,heading); b->rocketPulses=0; b->engageUntil=0;
            } else {
                float aim[3]; memcpy(aim,b->tTarget,sizeof aim);
                float flight=vehicle_intercept_time(vi->pos,aim,b->tgtVel,150.0f);
                for (int j=0;j<3;j++) aim[j]+=b->tgtVel[j]*flight;
                int safeRocket=crew_clear(b,vi->pos,aim,flight,8.0f);
                aim[1]+=4.905f*flight*flight;
                wantHeading=heading_to(vi->pos,aim);
                wantPitch=fabsf(wrap_pi(wantHeading-heading))>0.5f ? 0 :
                    fmaxf(-0.55f,fminf(0.05f,atan2f(aim[1]-vi->pos[1],d)));
                float cone=fminf(0.04f,(b->tTgtVeh?2.7f:2.3f)/fmaxf(50,d));
                if (safeRocket && flight>0 && now>=b->rocketNext && los_clear(vi->pos,b->tTarget,b->tTgtVeh ? 2.0f : 0.65f) && nose_on(vi,aim,1,cone,cone)) {
                    b->levels[BC2_EiaFire]=1; groundRocket=1;
                }
                b->vehProgressAt=now;
            }
        }
        if (now<b->breakUntil) {
            b->levels[BC2_EiaFire]=0; altHold=1; wantAlt=fmaxf(wantAlt,52);
            wantPitch=b->breakUntil-now>4 ? 0.18f : -0.18f;
            wantHeading=b->breakHeading; b->vehProgressAt=now;
        }
    }
    /* 1.6.3: keep inside the battlefield - the box round every flag, M-COM and spawn plus 60 m. Outside it BC2 counts down
       and kills the pilot ("return to the battlefield"): turn back for the middle of the map */
    int pullingUp=!land && agl>6 && (b->hState==HS_CRUISE || b->hState==HS_LOITER) &&
        flight_guard(b,vi,now,vx,vz,vy,heading);
    if(pullingUp){
        altHold=1;wantAlt=agl+14;wantPitch=0.22f;wantHeading=b->tac.turnAway;
        b->levels[BC2_EiaFire]=0;b->vehProgressAt=now;
    }
    if (g_world.boundsValid && !land && agl > 6) {
        const float m = 60;
        float cx = (g_world.boundsMin[0] + g_world.boundsMax[0]) * 0.5f, cz = (g_world.boundsMin[2] + g_world.boundsMax[2]) * 0.5f;
        int out = vi->pos[0] < g_world.boundsMin[0] - m || vi->pos[0] > g_world.boundsMax[0] + m || vi->pos[2] < g_world.boundsMin[2] - m || vi->pos[2] > g_world.boundsMax[2] + m;
        int nearEdge = vi->pos[0] < g_world.boundsMin[0] - m * 0.4f || vi->pos[0] > g_world.boundsMax[0] + m * 0.4f || vi->pos[2] < g_world.boundsMin[2] - m * 0.4f || vi->pos[2] > g_world.boundsMax[2] + m * 0.4f;
        if (out || (nearEdge && fabsf(wrap_pi(wantHeading - heading_to(vi->pos, (float[3]){cx, 0, cz}))) > 1.6f)) {
            b->levels[BC2_EiaFire]=0;
            float ctr[3] = {cx, vi->pos[1], cz};
            wantHeading = heading_to(vi->pos, ctr); altHold = 1; if (wantAlt < 35) wantAlt = 35;
            wantPitch = fabsf(wrap_pi(wantHeading - heading)) > 0.6f ? 0.0f : -0.12f;   /* turn on the spot, then fly back in (nose down = forward) */
            if (now - b->fenceLogAt > 20) { b->fenceLogAt = now; static int fl; if (fl++ < 12) rt_log("vehicles: %s's helicopter at the edge of the battlefield (%.0f, %.0f) - turning back to the middle", b->name, vi->pos[0], vi->pos[2]); }
        }
    }
    {
        if(pullingUp) wantPitch=0.22f;
        float collSign = c->collSign ? c->collSign : 1.0f;
        float wantVy;
        if (land) wantVy = agl > 8 ? -3.5f : -fmaxf(0.6f, agl * 0.35f);
        else if (altHold) wantVy = fmaxf(-4.0f, fminf(5.0f, (wantAlt - agl) * 0.5f));
        else wantVy = 0;
        b->hBias += (wantVy - vy) * 0.12f * sdt; if (b->hBias > 0.8f) b->hBias = 0.8f; if (b->hBias < -0.8f) b->hBias = -0.8f;
        b->levels[BC2_EiaThrottle] = fmaxf(-1, fminf(1, collSign * ((wantVy - vy) * 0.25f + b->hBias)));
        if (land && agl < 1.0f) b->levels[BC2_EiaThrottle] = -collSign * 0.3f;
        if (c->pitchSign) b->levels[BC2_EiaPitch] = fmaxf(-1, fminf(1, c->pitchSign * ((wantPitch - pitch) * 2.0f - pr * 0.5f)));
        int rollAct = c->rollAction ? c->rollAction : BC2_EiaRoll, yawAct = c->yawAction ? c->yawAction : BC2_EiaYaw;
        if (c->rollSign)  b->levels[rollAct] = fmaxf(-1, fminf(1, c->rollSign * ((0 - roll) * 2.0f - rr * 0.5f)));
        if (c->yawSign) { steer = fmaxf(-1, fminf(1, wrap_pi(wantHeading - heading) * 1.5f - yr * 0.3f)); b->levels[yawAct] = c->yawSign * steer; }
        /* control test: only the tested axis gets the fixed input, the rest keeps it level */
        if (rawCyclic == HS_TEST_PITCH) b->levels[BC2_EiaPitch] = 0.6f;
        else if (rawCyclic == HS_TEST_ROLL) b->levels[c->tryAlt ? BC2_EiaStrafe : BC2_EiaRoll] = 0.6f;
        else if (rawCyclic == HS_TEST_YAW) b->levels[c->tryAlt ? BC2_EiaStrafe : BC2_EiaYaw] = 0.8f;
    }
    /* the preset controls do not turn this one (full rudder, no turn for 3 s): test its controls in the air */
    if (c->presetHeli == 1 && agl > 10) {
        if (fabsf(steer) > 0.8f && fabsf(yr) < 0.05f) b->hNoTurn += sdt; else b->hNoTurn = 0;
        if (b->hNoTurn > 3) {
            b->hNoTurn = 0; c->presetHeli = 2; c->ok = 0; c->pitchSign = c->rollSign = c->yawSign = 0; c->rollAction = c->yawAction = 0;
            rt_log("vehicles: '%s' does not turn with the usual controls - testing them", vi->name);
            heli_set(b, HS_TEST_PITCH, now);
        }
    }
    if (!b->airOn && !gunship && b->hState == HS_CRUISE) {   /* targets of opportunity on the way */
        float tp[3]; int isVeh = 0;
        if (now >= b->shootAt) { b->shootAt = now + 0.33; if (vehicle_target(b, vi->pos, 300, tp, &isVeh, 0)) { memcpy(b->tTarget, tp, 12); b->engageUntil = now + 1.0; } }
        if (now < b->engageUntil) { float tf = dist3(vi->pos, b->tTarget) / 150.0f, aimp[3] = {b->tTarget[0], b->tTarget[1] + 0.5f * 9.81f * tf * tf, b->tTarget[2]};
            if (nose_on(vi, aimp, 1.0f, 0.03f + 3.0f / fmaxf(30, dist3(vi->pos, b->tTarget)), 0.04f + 3.0f / fmaxf(30, dist3(vi->pos, b->tTarget)))) b->levels[BC2_EiaFire] = 1; }
    }
    if(pullingUp){ b->levels[BC2_EiaFire]=0;b->levels[BC2_EiaAltFire]=0; }
    if (b->levels[BC2_EiaFire] && !groundRocket) {
        const float *aim=b->airOn?b->airPt:b->tTarget;
        if(!crew_clear(b,vi->pos,aim,dist3(vi->pos,aim)/150.0f,4.0f)) b->levels[BC2_EiaFire]=0;
    }
    if (groundRocket && b->levels[BC2_EiaFire]) {
        static unsigned passLog[5];
        b->rocketNext=now+0.35;
        ++b->rocketPulses;
        if (g_cfg.verbose || passLog[b->team]++<20)
            rt_log("rocket pass: %s team %d pilot fire at %s",vi->name,b->team,b->tTgtVeh?"vehicle":"infantry");
    }
    b->yaw = yaw_from_heading(heading); b->pitch = 0;
    if (g_cfg.verbose && now - b->steerAt > 2) { b->steerAt = now;
        rt_log("vehicles: %s heli state %d agl %.1f vy %.1f pitch %.2f->%.2f roll %.2f hdg %.2f->%.2f thr %.2f pin %.2f rin %.2f yin %.2f flag %d %.0f m, timer %.0f", b->name, b->hState, agl, vy, pitch, wantPitch, roll,
               heading, wantHeading, b->levels[BC2_EiaThrottle], b->levels[BC2_EiaPitch], b->levels[BC2_EiaRoll], b->levels[BC2_EiaYaw], f, distFlag, b->hLoiterUntil - now); }
}

/* in a vehicle: drive or ride. levels are vehicle controls here. */
/* 1.5: stopping. Live 1.4 (Phu Bai Valley): a T-54 held on Brake while passengers boarded reversed 37 m, and one held on
   Brake for its turret test backed 20 m - BC2's Brake input is the reverse pedal once the vehicle is slow. Phoenix never
   presses it now: a moving vehicle is slowed with the throttle against its motion, a slow one is just left at 0. */
static void veh_hold(Bot *b, const DriveCalib *c)
{
    float fs = b->vFwd * (c && c->fwdSign < 0 ? -1.0f : 1.0f);   /* + = the way the throttle drives it */
    b->levels[BC2_EiaThrottle] = fabsf(fs) > 0.9f ? fmaxf(-1, fminf(1, -fs * 0.3f)) : 0;
    b->levels[BC2_EiaBrake] = 0; b->levels[BC2_EiaHandBrake] = 0;
}
/* 1.6.6: what is in front of a wheeled vehicle's bumper, below the 1.2 m wall feelers: a barrel, a road blocker, a
   low wall (rays at 0.5 m over the ground there), and the ground every 0.8 m - a step or a stair up or down, a kerb
   too high for it, a drop. Returns the distance to the first hazard (1e9 none); kind 1 low obstacle, 2 step, 3 drop. */
#include "terrain323.inc"
static float veh_hazard(const VehicleInfo *vi, float heading, float bumper, float stepMax, float range, int *kind, float *where)
{
    float sx = sinf(heading), sz = cosf(heading), fx = vi->pos[0] + sx * bumper, fz = vi->pos[2] + sz * bumper, h[3], n[3];
    float a[3] = {fx, vi->pos[1] + 1.0f, fz}, c[3] = {fx, vi->pos[1] - 6.0f, fz};
    *kind = 0;
    if (!eng_ray(a, c, h, n) || h[1] > vi->pos[1] + 0.5f) return 1e9f;   /* no ground found there (or our own hull) */
    float g0 = h[1], best = 1e9f;
    for (int k = -1; k <= 1; k++) {
        float hh = heading + k * 0.32f, p0[3] = {fx, g0 + 0.5f, fz}, p1[3] = {fx + sinf(hh) * range, g0 + 0.5f, fz + cosf(hh) * range};
        if (eng_ray(p0, p1, h, n) && n[1] < 0.6f) { float d = dist2d(p0, h) * (k ? 1.2f : 1.0f); if (d < best) { best = d; *kind = 1; memcpy(where, h, 12); } }
    }
    float prev = g0, prevD = 0;
    for (float d = 0.8f; d <= range && d < best; d += 0.8f) {
        float x = fx + sx * d, z = fz + sz * d, t0[3] = {x, prev + 1.3f, z}, t1[3] = {x, prev - 2.5f, z};
        if (!eng_ray(t0, t1, h, n)) {
            float u0[3] = {x, prev + 4.0f, z};
            if (eng_ray(u0, t1, h, n) && h[1] > prev + 1.0f) { best = d; *kind = 1; } else { best = d; *kind = 3; }   /* a wall / a drop */
            where[0] = x; where[1] = prev; where[2] = z; break;
        }
        float dy = h[1] - prev;
        if (fabsf(dy) > stepMax && (fabsf(dy - prevD) > stepMax * 0.6f || fabsf(dy) > 0.9f) &&
           (fabsf(dy)>.52f || !rolling_ground(x,z,sx,sz,prev,stepMax<.35f?.68f:1.05f))) { best = d; *kind = 2; where[0] = x; where[1] = h[1]; where[2] = z; break; }
        prevD = dy; prev = h[1];
    }
    return best;
}
/* 1.6.10: vehicle routes are kept and reused - vehicles drive the same few trips (base to the first flags, flag to flag),
   and a route planned once from a spot to a flag is good for the next vehicle there, without waiting for the planner.
   A kept route is used only if every leg of it is still on the drive map (cheap, no rays); a hazard cut on it drops it. */
#define VRC_N 48
typedef struct { float from[3], pts[MAX_PATH_PTS * 3]; int n, flag, partial; float gap; double at; unsigned level; } VRoute;
static VRoute g_vrc[VRC_N];
static int vroute_find(const float *from, int flag, double now)
{
    int best = -1; float bd = 15.0f;
    for (int i = 0; i < VRC_N; i++) { VRoute *r = &g_vrc[i];
        if (!r->n || r->flag != flag || r->level != g_world.levelSerial || now - r->at > 600 || fabsf(r->from[1] - from[1]) > 4) continue;
        float d = dist2d(r->from, from); if (d < bd) { bd = d; best = i; } }
    if (best < 0) return -1;
    VRoute *r = &g_vrc[best];
    if (!navg_drive_line_ok(from, r->pts)) return -1;
    for (int k = 1; k < r->n; k++) if (!navg_drive_line_ok(&r->pts[(k - 1) * 3], &r->pts[k * 3])) { r->n = 0; return -1; }
    return best;
}
static void vroute_store(const float *from, int flag, const float *pts, int n, int partial, float gap, double now)
{
    if (n < 2 || partial) return;
    int slot = 0; for (int i = 0; i < VRC_N; i++) {
        if (g_vrc[i].n && g_vrc[i].flag == flag && dist2d(g_vrc[i].from, from) < 15.0f) { slot = i; break; }
        if (g_vrc[i].at < g_vrc[slot].at) slot = i; }
    VRoute *r = &g_vrc[slot]; memcpy(r->from, from, 12); memcpy(r->pts, pts, (size_t)n * 12); r->n = n; r->flag = flag; r->partial = partial;
    r->gap = gap; r->at = now; r->level = g_world.levelSerial;
}
static void vroute_drop_near(const float *p) { for (int i = 0; i < VRC_N; i++) for (int k = 0; k < g_vrc[i].n; k++) if (dist2d(&g_vrc[i].pts[k * 3], p) < 6.0f) { g_vrc[i].n = 0; break; } }

static int name_has(const char *n, const char *sub)
{
    char u[64]; int i = 0; for (; n[i] && i < 63; i++) u[i] = (char)toupper((unsigned char)n[i]); u[i] = 0;
    return strstr(u, sub) != NULL;
}
/* ---------------------------------------------------------------- 1.7.9: traffic
   Other vehicles on a driver's route. Every 0.25 s the driver finds the nearest vehicle standing on its route (within
   the two hulls' half-widths of the line) in the next 35 m:
   - one moving the same way: follow it at a gap (slow at 16 m, stop at 9 m) - waiting is not being stuck;
   - one coming the other way: both keep right for a few seconds;
   - one stopped (an empty one after 1 s, a crewed one after 3 s): look for a safe way round - beside it on the left or
     the right, 1.5 m clear of both hulls, on the drive map, with nothing solid in the way of either side of the hull -
     and drive round it and straight back onto the route 10 m past it. No safe way round: wait; still blocked after
     10 s, that stretch of road counts as jammed and is closed for a while, and the driver takes another road. */
static void veh_size(const char *nm, float *hw, float *hl)
{
    int quad = name_has(nm, "QUAD") || name_has(nm, "ATV");
    *hw = quad ? 0.8f : veh_tracked(nm) ? 2.0f : 1.4f; *hl = quad ? 1.2f : veh_tracked(nm) ? 3.8f : 2.6f;
}
/* another vehicle within r of p (live positions; for "that low obstacle is a vehicle") */
static int veh_other_near(const float *p, uint32_t self, float r)
{
    for (int i = 0; i < g_world.vehCount; i++) { const VehicleInfo *o = &g_world.veh[i];
        if (o->entity == self || o->kind == VK_FIXED || dist2d(o->pos, p) > r + 40) continue;
        VehicleInfo live; if (!world_vehicle_read(o->entity, &live)) continue;
        float hw, hl; veh_size(o->name, &hw, &hl);
        if (dist2d(live.pos, p) < r + hl && fabsf(live.pos[1] - p[1]) < 4) return 1; }
    return 0;
}
/* the point on the route `along` metres from the vehicle's projection (pathIdx on) */
static void route_point_at(const Bot *b, const float *from, float along, float *out)
{
    float walked = 0, cur[3]; memcpy(cur, from, 12); memcpy(out, &b->path[(b->pathLen - 1) * 3], 12);
    for (int k = b->pathIdx < 1 ? 1 : b->pathIdx; k < b->pathLen; k++) {
        const float *p1 = &b->path[k * 3]; float seg = dist2d(cur, p1);
        if (walked + seg >= along) { float t = seg > 1e-3f ? (along - walked) / seg : 0; for (int j = 0; j < 3; j++) out[j] = cur[j] + (p1[j] - cur[j]) * t; return; }
        walked += seg; memcpy(cur, p1, 12);
    }
}
static int body_clear(const float *a, const float *e, float hw, const float *skip, float skipR)
{
    float hd = heading_to(a, e), rx = cosf(hd), rz = -sinf(hd);
    for (int sd = -1; sd <= 1; sd++) {
        float p0[3] = {a[0] + rx * hw * sd, a[1] + 1.0f, a[2] + rz * hw * sd}, p1[3] = {e[0] + rx * hw * sd, e[1] + 1.0f, e[2] + rz * hw * sd}, h[3], n[3];
        if (eng_ray(p0, p1, h, n) && n[1] < 0.6f && !(skip && dist2d(h, skip) < skipR)) return 0;
    }
    return 1;
}
static int tracks_supported(const float *from, float *to, float hw)
{
    float length = dist2d(from, to);
    if (length < 0.1f) return 1;
    float rx = (to[2] - from[2]) * hw / length;
    float rz = (from[0] - to[0]) * hw / length;
    int samples = (int)ceilf(length / 1.5f);
    float ground[2] = {from[1], from[1]}, startHeight = 0;
    for (int k = 0; k <= samples; k++) {
        float t = (float)k / samples;
        for (int side = -1; side <= 1; side += 2) {
            float top[3] = {from[0] + t * (to[0] - from[0]) + side * rx,
                            ground[side > 0] + 1.6f,
                            from[2] + t * (to[2] - from[2]) + side * rz};
            float bottom[3] = {top[0], top[1] - 3.6f, top[2]}, hit[3], normal[3];
            if (!eng_ray(top, bottom, hit, normal) || normal[1] < 0.72f) return 0;
            if (k && fabsf(hit[1] - ground[side > 0]) > 0.2f + 0.65f * length / samples) return 0;
            ground[side > 0] = hit[1];
        }
        if (fabsf(ground[0] - ground[1]) > 0.48f * 2 * hw) return 0;
        if (!k) startHeight = (ground[0] + ground[1]) * 0.5f;
    }
    to[1] = from[1] + (ground[0] + ground[1]) * 0.5f - startHeight;
    return 1;
}

/* Clear a post beside the hull before swinging the corners into a turn. */
static int pullout_clear(Bot *b,const VehicleInfo *v,float hd)
{
    float w,l; veh_size(v->name,&w,&l);
    float x=sinf(hd), z=cosf(hd);
    float nose[3]={v->pos[0]+x*l,v->pos[1],v->pos[2]+z*l};
    float end[3]={nose[0]+x*4.5f,nose[1],nose[2]+z*4.5f};
    if (!rn_leg(b->team,v->pos,end) || veh_other_near(nose,v->entity,w+.5f) ||
        veh_other_near(end,v->entity,w+.5f) ||
        !tracks_supported(v->pos,nose,w) || !tracks_supported(nose,end,w) ||
        !body_clear(nose,end,w,NULL,0)) return 0;
    /* Additional rays between the tracks catch narrow posts. */
    for(int i=-7;i<=7;i++){
        if(!i)continue;
        float offset=w*i/8.0f;
        float a[3]={nose[0]+z*offset,nose[1]+.85f,nose[2]-x*offset};
        float e[3]={end[0]+z*offset,end[1]+.85f,end[2]-x*offset},hit[3],normal[3];
        if(eng_ray(a,e,hit,normal) && normal[1]<.6f)return 0;
    }
    return 1;
}
static int can_reverse(Bot *b, const VehicleInfo *vi, float heading, double now)
{
    if (vi->entity == b->rearVehicle && now < b->rearCheckAt) return !b->rearBlocked;
    b->rearVehicle = vi->entity;
    b->rearCheckAt = now + 0.2;
    float hw, hl;
    veh_size(vi->name, &hw, &hl);
    float fx = sinf(heading), fz = cosf(heading);
    float bumper[3] = {vi->pos[0] - (hl + 0.25f) * fx, vi->pos[1], vi->pos[2] - (hl + 0.25f) * fz};
    float end[3] = {bumper[0] - 3.0f * fx, bumper[1], bumper[2] - 3.0f * fz};
    b->rearBlocked = !tracks_supported(vi->pos, bumper, hw) || !tracks_supported(bumper, end, hw) || !body_clear(bumper, end, hw, NULL, 0) ||
                     veh_other_near(end, vi->entity, hw);
    if(!b->rearBlocked && friendly_crossing(b,vi,heading+PI,3.5f,hw,hl,1))b->rearBlocked=1;
    return !b->rearBlocked;
}

/* Probe whether another hull could travel beside the route through this section. */
static int side_lane(const float *gate, float hd, float hw, int side)
{
    float dx = sinf(hd), dz = cosf(hd), offset = side * (2 * hw + 1);
    float p[3] = {gate[0] + dz * offset - dx * 3, gate[1], gate[2] - dx * offset - dz * 3};
    float q[3] = {p[0] + dx * 6, p[1], p[2] + dz * 6};
    return navg_drive_line_ok(p, q) && tracks_supported(p, q, hw) && body_clear(p, q, hw, NULL, 0);
}

static int gate_wait(Bot *b, const VehicleInfo *vi, double now)
{
    if (b->gateLease > now) {
        float progress = (vi->pos[0]-b->gate[0])*b->gateDir[0] + (vi->pos[2]-b->gate[2])*b->gateDir[1];
        if (progress <= b->gateLength + 3 && dist2d(vi->pos,b->gate) < 28) {
            if ((vi->pos[0]-b->gateStart[0])*b->gateDir[0]+(vi->pos[2]-b->gateStart[2])*b->gateDir[1]>1) {
                memcpy(b->gateStart, vi->pos, 12); b->gateLease = now + 8;
            }
            return 0;
        }
        b->gateLease = 0; b->gateRetry = now + 1;
    } else if (b->gateLease) { b->gateLease = 0; b->gateRetry = now + 4; }
    if (now < b->gateProbe) return b->gateWait;
    b->gateProbe = now + 0.3; b->gateWait = 0;
    if (b->pathLen < 2 || b->pastEnd) return 0;
    float hw, hl; veh_size(vi->name, &hw, &hl);
    for (int ahead = 5; ahead <= 17; ahead += 4) {
        float p[3], q[3]; route_point_at(b, vi->pos, (float)ahead, p);
        route_point_at(b, vi->pos, ahead + 3.0f, q);
        if (dist2d(p,q) < 1) continue;
        for (int j=0; j<MAX_BOTS; j++) {
            Bot *o=&g_bots[j];
            if (o!=b && o->used && o->team==b->team && o->gateLease>now &&
                o->vehRole==VR_DRIVER && o->vehicle && o->state==BS_ALIVE &&
                dist2d(o->gate,p)<5 && fabsf(p[1]-o->gate[1])<3) {
                b->gateWait=1; return 1;
            }
        }
        float hd = heading_to(p,q);
        if (now < b->gateRetry || side_lane(p,hd,hw,1) || side_lane(p,hd,hw,-1)) continue;
        memcpy(b->gate,p,12); memcpy(b->gateStart,vi->pos,12);
        b->gateDir[0]=sinf(hd); b->gateDir[1]=cosf(hd); b->gateLength=hl;
        b->gateLease=now+8;
        if (g_cfg.verbose) rt_log("narrow road: %s reserved %.0f %.0f",b->name,p[0],p[2]);
        return 0;
    }
    return 0;
}

static float bend_speed_limit(float cornerSpeed, float downhill, float distance)
{
    float braking = fmaxf(1.1f,3.0f-6.0f*downhill);
    cornerSpeed *= fmaxf(0.65f,1.0f-downhill);
    return sqrtf(cornerSpeed*cornerSpeed + 2*braking*fmaxf(0,distance-4));
}

static int transport(const VehicleInfo *vi)
{
    return vi->kind == VK_GROUND && vi->seats > 1 && !veh_armoured(vi->name);
}

static int clear_of_route(const Bot *b, const float *end, float clearance)
{
    for (int i=1;i<b->pathLen;i++) {
        const float *a=&b->path[(i-1)*3], *z=&b->path[i*3];
        float x=z[0]-a[0], y=z[2]-a[2], len=x*x+y*y;
        float t=len>0.01f ? ((end[0]-a[0])*x+(end[2]-a[2])*y)/len : 0;
        t=fminf(1,fmaxf(0,t));
        if (fabsf(a[1]+(z[1]-a[1])*t-end[1])<4 &&
            hypotf(end[0]-a[0]-x*t,end[2]-a[2]-y*t)<clearance) return 0;
    }
    return 1;
}
static int find_shoulder(Bot *b,const VehicleInfo *vi,float hd,float hw,float hl,const float *rider,float out[3])
{
    float q[3]; route_point_at(b,vi->pos,9,q);
    float road=dist2d(vi->pos,q)>3 ? heading_to(vi->pos,q) : hd;
    float best=1e30f;
    for (int side=1;side>=-1;side-=2) {
        float off=(2*hw+3)*side;
        float end[3]={vi->pos[0]+sinf(road)*9+cosf(road)*off,vi->pos[1],
                      vi->pos[2]+cosf(road)*9-sinf(road)*off};
        float distance=rider?dist3(end,rider):0;
        if (distance>=best || (rider && (distance>25 || distance<hl+1))) continue;
        if (!tracks_supported(vi->pos,end,hw) || !navg_drive_line_ok(vi->pos,end) ||
            !clear_of_route(b,end,hw+2.5f) || !body_clear(vi->pos,end,hw,NULL,0) ||
            veh_other_near(end,vi->entity,hl)) continue;
        memcpy(out,end,12);best=distance;
    }
    return best<1e30f;
}
/* stay = 1: at a flag we hold, park on the shoulder (not blocking the road) and stay there until the next flag;
   stay = 0: at the end of a road short of the flag, park off it and walk (1.8.9) */
static int pull_off(Bot *b, const VehicleInfo *vi, int flag, double now, int stay)
{
    if (!transport(vi)) return 0;
    DriveCalib *c = calib_for(vi->data, 0);
    if (!c || c->ok <= 0) return 0;
    if (b->pullFlag != flag) { b->pullFlag = flag; b->pullState = 0; }
    if (b->pullState < 0) return 0;
    /* 2.0: parked at a flag we hold, the driver stays with the vehicle until it gets its next flag (1.8.9 parked and got
       out at every flag, enemy ones too: harness, 20% fewer km driven and 20% fewer flags taken - the transports were
       left behind and no crew captured from inside). After 60 s the normal "waiting too long" logic takes over. */
    if (b->pullState == 2) {
        if (g_world.cps[flag].owner != b->team || now > b->pullUntil) { b->pullState = -1; return 0; }
        veh_hold(b, c); b->vehProgressAt = now; return 1;
    }
    float hw, hl; veh_size(vi->name,&hw,&hl);
    float hd = vi->heading + (c->fwdSign < 0 ? PI : 0);
    if (!b->pullState) {
        if (b->pathLen < 2) { b->pullState=-1; return 0; }
        if (find_shoulder(b,vi,hd,hw,hl,NULL,b->pullGoal)) {
            b->pullState=1; b->pullUntil=now+7;
        }
        if (!b->pullState) { b->pullState=-1; return 0; }
    }
    if (now>b->pullUntil || (now>=b->pullCheck &&
        (veh_other_near(b->pullGoal,vi->entity,hl) || !body_clear(vi->pos,b->pullGoal,hw,NULL,0)))) {
        b->pullState=-1; return 0;
    }
    if (now>=b->pullCheck) b->pullCheck=now+0.25;
    if (dist2d(vi->pos,b->pullGoal)<2.0f) {
        veh_hold(b,c);
        if (fabsf(b->vFwd)<1) {
            if (stay) { b->pullState=2; b->pullUntil=now+60; if (g_cfg.verbose) rt_log("parking: %s parked '%s' off the road at the flag", b->name, vi->name); }
            else { b->pullState=-1; vehicle_leave(b,now,"parked off road at objective"); }
        }
    } else {
        float err=wrap_pi(heading_to(vi->pos,b->pullGoal)-hd);
        b->levels[c->steerAction]=fmaxf(-1,fminf(1,err*1.8f))*c->steerSign;
        b->levels[BC2_EiaThrottle]=b->vFwd*c->fwdSign>4 ? -0.3f : 0.42f;
    }
    b->vehProgressAt=now; return 1;
}

static int spare_seat(const VehicleInfo *v,uint32_t player)
{
    for (int seat=1;seat<v->seats;++seat)
        if (!eng_vehicle_occupant(v->entity,seat) && eng_vehicle_seat_allowed(v->entity,player,seat)) return 1;
    return 0;
}
static void request_pickup(const BC2ObservedPlayer *p,uint32_t aimed,double now)
{
    if (p->entry || !p->soldierValid || !p->transformValid || p->health<=0) return;
    Bot *best=NULL; float stop[3],nearest=38;
    for (int i=0;i<MAX_BOTS;++i) {
        Bot *b=&g_bots[i];
        if (!b->used || b->state!=BS_ALIVE || b->team!=(int)p->team || b->vehRole!=VR_DRIVER ||
            !b->vehicle || (aimed && aimed!=b->vehicle)) continue;
        if (b->ridePlayer==p->pointer && b->rideId==p->id && b->rideLevel==g_world.levelSerial && now<b->rideUntil) return;
        if (b->ridePlayer && now<b->rideUntil) continue;
        const VehicleInfo *v=veh_info(b->vehicle);
        if (!v || !transport(v) || b->pathLen<2 || eng_vehicle_occupant(v->entity,0)!=b->player) continue;
        float d=dist3(v->pos,p->position);
        DriveCalib *c=calib_for(v->data,0);
        if (d>nearest || !c || c->ok<=0 || !spare_seat(v,p->pointer)) continue;
        float hw,hl,goal[3];veh_size(v->name,&hw,&hl);
        if (!find_shoulder(b,v,v->heading+(c->fwdSign<0?PI:0),hw,hl,p->position,goal)) continue;
        best=b;nearest=d;memcpy(stop,goal,12);
    }
    if (!best) {
        if (g_cfg.botChat) eng_send_chat(p->pointer,"Phoenix","No friendly transport can pull over here.",0);
        return;
    }
    best->ridingPlayer=0;best->ridePlayer=p->pointer;best->rideId=p->id;best->rideLevel=g_world.levelSerial;
    best->rideVehicle=best->vehicle;best->rideUntil=now+10;best->rideWaiting=0;
    memcpy(best->rideStop,stop,12);
    if (g_cfg.botChat) eng_send_chat(p->pointer,best->name,"Pulling over for you.",0);
    rt_log("pickup: %s accepted player %u at %.0f m",best->name,p->id,nearest);
}
static int pickup_drive(Bot *b,const VehicleInfo *v,double now)
{
    if (!b->ridePlayer) return 0;
    int i=world_find_player(b->ridePlayer,b->rideId);
    const BC2ObservedPlayer *p=i<0?NULL:&g_world.obs.players[i];
    DriveCalib *c=calib_for(v->data,0);
    if (p && !p->isAI && p->team==(unsigned)b->team && b->rideLevel==g_world.levelSerial &&
        b->rideVehicle==v->entity && eng_player_controlled(p->pointer)==v->entity) {
        b->ridingPlayer=p->pointer;b->ridePlayer=0;b->pathAt=0;b->vehProgressAt=now;g_directorAt=0;
        rt_log("pickup: player %u boarded %s; resuming route",p->id,b->name);
        return 0;
    }
    if (!p || p->isAI || p->team!=(unsigned)b->team || b->rideLevel!=g_world.levelSerial ||
        b->rideVehicle!=v->entity || now>=b->rideUntil || !c || c->ok<=0 ||
        p->entry || !p->soldierValid ||
        !p->transformValid || p->health<=0 || dist3(v->pos,p->position)>48 || !spare_seat(v,p->pointer)) {
        b->ridePlayer=0;b->pathAt=0;b->vehProgressAt=now;return 0;
    }
    if (!b->rideWaiting && dist2d(v->pos,b->rideStop)<2.5f) {
        b->rideWaiting=1;b->rideUntil=now+14;
        if (g_cfg.botChat) eng_send_chat(p->pointer,b->name,"Stopped. Hop in!",0);
    }
    if (b->rideWaiting) veh_hold(b,c);
    else {
        float hw,hl;veh_size(v->name,&hw,&hl);
        if (!tracks_supported(v->pos,b->rideStop,hw) || !navg_drive_line_ok(v->pos,b->rideStop) ||
            !body_clear(v->pos,b->rideStop,hw,NULL,0) || veh_other_near(b->rideStop,v->entity,hl)) {
            b->ridePlayer=0;b->pathAt=0;return 0;
        }
        float hd=v->heading+(c->fwdSign<0?PI:0);
        float err=wrap_pi(heading_to(v->pos,b->rideStop)-hd);
        b->levels[c->steerAction]=fmaxf(-1,fminf(1,err*1.8f))*c->steerSign;
        b->levels[BC2_EiaThrottle]=b->vFwd*c->fwdSign>4?-0.3f:0.42f;
    }
    b->vehProgressAt=now;return 1;
}

/* Check other parked hulls along each leg of a proposed passing lane. */
static int lane_has_vehicle(const float *a,const float *z,float hw,uint32_t self,uint32_t blocker)
{
    float dx=z[0]-a[0], dz=z[2]-a[2], len2=dx*dx+dz*dz;
    for(int i=0;i<g_world.vehCount;i++){
        const VehicleInfo *o=&g_world.veh[i]; VehicleInfo live;
        if(o->entity==self || o->entity==blocker || dist2d(a,o->pos)>80 ||
           !world_vehicle_read(o->entity,&live)) continue;
        float t=len2>0.01f ? ((live.pos[0]-a[0])*dx+(live.pos[2]-a[2])*dz)/len2 : 0;
        t=fmaxf(0,fminf(1,t));
        float width,length;veh_size(o->name,&width,&length);
        if(fabsf(a[1]+(z[1]-a[1])*t-live.pos[1])<4 &&
           hypotf(a[0]+t*dx-live.pos[0],a[2]+t*dz-live.pos[2])<hw+length) return 1;
    }
    return 0;
}
#include "convoy325.inc"
static int veh_bypass_plan(Bot *b, const VehicleInfo *vi, float ownHW, const float *op, float ohw, float ohl, float gap)
{
    /* the road's direction at the blocker */
    float a[3], c[3]; route_point_at(b, vi->pos, fmaxf(0, gap - 4), a); route_point_at(b, vi->pos, gap + 4, c);
    float hd = dist2d(a, c) > 1 ? heading_to(a, c) : vi->heading, fx = sinf(hd), fz = cosf(hd), rx = cosf(hd), rz = -sinf(hd);
    int armour=veh_armoured(vi->name);
    float off = ownHW + ohw + 1.5f, rejoin[3];
    route_point_at(b, vi->pos, gap + ohl + 10.0f, rejoin);
    int order[2] = {1, -1}; if (b->laneSide < 0) { order[0] = -1; order[1] = 1; }   /* right first (keep right), unless it chose left before */
    for(int attempt=0;attempt<(armour?6:4);attempt++){
        int sd=order[attempt%2];
        if(attempt==2)off=ownHW+ohw+(armour?.85f:ownHW+2.5f);
        if(attempt==4)off=ownHW+ohw+3.5f;
        float pad=armour?5.75f:3.f;
        if(armour){
            route_point_at(b,vi->pos,gap+ohl+(attempt>=4?17.f:12.f),rejoin);
            float reach=(rejoin[0]-op[0])*fx+(rejoin[2]-op[2])*fz;
            if(reach<ohl+pad+2)continue;
        }
        float p1[3] = {op[0] - fx * (ohl + pad) + rx * off * sd, op[1], op[2] - fz * (ohl + pad) + rz * off * sd};
        float p2[3] = {op[0] + fx * (ohl + pad) + rx * off * sd, op[1], op[2] + fz * (ohl + pad) + rz * off * sd};
        if(!rn_leg(b->team,vi->pos,p1) || !rn_leg(b->team,p1,p2) || !rn_leg(b->team,p2,rejoin))continue;
        if (!navg_drive_line_ok(vi->pos, p1) || !navg_drive_line_ok(p1, p2) || !navg_drive_line_ok(p2, rejoin)) continue;
        if (!tracks_supported(vi->pos, p1, ownHW) || !tracks_supported(p1, p2, ownHW) || !tracks_supported(p2, rejoin, ownHW)) continue;
        if (!body_clear(vi->pos, p1, ownHW, op, ohw + 1.0f) || !body_clear(p1, p2, ownHW, op, ohw + 1.0f) || !body_clear(p2, rejoin, ownHW, op, ohw + 1.0f)) continue;
        if (lane_has_vehicle(vi->pos,p1,ownHW,vi->entity,b->trafEnt) ||
            lane_has_vehicle(p1,p2,ownHW,vi->entity,b->trafEnt) ||
            lane_has_vehicle(p2,rejoin,ownHW,vi->entity,b->trafEnt)) continue;
        memcpy(b->bypass[0], p1, 12); memcpy(b->bypass[1], p2, 12); memcpy(b->bypass[2], rejoin, 12);
        b->passBest=1e6f;b->passProbe=b->passHeld=0;b->passBlocked=0;b->bypassN = 3; b->bypassI = 0; b->bypassSide = sd; b->laneSide = (float)sd;
        return sd;
    }
    return 0;
}
static float convoy_gap(float speed,float leaderSpeed)
{
    return fminf(30,12+fmaxf(0,speed)*0.65f+fmaxf(0,speed-leaderSpeed)*0.7f);
}
#ifdef PHX_HARNESS
int vehicle_spacing_weapons_test(void)
{
    if (convoy_gap(0,0)!=12 || convoy_gap(18,5)<=convoy_gap(18,18) ||
        convoy_gap(18,18)<=convoy_gap(5,5)) return 1;
    VehicleInfo tank={0}, jeep={0};
    strcpy(tank.name,"M1A2"); strcpy(jeep.name,"HMMWV");
    if(use_vehicle_secondary(&tank,0,NULL,0,90)!=VSEC_COAX ||
       use_vehicle_secondary(&tank,0,&jeep,1,90)!=VSEC_COAX ||
       use_vehicle_secondary(&tank,0,&tank,1,90)!=VSEC_NONE ||
       use_vehicle_secondary(&tank,1,NULL,0,90)!=VSEC_NONE) return 2;
    strcpy(tank.name,"BMD3");
    if(use_vehicle_secondary(&tank,0,&jeep,1,60)!=VSEC_MISSILE ||
       use_vehicle_secondary(&tank,0,NULL,0,60)!=VSEC_NONE) return 3;
    strcpy(tank.name,"T54");
    if(use_vehicle_secondary(&tank,0,NULL,0,14)!=VSEC_FLAME ||
       use_vehicle_secondary(&tank,0,NULL,0,30)!=VSEC_NONE) return 4;
    puts("Convoy gaps and driver alternate-fire choices passed.");
    return 0;
}
#endif
static void veh_traffic(Bot *b, const VehicleInfo *vi, float vehHeading, float fwdSpeed, double now)
{
    if (now < b->trafAt) return;
    b->hqHold = 0;
    b->trafAt = now + 0.25; b->trafThr = 1.0f; b->trafGap = 99;
    if(b->bypassN)return;
    if(b->pathLen<2 || b->pastEnd){b->trafEnt=0;b->trafStillSince=b->trafWaitSince=0;return;}
    float ownHW, ownHL; veh_size(vi->name, &ownHW, &ownHL);
    int best = -1; float bestGap = 35, bestLat = 0; VehicleInfo bl; memset(&bl, 0, sizeof bl);
    for (int i = 0; i < g_world.vehCount; i++) { const VehicleInfo *o = &g_world.veh[i];
        if (o->entity == vi->entity || o->kind == VK_FIXED || o->kind == VK_HELI || o->kind == VK_EMPLACE || dist2d(o->pos, vi->pos) > 80) continue;
        if (o->entity == b->trafIgnore && now < b->trafIgnoreUntil) continue;   /* (given up waiting for that one: the stuck escape handles it) */
        VehicleInfo live; if (!world_vehicle_read(o->entity, &live)) continue;
        if (dist2d(live.pos, vi->pos) > 40) continue;
        /* 1.8.4: an enemy-crewed vehicle is a target, not traffic - live 1.8.2, an Abrams and a T-90 met on the road,
           each "can't get past the stopped" other, re-routed and drove off instead of fighting */
        { int et = 0; for (int s2 = 0; s2 < o->seats && !et; s2++) { uint32_t oc = eng_vehicle_occupant(o->entity, s2); int tm = oc ? player_team(oc) : 0; if (tm > 0 && tm != b->team) et = 1; }
          if (et && now >= b->tankAdvanceUntil) continue; }
        float ohw, ohl; veh_size(o->name, &ohw, &ohl);
        /* along the route from the vehicle's own spot: nearest approach of the route line to that hull */
        float walked = 0, cur[3]; memcpy(cur, vi->pos, 12);
        for (int k = b->pathIdx < 1 ? 1 : b->pathIdx; k < b->pathLen && walked < 35; k++) {
            const float *p1 = &b->path[k * 3]; float sx = p1[0] - cur[0], sz = p1[2] - cur[2], L2 = sx * sx + sz * sz;
            float t = L2 > 1e-4f ? ((live.pos[0] - cur[0]) * sx + (live.pos[2] - cur[2]) * sz) / L2 : 0; t = fmaxf(0, fminf(1, t));
            float q[3] = {cur[0] + sx * t, cur[1], cur[2] + sz * t}, lat = dist2d(q, live.pos), g = walked + sqrtf(L2) * t - ownHL - ohl;
            if (fabsf(live.pos[1] - (cur[1] + t * (p1[1] - cur[1]))) < 5 && lat < ownHW + ohw + 0.6f && g > -ownHL-ohl && g < bestGap && (t > 0 || k > 1)) { bestGap = fmaxf(g, 0); best = i; bestLat = lat; memcpy(&bl, &live, sizeof bl); memcpy(bl.name, o->name, 48); break; }
            walked += sqrtf(L2); memcpy(cur, p1, 12);
        }
    }
    (void)bestLat;
    if (best < 0) { b->trafEnt = 0; b->trafStillSince = b->trafWaitSince = 0; return; }
    /* its speed and which way it goes */
    float vx = 0, vz = 0; double st = now - b->trafPrevAt;
    if (b->trafEnt == bl.entity && st > 0.05 && st < 1.0) { vx = (bl.pos[0] - b->trafPrev[0]) / (float)st; vz = (bl.pos[2] - b->trafPrev[2]) / (float)st; }
    b->trafPrevAt = now;
    if (b->trafEnt != bl.entity) { b->trafStillSince = b->trafWaitSince = 0; }
    b->trafEnt = bl.entity; memcpy(b->trafPrev, bl.pos, 12); memcpy(b->trafPos, bl.pos, 12);
    float sp = hypotf(vx, vz), along = sp > 0.5f ? (vx * sinf(vehHeading) + vz * cosf(vehHeading)) / sp : 0;
    b->trafSpeed = sp; b->trafGap = bestGap;
    if (sp > 1.5f && along < -0.5f) {
        b->laneUntil=now+3.0; b->laneSide=1;
        if (bestGap<convoy_gap(fwdSpeed,0)) b->trafThr=fwdSpeed>3 ? -0.6f : 0;
        return;
    }   /* coming at us: keep right */
    if (sp>1.5f && along<=0.5f && bestGap<convoy_gap(fwdSpeed,0)) {
        /* Yield to a crossing vehicle until its hull clears the route. */
        b->trafThr=fwdSpeed>2 ? -0.6f : 0;
        b->vehProgressAt=now;
        return;
    }
    if (sp > 1.5f) {   /* the same way: follow at a gap */
        b->trafStillSince = 0;
        /* (1.8.1: only when catching it up - a leader going as fast as us is no reason to crawl behind it) */
        float follow=convoy_gap(fwdSpeed,sp);
        if (along > 0.5f && sp >= fwdSpeed - 1.0f && bestGap >= follow) return;
        b->trafThr = bestGap < follow*0.65f ? (fwdSpeed > 2 ? -0.4f : 0) :
                     bestGap < follow ? 0.45f : bestGap < follow+5 ? 0.75f : 1.0f;
        if (bestGap < follow) b->vehProgressAt = now;
        return;
    }
    /* stopped (or parked): wait a moment, then go round */
    if (!b->trafStillSince) b->trafStillSince = now;
    if (!b->trafWaitSince) b->trafWaitSince = now;
    uint32_t crewP = eng_vehicle_occupant(bl.entity, 0); int crewed = crewP != 0;
    int armour=veh_armoured(vi->name);
    Bot *lead=crewP && player_team(crewP)==b->team?bot_of_player(crewP):NULL;
    double still=now-b->trafStillSince;
    int queue=armour && (b->gateWait || now<b->gateLease ||
        (lead && (lead->gateWait || now<lead->gateLease || now<lead->vehWaitUntil)) ||
        pass_claimed(b,bl.entity,now));
    if(queue && bestGap<24){
        b->trafThr=bestGap>11?.38f:fwdSpeed>2?-.4f:0;
        b->vehProgressAt=now;b->trafWaitSince=now;return;
    }
    /* Let a boarding driver or a line of vehicles finish departing. */
    if (b->hqDeparture && crewP && player_team(crewP) == b->team && bestGap < 22 &&
        still < pass_delay(armour,1,1)) {
        b->hqHold = bestGap < 11;
        b->trafThr = b->hqHold ? 0 : 0.45f;
        b->vehProgressAt = now;
        return;
    }
    b->trafThr = bestGap < 7 ? (fwdSpeed > 2 ? -0.4f : 0.0f) : bestGap < 14 ? 0.45f : 1.0f;
    b->vehProgressAt = now;
    if(armour && bestGap<11)b->trafThr=fwdSpeed>2?-.45f:0;
    if(armour && bestGap<4.5f && !queue && still>pass_delay(1,crewed,b->hqDeparture) &&
       now>b->passBackRetry && fabsf(fwdSpeed)<1.5f && now>=b->reverseUntil &&
       now>=b->escUntil && can_reverse(b,vi,vehHeading,now)){
        b->passBackUntil=now+2.7;b->passBackRetry=now+12;
        b->passBackEntity=bl.entity;memcpy(b->passStart,vi->pos,12);
        rt_log("tank clearance: %08x making room behind %08x",vi->entity,bl.entity);
    }
    if(!queue && (!armour || (bestGap>=4.5f && now>=b->passBackUntil)) && still>=pass_delay(armour,crewed,b->hqDeparture) && now>=b->bypassTryAt && bestGap<25){
        b->bypassTryAt = now + 1.0;
        float ohw, ohl; veh_size(bl.name, &ohw, &ohl);
        float delta=bl.heading-vehHeading, cs=fabsf(cosf(delta)), sn=fabsf(sinf(delta));
        float width=ohw*cs+ohl*sn; ohl=ohl*cs+ohw*sn; ohw=width;
        int sd = veh_bypass_plan(b, vi, ownHW, bl.pos, ohw, ohl, bestGap + ownHL + ohl);
        if (sd) {
            if(armour)rt_log("tank pass: %08x around %08x %s side %d gap %.1f after %.1fs",vi->entity,bl.entity,bl.name,sd,bestGap,still);
            b->passDeadline=now+32;b->bypassUntil = now + 15; b->trafThr = 1.0f; b->trafStillSince = b->trafWaitSince = 0;
            static int bl2; if (bl2++ < 40 || g_cfg.verbose) rt_log("vehicles: %s goes round the stopped '%s' %.0f m ahead on the %s and back onto its route", b->name, bl.name, bestGap, sd > 0 ? "right" : "left");
            return;
        }
    }
    if(armour && !queue && lead && lead->vehicle==bl.entity && lead->vehRole==VR_DRIVER &&
       still>2 && !lead->trafEnt && !lead->bypassN && now>=lead->tankOrderUntil &&
       now>=lead->tankAdvanceUntil && !lead->pastEnd && lead->pathIdx<lead->pathLen){
        lead->tankAdvanceUntil=now+5;lead->hullUntil=0;
    }
    if (now>=b->passBackUntil && now - b->trafWaitSince > (armour?6:10)) {   /* no way round: that stretch is jammed - another road */
        b->trafWaitSince = now;
        /* 1.8.2: a jam, not a closure - live, a quad stopped for a second at a flag closed the main road for 4 minutes
           and every driver on it re-routed; a vehicle moves on, a closed road stays closed */
        rn_vehicle_jam(bl.pos, crewed ? 1.5f : 3.0f, now);
        /* a second time at the same one: stop waiting for it - backing out and the escape take over */
        if (!armour && b->trafIgnore == bl.entity) { if (++b->trafFails >= 2) { b->trafIgnoreUntil = now + 20; b->trafFails = 0; } } else { b->trafIgnore = bl.entity; b->trafFails = 1; }
        b->pathStrict = 0; b->pathAt = 0; memcpy(b->pathFrom, vi->pos, 12);
        static int jl; if (jl++ < 30 || g_cfg.verbose) rt_log("vehicles: %s can't get past the stopped '%s' at (%.0f, %.0f) - takes another road", b->name, bl.name, bl.pos[0], bl.pos[2]);
    }
}
/* 1.7.9: a driver at a flag its team holds, with nobody attacking it, drives on: to the nearest flag the team does
   not hold (one under attack by the enemy first), or - every flag held - to the owned flag nearest the enemy */
static int veh_next_flag(Bot *b, const float *pos, int cur, int patrol)
{
    int nf = g_world.cpCount < MAX_CPS ? g_world.cpCount : MAX_CPS, best = -1; float bs = 1e30f;
    for (int f = 0; f < nf; f++) { CapturePoint *cp = &g_world.cps[f];
        if (!cp_capturable(cp) || f == cur || cp->owner == b->team || b->avoidCp == f) continue;
        int two=b->team==1 || b->team==2;
        float v=dispatch_cost(dist2d(pos,cp->pos),!cp->owner,
            two?g_cpEnemyNear[b->team][f]:0,two?g_cpEnemyNear[3-b->team][f]:0,crew_commitment(b,f));
        if (v < bs) { bs = v; best = f; } }
    if (best >= 0) return best;
    for (int f = 0; f < nf; f++) { CapturePoint *cp = &g_world.cps[f];
        if (!cp_capturable(cp) || f == cur || !((b->team<=2 && g_cpEnemyNear[b->team][f]) || (cp->attacker && cp->attacker != b->team))) continue;
        float v = dist2d(pos, cp->pos); if (v < bs) { bs = v; best = f; } }
    if (best >= 0 || !patrol) return best;
    float esp[3]; int haveE = team_spawn_near(3 - b->team, NULL, esp);
    for (int f = 0; f < nf; f++) { CapturePoint *cp = &g_world.cps[f];
        if (!cp_capturable(cp) || f == cur) continue;
        float v = haveE ? dist2d(esp, cp->pos) : dist2d(pos, cp->pos); if (v < bs) { bs = v; best = f; } }
    return best;
}
static int infantry_can_capture(Bot *driver,int flag,double now)
{
    const CapturePoint *cp=&g_world.cps[flag];
    float radius=cp->isObj ? 3 : fmaxf(3,cp->radius*0.7f);
    Bot *best=NULL; float bestDistance=100;
    for(int i=0;i<g_world.obs.count;i++){
        const BC2ObservedPlayer *p=&g_world.obs.players[i];
        if(p->pointer==driver->player || (int)p->team!=driver->team || !p->soldierValid ||
           !p->transformValid || p->health<=0) continue;
        uint32_t controlled=eng_player_controlled(p->pointer);
        if(controlled && controlled!=p->controllable && eng_vehicle_seats(controlled)>0) continue;
        float d=dist2d(p->position,cp->pos);
        if(d<=radius && fabsf(p->position[1]-cp->pos[1])<4) return 1;
        Bot *foot=bot_of_player(p->pointer);
        if(!foot || foot->state!=BS_ALIVE || foot->vehRole || foot->stuckCount>=2 || d>=bestDistance) continue;
        if(foot->aFlag==flag && foot->pathLen>1 && !foot->pathPartial &&
           dist2d(&foot->path[3*(foot->pathLen-1)],cp->pos)<radius+3) return 1;
        float t=fmaxf(0,(d-radius+1)/fmaxf(1,d));
        float edge[3]; for(int j=0;j<3;j++) edge[j]=p->position[j]+(cp->pos[j]-p->position[j])*t;
        int reachable=navg_direct_foot(p->position,edge);
        if(!reachable && navg_ready()){
            float steps[MAX_PATH_PTS*3]; int pending=0;
            int n=navg_path((int)(foot-g_bots),p->position,edge,steps,MAX_PATH_PTS,&pending);
            if(pending) return 1; /* keep the crew while pathfinding is busy */
            reachable=n>0 && dist2d(&steps[(n-1)*3],cp->pos)<radius+3 &&
                      fabsf(steps[(n-1)*3+1]-cp->pos[1])<4;
        }
        if(foot && ordered_flag(foot)>=0 && ordered_flag(foot)!=flag) continue;
        if(reachable){best=foot;bestDistance=d;}
    }
    if(!best) return 0;
    if(best->aFlag!=flag || best->aRole!=OBJ_ATTACK) assign(best,flag,OBJ_ATTACK,now);
    return 1;
}
/* Sample from the projected track position, including a fraction of the last
   segment. A high waypoint beyond the lookahead must not trigger a climb. */
static float route_rise_ahead(const Bot *b, const float *start, float remaining)
{
    const float *from = start;
    float rise = 0;
    for (int k = b->pathIdx; k < b->pathLen && remaining > 0; ++k) {
        const float *to = &b->path[3*k];
        float length = dist2d(from, to);
        if (length > 0.01f) {
            float fraction = fminf(1, remaining / length);
            float height = from[1] + fraction * (to[1] - from[1]);
            rise = fmaxf(rise, height - start[1]);
            remaining -= length;
        }
        from = to;
    }
    return rise;
}

static int tank_climb_boost(double now, double *until, float pitch, float rise, int driving)
{
    if (!driving || pitch < -0.055f) {
        *until = 0;
        return 0;
    }
    if (pitch > 0.06f || rise > 0.9f)
        *until = now + 0.85;
    return now < *until;
}

#include "tankrelief.inc"
#include "push323.inc"
#include "lightjam.inc"
#include "depart.inc"
static void vehicle_brain(Bot *b, double now, float dt, uint32_t veh)
{
    b->tac.driverReady=0;
    memset(b->levels, 0, sizeof b->levels);
    VehicleInfo vi; memset(&vi, 0, sizeof vi);
    if (!world_vehicle_read(veh, &vi)) return;
    {   /* speed along the hull's +z (smoothed), for braking with the throttle and the drive checks */
        double t = now - b->vPrevAt;
        if (b->vPrevVeh == veh && t > 0.015 && t < 0.5) {
            float vf = ((vi.pos[0] - b->vPrev[0]) * sinf(vi.heading) + (vi.pos[2] - b->vPrev[2]) * cosf(vi.heading)) / (float)t;
            if (fabsf(vf) < 60) { b->vFwdPrev = b->vFwd; b->vFwd = b->vFwd * 0.6f + vf * 0.4f; }
        } else if (b->vPrevVeh != veh) { b->vFwd = b->vFwdPrev = 0; }
        memcpy(b->vPrev, vi.pos, 12); b->vPrevAt = now; b->vPrevVeh = veh;
    }
    const VehicleInfo *known = veh_info(veh);
    if (known) { char nm[48]; memcpy(nm, known->name, 48); memcpy(vi.name, nm, 48); vi.kind = known->kind; vi.team = known->team; }
    { const DriveCalib *ac = calib_for(vi.data, 0); if (ac && ac->air) vi.kind = VK_HELI; }
    memcpy(b->pos, vi.pos, 12);
    uint32_t driver = eng_vehicle_occupant(veh, 0);
    if (driver && eng_player_controlled(driver) != veh) driver = 0;
    int seat = driver == b->player ? 0 : -1;
    for (int i = 1; seat < 0 && i < vi.seats; ++i)
        if (eng_vehicle_occupant(veh,i) == b->player) seat = i;
    int role = vi.kind == VK_EMPLACE && seat == 0 ? VR_GUNNER : seat == 0 ? VR_DRIVER : VR_PASSENGER;
    if (b->vehicle != veh || b->seat != seat || b->vehRole != role) {
        lightJams[b-g_bots].vehicle=0;bays[b-g_bots].entity=0;
        b->tac.flightCheck=b->tac.pullUpUntil=0;
        turret_release(b);
        b->driverSeatDeadline = 0; b->vehicle = veh; b->seat = seat;
        b->pinCheck=b->straightUntil=0; b->vehRole = role; b->vehSince = now; b->vehProgressAt = now; b->vehProgressDist = 1e30f;
        memcpy(b->calibStart, vi.pos, 12); b->calibAt = now; b->steerCalib = 0;
        b->hStateAt = 0; b->hFlag = -2; b->vehEnterUntil = 0;
        if (now < b->exitBlockUntil && (driver || role != VR_PASSENGER)) { b->vehRole = VR_NONE; b->vehicle = 0; veh_hold(b, calib_for(vi.data, 0)); return; }   /* could not get out: sit */
        if (b->vehRole == VR_DRIVER && (g_cfg.vehicles < 2 || (vi.kind != VK_GROUND && vi.kind != VK_UNKNOWN && !(vi.kind == VK_HELI && g_cfg.helicopters) && !(vi.kind == VK_BOAT && g_cfg.boats)))) { vehicle_leave(b, now, "not a vehicle bots drive"); return; }
    }
    if (vi.kind!=VK_HELI && g_cfg.botChat && b->vehRole == VR_DRIVER && now >= b->nextRideCheck) {
        b->nextRideCheck = now + 8;
        if (fabsf(b->vFwd) < 2 && humans_near(b, 12, 0)) {
            for (int seat = 1; seat < vi.seats; ++seat) if (!eng_vehicle_occupant(veh, seat)) {
                bot_chat(b, now, CHAT_RIDE, NULL);
                break;
            }
        }
    }
    if (!b->vehSince) { b->vehSince = now; b->pathLen = 0; b->pathPending = 0; b->pathAt = 0; memcpy(b->pathFrom, vi.pos, 12); b->noRouteSince = 0; b->routeWaitSince = 0; }
    if(b->bypassN && now>=b->bypassUntil){
        if(veh_armoured(vi.name))rt_log("tank pass expired: %08x leg %d",vi.entity,b->bypassI);
        b->bypassN=0;b->trafAt=0;b->trafEnt=0;
    }
    if(vi.kind==VK_GROUND && veh_tracked(vi.name) && b->seat==0 && now>=b->tankAuditAt){
        b->tankAuditAt=now+1;
        rt_log("tank audit %08x %s team %d at %.1f %.1f hp %.1f target %08x wait %d route %d/%d",vi.entity,vi.name,b->team,vi.pos[0],vi.pos[2],vi.healthOk?vi.health:-1,b->tTgtRef,!!(b->gateWait||b->trafEnt||b->hqHold),b->pathIdx,b->pathLen);
    }
    if (b->vehicle != b->trafVeh) {
        b->pushRetry=b->pushUntil=b->pushCheck=b->extendCheck=b->groundSample=0; b->climbBoostUntil=0; b->armourContact=0; b->armourScanAt=0; b->shellUntil=b->nextShell=b->settledGunAt=b->hullUntil=b->engageCool=b->vFireAt=0;
        b->rocketPulses=0; b->breakUntil=b->rocketNext=b->engageUntil=0;
        float spawn[3];
        b->hqDeparture = vi.kind == VK_GROUND && team_spawn_near(b->team, vi.pos, spawn) && dist2d(spawn, vi.pos) < 85;
        b->gateLease = b->gateProbe = b->gateRetry = 0; b->gateWait = 0; b->pullState = 0; b->pullFlag = -1;
        b->chaseTarget=0; b->chaseRetry=0; b->spacingPeer=0; b->spacingCheckAt=0; b->reliefUntil=b->reliefAgain=b->vehParkAt=b->tankAdvanceUntil=b->tankStillAt=b->tankOrderUntil=0; b->hqHold = 0; b->trafAt = 0; b->trafStillSince = b->trafWaitSince = 0;
        b->passBackUntil=b->passBackRetry=0;b->trafVeh = b->vehicle; memcpy(b->vStart, vi.pos, 12); memcpy(b->vProgPos, vi.pos, 12); b->bypassN = 0; b->trafEnt = 0; b->laneUntil = 0; }   /* 1.7.9 */   /* 1.6.6: a route from the vehicle, not from where the soldier was */
    if (now < b->vehEnterUntil && b->vehEnterUntil - now < 1.01) { if (b->vehRole == VR_DRIVER) veh_hold(b, calib_for(vi.data, 0)); return; }   /* waiting to retry an exit: stop */
    int f = b->aFlag >= 0 && b->aFlag < g_world.cpCount ? b->aFlag : -1;
    float distFlag = f >= 0 ? dist2d(vi.pos, g_world.cps[f].pos) : 0;
    double inFor = now - b->vehSince;
    /* progress towards the flag (AltBotMod: 35 m in 35 s, else give up) */
    if (f >= 0) { if (distFlag < b->vehProgressDist - 35 || b->vehProgressDist > 1e29f) { b->vehProgressDist = distFlag; b->vehProgressAt = now; } }
    if (b->vehRole == VR_GUNNER) {   /* a stationary weapon: shoot what comes into range, leave when idle */
        b->vehRole = VR_GUNNER;
        if (vehicle_shoot(b, now, &vi, b->seat >= 0 ? b->seat : 0, -1, 1.0f)) b->emplNoTgtAt = now; else if (!b->emplNoTgtAt || inFor < 0.1) b->emplNoTgtAt = now;
        if (turret_calibrating(b)) return;
        const char *why = NULL;
        if (now - b->emplNoTgtAt > 15) why = "nothing to shoot from the stationary weapon";
        else if (inFor > 90) why = "moving on from the stationary weapon";
        else if (f >= 0 && g_world.cps[f].owner != b->team && distFlag > 90 && inFor > 25) why = "needed at the flag";
        else for (int k = 0; k < g_world.obs.count && !why; k++) { const BC2ObservedPlayer *t = &g_world.obs.players[k];
            if (t->team >= 1 && (int)t->team != b->team && t->soldierValid && t->transformValid && t->health > 0 && !t->entry && dist2d(t->position, vi.pos) < 10) why = "enemy too close to the stationary weapon"; }
        if (why) {
            /* 1.8.4: not back on the same idle gun for 3 minutes (live: one bot got on and off the same gun every minute) */
            if (now - b->emplNoTgtAt > 15 || inFor > 90) { b->emplSkipEnt = vi.entity; b->emplSkipUntil = now + 180; }
            b->emplNoTgtAt = 0; b->emplUntil = now + 25;
            vehicle_leave(b, now, why); }
        return;
    }
    if (b->vehRole == VR_PASSENGER) {
        if (driver) b->driverSeatDeadline = 0;
        if (driver && player_team(driver)==b->team && (air_gun(&vi,b->seat) || (b->seat==1 && vi.kind==VK_GROUND && veh_armoured(vi.name)))) {
            const DriveCalib *drive=calib_for(vi.data,0);
            float sign=vi.kind==VK_GROUND && drive && drive->fwdSign<0 ? -1.0f : 1.0f;
            vehicle_shoot(b,now,&vi,b->seat,-1,sign);
            return;
        }
        if (!driver) {
            const DriveCalib *dc = calib_for(vi.data, 0);
            int drivable = vi.kind == VK_GROUND || vi.kind == VK_UNKNOWN ||
                (vi.kind == VK_BOAT && g_cfg.boats) || (vi.kind == VK_HELI && g_cfg.helicopters);
            int canTake = drivable && g_cfg.vehicles >= 2 && !veh_banned(veh, now) &&
                !(dc && (dc->ok < 0 || dc->crashes >= 3));
            turret_release(b);
            if (canTake && !b->driverSeatDeadline && !eng_vehicle_occupant(veh,0)) {
                press(b, BC2_EiaSelectEntry0);
                b->driverSeatDeadline = now + 0.4;
                return;
            }
            if (canTake && now < b->driverSeatDeadline) return;
            /* If a native seat change did not take, dismount. On the ground,
               use the ordinary boarding operation from outside as a fallback. */
            int board = canTake && !eng_vehicle_occupant(veh,0) &&
                (vi.kind != VK_HELI || veh_on_ground(vi.pos));
            leave_seat(b,now,"no active driver",1);
            if (!b->vehicle && board && !eng_vehicle_occupant(veh,0) &&
                eng_enter_vehicle(b->player,veh,0) && eng_vehicle_occupant(veh,0)==b->player)
                veh_claim(veh,b,now,600);
            return;
        }
        vehicle_leave(b,now,"passenger seat occupied with active driver"); return;
    }
    /* ---- driver ---- */
    if(vi.kind==VK_GROUND&&rn_restricted()){
        if(b->roadEpoch!=rn_epoch()){
            b->reliefUntil=b->reliefAgain=b->tankOrderUntil=b->tankAdvanceUntil=b->tankStillAt=b->vehParkAt=0;
            b->roadEpoch=rn_epoch();nav_cancel_path((int)(b-g_bots)+64);
            b->pathLen=b->pathIdx=b->pathStrict=b->pathPending=b->bypassN=b->pastEnd=0;
            b->pathAt=b->reverseUntil=b->escUntil=b->routeWaitSince=b->noRouteSince=b->laneUntil=0;
            b->chaseTarget=0;b->vehProgressAt=now;b->vehProgressDist=1e30f;
            memcpy(b->pathFrom,vi.pos,12);
        }
        if(!g_world.cpCount||!rn_leg(b->team,vi.pos,vi.pos)){
            if(!light_jam(b,&vi,now,0))veh_hold(b,calib_for(vi.data,0));
            return;
        }
    }
    if(vi.kind==VK_GROUND && bay_exit(b,&vi,now))return;
    if(light_jam(b,&vi,now,1))return;
    if (!(vi.kind==VK_GROUND&&rn_restricted())&&pickup_drive(b,&vi,now)) return;
    if (vi.kind == VK_HELI) { heli_brain(b, now, dt, &vi, f, distFlag, inFor); return; }
    /* 1.7.9: a driver always has somewhere to go. No flag, or a flag its team holds that nobody is attacking: on to the
       next one (live: drivers parked on their own flags as guards and got out after 25 s "waiting too long") */
    if (f < 0 || (now >= b->retargetAt && b->aRole!=OBJ_DEFEND && !g_world.cps[f].isObj && g_world.cps[f].owner == b->team && (b->team>2 || !g_cpEnemyNear[b->team][f]) && !(g_world.cps[f].attacker && g_world.cps[f].attacker != b->team))) {
        b->retargetAt = now + 3;
        /* (every flag held: on to another one only after 15 s at this one - a patrol, not a dash back and forth) */
        int nf2 = ordered_flag(b)>=0 ? f : veh_next_flag(b, vi.pos, f, f < 0 || (b->vehZoneAt && now - b->vehZoneAt > 15));
        if (nf2 >= 0 && nf2 != f) {
            static int rl; if (rl++ < 40 || g_cfg.verbose) rt_log("vehicles: %s drives '%s' on to %s (%s)", b->name, vi.name, g_world.cps[nf2].name, f < 0 ? "had no flag" : "its flag is held and quiet");
            assign(b, nf2, g_world.cps[nf2].owner != b->team ? OBJ_ATTACK : OBJ_PATROL, now);
            f = nf2; distFlag = dist2d(vi.pos, g_world.cps[f].pos); b->vehZoneAt = 0; b->vehProgressAt = now; b->vehProgressDist = distFlag;
        }
    }
    if (f < 0) { vehicle_leave(b, now, "no flag to drive to"); return; }
    CapturePoint *cp = &g_world.cps[f];
    /* 1.7.9: progress is also distance driven (25 m) - near the flag, or on a road that goes round, "35 m closer" can't come */
    if (dist2d(vi.pos, b->vProgPos) > 25) { memcpy(b->vProgPos, vi.pos, 12); b->vehProgressAt = now; }
    /* the gun: turret found by test (once per type) and aimed at the nearest threat; without one, armour turns its
       hull onto the target for a few seconds and fires */
    int advancing = 0;
    if (vi.kind == VK_GROUND) {
        if (!b->tankStillAt || dist2d(vi.pos,b->tankAnchor)>3) {
            memcpy(b->tankAnchor,vi.pos,12); b->tankStillAt=now;
        }
        if (veh_tracked(vi.name) && now - b->tankStillAt >= 4 && !b->gateWait && !b->hqHold && !b->trafEnt && !b->reliefUntil && now >= b->tankAdvanceUntil && now >= b->tankOrderUntil) {
            int atObjective = distFlag < (cp->owner == b->team ? cp->radius + 20 : cp->radius * 0.7f);
            if (atObjective && b->aRole!=OBJ_DEFEND && cp->owner == b->team && !cp->isObj && ordered_flag(b)<0 &&
                (b->team>2 || !g_cpEnemyNear[b->team][f])) {
                int next = veh_next_flag(b,vi.pos,f,0);
                if (next >= 0) {
                    assign(b,next,g_world.cps[next].owner == b->team ? OBJ_GUARD : OBJ_ATTACK,now);
                    f=next; cp=&g_world.cps[f]; distFlag=dist2d(vi.pos,cp->pos); atObjective=0;
                }
            }
            if (!atObjective) {
                b->tankAdvanceUntil=now+12;
                b->hullUntil=0; b->tankOrderUntil=0;
                b->pathAt=0; memcpy(b->pathFrom,vi.pos,12);
                if (!b->pathPending && !b->pathStrict && distFlag>=60) b->pathLen=0;
                if (g_cfg.verbose) rt_log("armour: %s stationary for %.1f s, advancing toward %s", vi.name, now-b->tankStillAt, cp->name);
            }
        }
        advancing=now<b->tankAdvanceUntil;
    }
    int engaged = 0;
    {
        DriveCalib *c0 = calib_for(vi.data, 1);
        if (c0 && c0->ok > 0) {
            engaged = vehicle_shoot(b, now, &vi, 0, c0->steerAction, c0->fwdSign < 0 ? -1.0f : 1.0f);
            const TurretCal *driverTest=turcal_for(&vi,0,0,now);
            if (turret_calibrating(b) || (!b->bypassN && driverTest && !driverTest->state && now<driverTest->brakeUntil && now>=driverTest->retryAt)) {
                veh_hold(b, c0); b->levels[c0->steerAction] = 0;
                b->vehProgressAt = now; b->calibAt = now; memcpy(b->calibStart, vi.pos, 12);
                return;
            }

        }
    }
    if (vi.kind == VK_GROUND && !b->bypassN && !b->hqHold && !b->gateWait && now >= b->gateLease && (!b->hqDeparture || !b->trafEnt)) {
        if (now-b->tankStillAt>2 && now>=b->tankOrderUntil && now>=b->spacingCheckAt) {
            b->spacingCheckAt=now+0.5;
            uint32_t previous=b->spacingPeer;
            b->spacingPeer=0;
            for (int j=0;j<g_world.vehCount;j++) {
                const VehicleInfo *ov=&g_world.veh[j];
                if (ov->entity==veh || ov->kind!=VK_GROUND) continue;
                uint32_t driver=eng_vehicle_occupant(ov->entity,0);
                if (!driver || player_team(driver)!=b->team || eng_player_controlled(driver)!=ov->entity) continue;
                Bot *o=bot_of_player(driver);
                if (o && ov->entity>veh) continue; /* just one driver yields */
                VehicleInfo peer;
                if (!world_vehicle_read(ov->entity,&peer) || fabsf(peer.pos[1]-vi.pos[1])>4 ||
                    dist2d(peer.pos,vi.pos)>28) continue;
                b->spacingPeer=ov->entity;
                if (previous!=ov->entity || dist2d(b->spacingPeerPos,peer.pos)>3) {
                    b->spacingSince=now; memcpy(b->spacingPeerPos,peer.pos,12);
                }
                if (now-b->spacingSince<2) break;
                int next=(b->aRole==OBJ_DEFEND || ordered_flag(b)>=0) ? -1 : veh_next_flag(b,vi.pos,f,1);
                if(next>=0 && dist2d(vi.pos,g_world.cps[next].pos)>30 &&
                   dist2d(peer.pos,g_world.cps[next].pos)>dist2d(vi.pos,g_world.cps[next].pos)) {
                    b->tankOrderFlag=next; b->tankOrderUntil=now+25;
                    b->pathLen=0; b->pathAt=0; b->vehZoneAt=0;
                    rt_log("vehicles: %s separates from %s toward %s",b->name,ov->name,g_world.cps[next].name);
                } else {
                    float away=heading_to(peer.pos,vi.pos);
                    for(int k=0;k<5;k++){
                        float hd=away+((k+1)/2)*(k%2?0.55f:-0.55f);
                        float end[3]={vi.pos[0]+sinf(hd)*26,vi.pos[1],vi.pos[2]+cosf(hd)*26};
                        if (!tracks_supported(vi.pos,end,2) || !navg_drive_line_ok(vi.pos,end) ||
                            !body_clear(vi.pos,end,2,NULL,0) || veh_other_near(end,veh,3)) continue;
                        memcpy(b->tankMove,end,12);b->tankOrderFlag=-1;b->tankOrderUntil=now+10;break;
                    }
                }
                break;
            }
        }
        if(now<b->tankOrderUntil && b->tankOrderFlag<0 && !b->bypassN) {
            const DriveCalib *dc=calib_for(vi.data,0);
            if(dc && dc->ok>0 && dist2d(vi.pos,b->tankMove)>3 && body_clear(vi.pos,b->tankMove,2,NULL,0)) {
                float hd=vi.heading+(dc->fwdSign<0 ? PI:0);
                float err=wrap_pi(heading_to(vi.pos,b->tankMove)-hd);
                b->levels[dc->steerAction]=fmaxf(-1,fminf(1,err*1.8f))*dc->steerSign;
                float ahead[3]={vi.pos[0]+sinf(hd)*7,vi.pos[1],vi.pos[2]+cosf(hd)*7};
                int clear=body_clear(vi.pos,ahead,2,NULL,0) && !veh_other_near(ahead,veh,2);
                b->levels[BC2_EiaThrottle]=clear ? (fabsf(err)<0.5f ? 0.5f : 0.25f) : 0;
                b->vehProgressAt=now;return;
            }
            b->tankOrderUntil=0;b->tankStillAt=now;
        }
        if(now<b->tankOrderUntil && b->tankOrderFlag>=0 && b->tankOrderFlag<g_world.cpCount) {
            f=b->tankOrderFlag; cp=&g_world.cps[f]; distFlag=dist2d(vi.pos,cp->pos);
            if (b->aFlag!=f) assign(b,f,cp->owner==b->team ? OBJ_PATROL : OBJ_ATTACK,now);

        }
    }
    if (veh_tracked(vi.name)) {
        /* Look for opposing armour independently of the gun's current target:
           the gunner may still be tracking infantry beside the enemy tank. */
        if (now>=b->armourScanAt) {
            float best=145; b->armourContact=0; b->armourScanAt=now+0.4;
            for (int j=0;j<g_world.vehCount;++j) {
                const VehicleInfo *v=&g_world.veh[j];
                if (v->entity==veh || !veh_armoured(v->name)) continue;
                uint32_t driver=eng_vehicle_occupant(v->entity,0);
                int team=driver?player_team(driver):0;
                if (team<=0 || team==b->team) continue;
                VehicleInfo other;
                if (!world_vehicle_read(v->entity,&other)) continue;
                float distance=dist2d(vi.pos,other.pos);
                float from[3]={vi.pos[0],vi.pos[1]+2,vi.pos[2]};
                float to[3]={other.pos[0],other.pos[1]+2,other.pos[2]};
                if (distance<best && veh_los(from,to,4)) { best=distance; b->armourContact=v->entity; }
            }
        }
        VehicleInfo target;
        uint32_t foe=b->armourContact?eng_vehicle_occupant(b->armourContact,0):0;
        if(!foe || player_team(foe)<=0 || player_team(foe)==b->team)b->armourContact=0;
        if (b->armourContact && world_vehicle_read(b->armourContact,&target)) {
            float separation=dist2d(vi.pos,target.pos);
            DriveCalib *drive=calib_for(vi.data,0);
            float heading=vi.heading+(drive && drive->fwdSign<0 ? PI : 0);
            float forward=b->vFwd*(drive && drive->fwdSign<0?-1:1);
            float braking=fminf(38.0f,fmaxf(forward,0)*fmaxf(forward,0)/10.0f);
            int push=cp->isObj && cp->owner!=b->team;
            float stand=armour_spacing(push,wrap_pi(heading_to(vi.pos,target.pos)-heading),separation);
            if(b->bypassN && stand>28)stand=28;
            int closeAhead=stand>0 && separation<stand;
            int slowAhead=stand>0 && separation<stand+3+braking && forward>3;
            int firing = engaged && b->vFireAt > 0 && now - b->vFireAt < 0.35;
            if (firing && now >= b->engageCool) {
                b->hullUntil = now + 1.25; b->engageCool = now + 10;
            }
            if (closeAhead || slowAhead || (!b->bypassN && !push && !advancing && now >= b->tankOrderUntil && firing && now < b->hullUntil)) {
                veh_hold(b,drive);
                if (closeAhead && separation<stand-6 && forward<1 && forward>-3.5f && can_reverse(b,&vi,heading,now))
                    b->levels[BC2_EiaThrottle]=-0.46f;
                if (g_cfg.verbose && now>=b->spacingLogAt) {
                    rt_log("armour: %s holds spacing at %.0f m",vi.name,separation);
                    b->spacingLogAt=now+10;
                }
                /* Allow the gun to acquire its target even before the driver's
                   road calibration finishes. The chassis can hold position here. */
                if (!drive || drive->ok<=0)
                    vehicle_shoot(b,now,&vi,0,BC2_EiaYaw,1);
                b->vehProgressAt=now; return;
            }
        }
    }
    if(vi.kind==VK_GROUND && !b->bypassN && veh_tracked(vi.name) && tank_backstep(b,&vi,now))return;
    /* passengers walking over (at the start, or after a flag fell): wait up to 7 s for them */
    {
        int boarding = 0;
        for (int k = 0; k < MAX_BOTS; k++) { Bot *o = &g_bots[k]; if (o != b && o->used && o->vehRole == VR_PASSENGER && o->vehicle == veh && !o->vehSince && dist2d(o->pos, vi.pos) < 75) boarding++; }
        if (boarding && !b->vehWaitUntil) b->vehWaitUntil = now + (veh_tracked(vi.name)?3:7);
        if (!boarding) b->vehWaitUntil = 0;
        if (inFor < 3 || (boarding && now < b->vehWaitUntil)) { veh_hold(b, calib_for(vi.data, 0)); if (inFor < 8) { b->calibAt = now; memcpy(b->calibStart, vi.pos, 12); } b->vehProgressAt = now; return; }
    }
    if (cp->owner == b->team && distFlag < fmaxf(28, cp->radius) && pull_off(b,&vi,f,now,1)) return;
    /* at the flag: park in the zone - a crew captures from inside the vehicle - until it falls, then on to
       the next flag the director gives. Nothing happening after 20 s: get out and take it on foot. */
    if (!b->bypassN && (distFlag < cp->radius * 0.7f || (cp->owner == b->team && distFlag < cp->radius + 20))) {
        veh_hold(b, calib_for(vi.data, 0)); b->vehProgressAt = now; b->vehProgressDist = distFlag;
        if (!b->vehZoneAt) b->vehZoneAt = now;
        if(vi.kind==VK_GROUND && veh_tracked(vi.name) && tank_relief(b,&vi,f,now))return;
        if (cp->owner != b->team && now - b->vehZoneAt > 8 && (cp->isObj || cp->attacker != b->team)) {
            if(veh_armoured(vi.name) && infantry_can_capture(b,f,now)) b->vehZoneAt=now;
            else vehicle_leave(b,now,"capture needs infantry - taking it on foot");
            return;
        }
        if (!veh_armoured(vi.name) && cp->owner == b->team && now - b->vehZoneAt > 60 && (b->team>2 || !g_cpEnemyNear[b->team][f])) { vehicle_leave(b, now, "waiting too long for the next flag"); return; }   /* (1.7.9: 60 s, was 25 - it drives on to the next flag as soon as there is one) */
        return;
    }
    b->vehZoneAt = 0;
    /* the drivable route ends short of the flag (it is in a building, up stairs, off-road): park there and walk */
    if (!b->bypassN && !b->chaseTarget && b->pathLen && !b->pathPartial && b->pathIdx >= b->pathLen - 1 && !b->pathPending && dist2d(vi.pos, &b->path[(b->pathLen - 1) * 3]) < 8 && distFlag < 60 &&
        !(vi.kind==VK_GROUND && extend_road(b,&vi,cp,now))) {
        if (pull_off(b,&vi,f,now,0)) return;
        veh_hold(b, calib_for(vi.data, 0));
        /* 1.8.4: a tank or IFV does not get abandoned at the end of the road (live: a T-90 driver parked 50 m from its flag
           and walked off, leaving the tank to the enemy) - it holds there, its guns covering the flag, briefly, then
           drives on to another flag; light vehicles are left as before */
        if (veh_armoured(vi.name) && vi.kind == VK_GROUND) {
            if(veh_tracked(vi.name) && tank_relief(b,&vi,f,now))return;
            if (!b->vehParkAt) b->vehParkAt = now + 8;
            b->vehProgressAt = now;
            if (now > b->vehParkAt || (cp->owner == b->team && !veh_tracked(vi.name))) {
                int nf2 = ordered_flag(b)>=0 ? f : veh_next_flag(b, vi.pos, f, 1); b->vehParkAt = 0;
                if (nf2 >= 0 && nf2 != f) {
                    static int pl; if (pl++ < 30 || g_cfg.verbose) rt_log("vehicles: %s keeps '%s' and drives on to %s (its road ends short of %s)", b->name, vi.name, g_world.cps[nf2].name, cp->name);
                    assign(b, nf2, g_world.cps[nf2].owner != b->team ? OBJ_ATTACK : OBJ_PATROL, now); b->pathLen = 0; b->pathAt = 0; b->vehZoneAt = 0; b->vehProgressDist = 1e30f;
                } else if(cp->owner!=b->team && !infantry_can_capture(b,f,now)) vehicle_leave(b,now,"road ends and no infantry can capture");
            }
            return;
        }
        if (!b->vehParkAt) b->vehParkAt = now + 2;
        if (now > b->vehParkAt) vehicle_leave(b, now, "end of the drivable route - on foot from here");
        return;
    }
    /* Try a temporary alternate before abandoning a stalled vehicle. */
    if(vi.kind==VK_GROUND && now-b->vehProgressAt>18 && now-b->trainRerouteAt>18 &&
       b->pathIdx>=0 && b->pathIdx<b->pathLen && !b->pathPending && now>b->reverseUntil &&
       !engaged && !b->armourContact && !b->trafEnt && !b->hqHold && now>b->escUntil) {
        const float *p=&b->path[3*b->pathIdx];
        float length=dist2d(p,vi.pos);
        if(length>2 && length<70 && fabsf(p[1]-vi.pos[1])<6){
            float point[3],t=fminf(1,8/length);
            for(int k=0;k<3;k++) point[k]=vi.pos[k]+t*(p[k]-vi.pos[k]);
            if(!veh_other_near(point,vi.entity,5)){
                int repeat=b->jamCar==veh && b->jamFlag==f && now-b->trainRerouteAt<100 &&
                    dist2d(vi.pos,b->jamFrom)<14;
                rn_vehicle_jam(point,repeat?4:2,now);rn_stall(b->team,point);
                memcpy(b->jamFrom,vi.pos,12);b->jamCar=veh;b->jamFlag=f;
                vroute_drop_near(point);
                b->trainRerouteAt=now; b->pathLen=0; b->pathAt=0; b->pathStrict=0;
                int alt=(repeat && !cp->isObj && ordered_flag(b)<0 && b->aRole!=OBJ_DEFEND &&
                         !cp->attacker && distFlag>35)?veh_next_flag(b,vi.pos,f,0):-1;
                if(alt>=0 && alt!=f){
                    b->avoidCp=f;b->avoidUntil=now+50;
                    assign(b,alt,g_world.cps[alt].owner==b->team?OBJ_DEFEND:OBJ_ATTACK,now);
                    b->vehProgressAt=now;b->vehProgressDist=dist2d(vi.pos,g_world.cps[alt].pos);
                    rt_log("vehicles: repeated blockage - switch %c to %c",'A'+f,'A'+alt);
                    veh_hold(b,calib_for(vi.data,0));return;
                }
                rt_log("vehicles: progress stalled - takes another road");
            }
        }
    }
    if (now - b->vehProgressAt > 35 && vi.kind != VK_BOAT) { veh_ban(veh, now, 45); vehicle_leave(b, now, "no progress in 35 s"); return; }
    DriveCalib *c = calib_for(vi.data, 1);
    if (!c) { vehicle_leave(b, now, "calibration table full"); return; }
    if (!c->ok && !c->presetGround && (vi.kind == VK_GROUND || vi.kind == VK_BOAT)) {
        /* every BC2 ground vehicle tested live (Abrams, T-90, CAV, Humvee, Cobra, BMD-3, quads) drives the same way: Throttle
           forward along +z, Yaw steers, +1 towards -heading. Drive off at once (1.1's test rolled and reversed for ~8 s);
           the first metres check it and flip a sign if the vehicle disagrees. */
        c->presetGround = 1; c->ok = 1; c->steerAction = BC2_EiaYaw; c->steerSign = -1; c->fwdSign = 1;
    }
    float vehHeading = vi.heading + (c->fwdSign < 0 ? PI : 0);
    if(seat==0 && c->ok>0 && vi.kind==VK_GROUND && veh_armoured(vi.name) &&
       now>=b->reverseUntil && now>=b->escUntil && !b->gateWait && !b->hqHold) {
        b->tac.driverAt=now; b->tac.tankHeading=vehHeading;
        b->tac.tankSpeed=b->vFwd*(c->fwdSign<0?-1:1); b->tac.driverReady=1;
    }
    /* control test: phase 1 throttle only (which way is forward), phase 2.. which input steers */
    static const int steerCand[3] = {BC2_EiaYaw, BC2_EiaStrafe, BC2_EiaRoll};
    if (c->ok < 0) { vehicle_leave(b, now, "bots cannot drive this vehicle"); return; }
    if (!c->ok) {
        double t = now - b->calibAt;
        if (b->steerCalib == 0) {
            b->levels[BC2_EiaThrottle] = 1;
            if (t > 3.5) {
                float moved = dist2d(vi.pos, b->calibStart);
                if (moved < 2.0f) {   /* wedged, or the engine needed longer: try again later; give up on the type after 3 */
                    if (++c->fails >= 3) c->ok = -1;
                    rt_log("vehicles: driving test - '%s' did not move with Throttle (%.1f m)%s", vi.name, moved, c->ok < 0 ? " three times - bots will not drive it" : " - will try again");
                    vehicle_leave(b, now, "vehicle does not respond"); return; }
                if (vi.pos[1] - b->calibStart[1] > 2.5f) {   /* an unnamed helicopter: hand it to the pilot code */
                    c->air = 1; c->ok = 0; c->collSign = 0;
                    rt_log("vehicles: driving test - '%s' climbed %.1f m: a helicopter%s", vi.name, vi.pos[1] - b->calibStart[1], g_cfg.helicopters ? " - flying it" : " - Helicopters=0, getting out");
                    if (!g_cfg.helicopters) { c->ok = -1; vehicle_leave(b, now, "aircraft"); }
                    else { b->hStateAt = 0; }
                    return;
                }
                float mh = heading_to(b->calibStart, vi.pos);
                c->fwdSign = fabsf(wrap_pi(mh - vi.heading)) > PI / 2 ? -1.0f : 1.0f;
                b->steerCalib = 1; b->calibAt = now; b->calibStartHeading = vi.heading;
                rt_log("vehicles: driving test - '%s' moves with Throttle (%.1f m in %.1f s), model forward %s", vi.name, moved, t, c->fwdSign > 0 ? "+z" : "-z");
                b->unpinTries = 0; memcpy(b->calibStart, vi.pos, 12);
            }
        } else if (b->steerCalib <= 3) {
            int a = steerCand[b->steerCalib - 1];
            if (now < b->reverseUntil) {
                b->levels[BC2_EiaThrottle] = vi.kind == VK_BOAT || can_reverse(b, &vi, vehHeading, now) ? -1 : 0;
                b->calibAt = now; b->calibStartHeading = vi.heading; memcpy(b->calibStart, vi.pos, 12);
                return;
            }
            b->levels[BC2_EiaThrottle] = 0.7f; b->levels[a] = 1;
            if (t > 2.2) {
                float dh = wrap_pi(vi.heading - b->calibStartHeading);
                if (fabsf(dh) <= 0.25f && dist2d(vi.pos, b->calibStart) < 3.0f && b->unpinTries++ < 3) {
                    /* it did not roll (against a wall after the throttle test): back up and try the same input again */
                    b->reverseUntil = now + 0.6; return;
                }
                if (fabsf(dh) > 0.25f) {
                    c->steerAction = a; c->steerSign = dh > 0 ? 1.0f : -1.0f; c->ok = 1;
                    rt_log("vehicles: driving test - '%s' steers with input %d (%s), +1 turns %s (%.2f rad in %.1f s)", vi.name, a,
                           a == BC2_EiaYaw ? "Yaw" : a == BC2_EiaStrafe ? "Strafe" : "Roll", dh > 0 ? "towards +heading" : "towards -heading", dh, t);
                } else { b->steerCalib++; b->calibAt = now; b->calibStartHeading = vi.heading; memcpy(b->calibStart, vi.pos, 12); b->unpinTries = 0; }
            }
        } else {
            if (++c->fails >= 3) c->ok = -1;
            rt_log("vehicles: driving test - no input steered '%s'%s", vi.name, c->ok < 0 ? " (3 tries) - bots will not drive it" : " - will try again");
            b->steerCalib = 0; vehicle_leave(b, now, "cannot steer"); return; }
        return;
    }
    if (vi.kind == VK_BOAT) {   /* boats: steer by the water (1.5) */
        float sdt = dt > 0.005f ? dt : 1.0f / 30, speed = inFor > 0.3 ? dist2d(vi.pos, b->hPrevPos) / sdt : 0; memcpy(b->hPrevPos, vi.pos, 12);
        float wy = vi.pos[1], toFlag = heading_to(vi.pos, cp->pos);
        float routeHeading=transit_heading(b,&vi,cp->pos,28);
        if (!b->boatLand && (distFlag < 85 || now - b->vehProgressAt > 40)) { b->boatLand = 1; rt_log("vehicles: %s brings the boat in to land, %.0f m from flag %c", b->name, distFlag, 'A' + f); }
        if (now >= b->avoidAt) {
            b->avoidAt = now + 0.3;
            float best = vehHeading, bestS = -1e9f;
            for (int k = -6; k <= 6; k++) {
                float hd = vehHeading + k * 0.3f, run = boat_run(vi.pos, hd, wy, 48);
                float sc = fminf(run, 40) - fabsf(wrap_pi(hd - routeHeading)) * 9.0f - fabsf((float)k) * 0.8f - (run < 8 ? 100 : 0);
                if (sc > bestS) { bestS = sc; best = hd; }
            }
            b->escHeading = wrap_pi(best); b->frontClear = boat_run(vi.pos, vehHeading, wy, 24);
        }
        float wantB = b->boatLand ? toFlag : b->escHeading, errB = wrap_pi(wantB - vehHeading);
        float thr = fabsf(errB) < 0.4f ? 1.0f : 0.6f;
        if (!b->boatLand && b->frontClear < 10) thr = 0.4f;
        if (b->boatLand) thr = fminf(thr, 0.7f);
        if (engaged) thr = fminf(thr, 0.6f);
        b->levels[BC2_EiaThrottle] = thr; b->levels[c->steerAction] = fmaxf(-1, fminf(1, errB * 1.8f)) * c->steerSign; b->levels[BC2_EiaBrake] = 0;
        b->pvPrevThr = thr; b->pvPrevHeading = vehHeading; b->pvPrevErr = errB;
        if (!engaged) { b->yaw = yaw_from_heading(wantB); b->pitch = 0; }
        /* aground: the throttle on and not moving - everyone out (near the flag or not) */
        if (thr > 0.5f && speed < 0.7f && inFor > 4) { if (!b->boatAgroundAt) b->boatAgroundAt = now; } else b->boatAgroundAt = 0;
        if (b->boatAgroundAt && now - b->boatAgroundAt > 2.5) { b->boatLand = 0; b->boatAgroundAt = 0; vehicle_leave(b, now, b->boatLand || distFlag < 120 ? "boat landed near the flag" : "boat aground"); return; }
        if (now - b->vehProgressAt > 90) { vehicle_leave(b, now, "the boat is not getting closer"); return; }
        if (g_cfg.verbose && now - b->steerAt > 2) { b->steerAt = now;
            rt_log("vehicles: %s steers a boat at (%.0f, %.0f) heading %.2f want %.2f thr %.2f water ahead %.0f m, flag %c %.0f m%s", b->name, vi.pos[0], vi.pos[2], vehHeading, wantB, thr, b->frontClear, 'A' + f, distFlag, b->boatLand ? " LANDING" : ""); }
        return;
    }
    /* route: the nav path to the flag, followed with a 10 m look-ahead. The request starts where the vehicle was when it
       was asked (1.4 asked again from every new position: a route request restarts when its start moves 4 m, so a vehicle
       rolling on while its long route was searched never got one - half the drives of the 22:54 log were straight lines) */
    float *goal = g_world.cps[f].pos;
    /* A short road diversion for a confirmed enemy vehicle outside the driver's
       effective engagement. Keep the assigned flag and its cached routes intact. */
    const VehicleInfo *contact=b->tTgtVeh && engaged ? veh_info(b->tTgtRef) : NULL;
    int pursue=contact && contact->kind==VK_GROUND && veh_armoured(vi.name) &&
        !b->hqDeparture && !b->hqHold && !b->gateWait && now>=b->gateLease &&
        now>=b->tankOrderUntil && !b->bypassN && ordered_flag(b)<0 &&
        distFlag>cp->radius+25 && now-b->vFireAt>2;
    float range=pursue ? dist2d(vi.pos,b->tTarget) : 0;
    if(b->chaseTarget && (!pursue || contact->entity!=b->chaseTarget ||
       now>=b->chaseUntil || range<110 || range>330)){
        b->chaseTarget=0; b->chaseRetry=now+8;
        nav_cancel_path((int)(b-g_bots)+64); b->pathLen=b->pathStrict=b->pathPending=0;
        b->routeWaitSince=b->noRouteSince=0;
    }
    if(pursue && !b->chaseTarget && now>=b->chaseRetry && range>160 && range<310){
        float fraction=fminf(0.6f,(range-100)/range);
        for(int j=0;j<3;j++) b->chaseGoal[j]=vi.pos[j]+fraction*(b->tTarget[j]-vi.pos[j]);
        b->chaseTarget=contact->entity; b->chaseUntil=now+12;
        nav_cancel_path((int)(b-g_bots)+64); b->pathLen=b->pathStrict=b->pathPending=0;
        b->routeWaitSince=b->noRouteSince=0;
        if(g_cfg.verbose) rt_log("vehicles: %s takes a road toward enemy %s",vi.name,contact->name);
    }
    if(b->chaseTarget) goal=b->chaseGoal;
    /* 1.6.8: the grid is still being built (a map's first round): there is no drive map to plan on. 1.6.6/1.6.7 counted
       that as "no drivable route" - and 1.6.8's 90 s skip then kept every vehicle parked for minutes after the grid was
       done. Get out without marking the vehicle; bots take it again once the map is ready. */
    if (!navg_ready()) { vehicle_leave(b, now, "the map is still being surveyed - no routes yet"); return; }
    /* 1.6.10: a route kept from an earlier trip from here to this flag: drive it now (the planner refreshes it in 15 s) */
    if (!b->pathStrict && !b->pathLen && !b->pathPending) {
        int k = (b->chaseTarget||rn_restricted()) ? -1 : vroute_find(vi.pos, f, now);
        if (k >= 0) { VRoute *r = &g_vrc[k];
            memcpy(b->path, vi.pos, 12); int n = r->n < MAX_PATH_PTS - 1 ? r->n : MAX_PATH_PTS - 1; memcpy(b->path + 3, r->pts, (size_t)n * 12);
            b->pathLen = n + 1; b->pathIdx = 1; b->pathPartial = 0; b->pastEnd = 0; b->routeLeft = 1e9f; b->pathGap = r->gap; b->noRouteSince = 0; b->pathAt = now; memcpy(b->pathGoal, goal, 12); memcpy(b->pathFrom, vi.pos, 12);
            if (g_cfg.verbose) rt_log("vehicles: %s takes the kept route to flag %c (%d points) - no wait for the planner", b->name, 'A' + f, b->pathLen);
        }
    }
    /* 1.7.0: a saved vehicle route (3D map / LearnViewer) that leads towards the flag is driven to its end - it is not
       re-planned every 15 s, not swapped for the drive map's own plan, not dropped when the driver strays (it steers
       back onto it). A driver far from the route's nearest point first takes the drive map to that point. */
    if (b->pathStrict && (dist2d(b->pathGoal, goal) > 5 || !b->pathLen || b->pastEnd)) b->pathStrict = 0;   /* a new flag, a dropped route, or rolled past its end */
    /* 1.7.7: a road closed since this route was planned (another driver found it blocked): if the rest of the route runs
       through it, take another road now - checked only when a closure is added, so it costs nothing on most ticks */
    if (b->blockSerial != rn_block_serial()) {
        b->blockSerial = rn_block_serial();
        if (b->pathStrict && b->pathLen && rn_path_blocked(b->path, b->pathLen, b->pathIdx)) {
            b->pathStrict = 0; b->pathAt = 0; memcpy(b->pathFrom, vi.pos, 12);
            static int ar; if (ar++ < 30) rt_log("routes: %s's road ahead is closed - '%s' takes another road", b->name, vi.name);
        }
    }
    if (b->pathStrict && b->pathLen && b->pathIdx >= b->pathLen - 1 && dist2d(vi.pos, &b->path[(b->pathLen - 1) * 3]) < 10) {
        b->pathStrict = 0; b->pathAt = 0; memcpy(b->pathFrom, vi.pos, 12);   /* its end: the drive map from here */
        static int el; if (el++ < 20) rt_log("routes: %s's '%s' reached the end of its saved route", b->name, vi.name);
    }
    if (!b->pathStrict && (b->pathPending || !b->pathLen || now - b->pathAt > 15 || dist2d(b->pathGoal, goal) > 5)) {
        if (!b->pathPending || dist2d(b->pathFrom, vi.pos) > 60) memcpy(b->pathFrom, vi.pos, 12);
        float out[MAX_PATH_PTS * 3]; int deferred = 0;
        static float rpts[RN_PTS * 3]; float jd = 0; int rid = -1, rn = 0;
        if (navg_ready()) rn = rn_pick_vehicle(b->team,veh_tracked(vi.name), vi.pos, vehHeading, goal, rpts, RN_PTS, &jd, &rid);   /* 1.7.9: with its heading - joins the roads ahead of it */
        int n = 0;
        if (rn >= 2) {
            n = 0;
            if (jd > 10) {   /* the drive map to the route first */
                n = navg_path_vehicle(veh_tracked(vi.name), (int)(b - g_bots), vi.pos, rpts, out, MAX_PATH_PTS - rn - 1, &deferred);
                if (n < 0) n = 0;
            }
            int joinOK = !deferred && rn_prefix(b->team,vi.pos,out,n)==n && rn_leg(b->team,n>0?&out[(n-1)*3]:vi.pos,rpts) && navg_drive_line_ok(n>0 ? &out[(n-1)*3] : vi.pos,rpts);
            if (joinOK) {
                int m = 0; memcpy(b->path, vi.pos, 12); m = 1;
                for (int i = 0; i < n && m < MAX_PATH_PTS; i++) { memcpy(&b->path[m * 3], &out[i * 3], 12); m++; }
                for (int i = 0; i < rn && m < MAX_PATH_PTS; i++) { memcpy(&b->path[m * 3], &rpts[i * 3], 12); m++; }
                b->pathLen = m; b->pathIdx = 1; b->pathPending = 0; b->pastEnd = 0; b->routeLeft = 1e9f; b->pathStrict = 1; b->pathPartial = 0; b->pathGap = 0; b->noRouteSince = 0;
                memcpy(b->pathGoal, goal, 12); b->pathAt = now;
                static int vl; if (vl++ < 30 || g_cfg.verbose) {
                    float rl = 0; for (int i = 1; i < rn; i++) rl += dist2d(&rpts[(i - 1) * 3], &rpts[i * 3]);
                    if (rid < 0) rt_log("routes: %s drives '%s' along the saved roads (%.0f m, %d point(s), joined %.0f m away) towards flag %c", b->name, vi.name, rl, rn, jd, 'A' + f);
                    else rt_log("routes: %s drives '%s' on saved vehicle route %d (%d point(s), joined %.0f m away) towards flag %c", b->name, vi.name, rid, rn, jd, 'A' + f); }
            }
            else if(deferred) b->pathPending = 1;
            n = (joinOK || deferred) ? -1 : 0;
        }
        if (n == 0) n = navg_ready() ? navg_path_vehicle(veh_tracked(vi.name), (int)(b - g_bots), b->pathFrom, goal, out, MAX_PATH_PTS, &deferred) : 0;
        if(n>0&&vi.kind==VK_GROUND&&rn_restricted()){
            if(!rn_leg(b->team,vi.pos,b->pathFrom))n=0;
            else n=rn_prefix(b->team,b->pathFrom,out,n);
        }
        if (n == -1) {}
        else if (n > 0) {
            if (!b->chaseTarget) vroute_store(b->pathFrom, f, out, n, navg_vehicle_partial(), navg_vehicle_gap(), now);   /* 1.6.10: for the next trip */
            /* the planner's points start at the first waypoint (up to 80 m away): the route line starts where the request did */
            int pre = n < MAX_PATH_PTS && dist2d(b->pathFrom, out) > 2.0f;
            if (pre) memcpy(b->path, b->pathFrom, 12);
            memcpy(b->path + pre * 3, out, (size_t)n * 12); n += pre; b->pathLen = n; b->pathIdx = n > 1 ? 1 : 0; b->pathPending = 0; b->pastEnd = 0; b->routeLeft = 1e9f;
            b->pathPartial = navg_vehicle_partial(); b->pathGap = navg_vehicle_gap(); b->noRouteSince = 0;
#ifdef PHX_HARNESS
            if (getenv("PATHDBG")) { char t[600]; int u = 0; for (int i = 0; i < n && u < 560; i++) u += snprintf(t + u, sizeof t - (size_t)u, " (%.0f,%.0f)", b->path[i * 3], b->path[i * 3 + 2]);
                rt_log("PATHDBG %s from (%.0f,%.0f) at (%.0f,%.0f): %d pts%s", b->name, b->pathFrom[0], b->pathFrom[2], vi.pos[0], vi.pos[2], n, t); }
#endif
            if (b->pathGap > 25 && now > b->pathFailLogAt) { b->pathFailLogAt = now + 30;
                rt_log("vehicles: flag %c is off the drive map - %s's '%s' route ends %.0f m short of it, the crew walks from there", 'A' + f, b->name, vi.name, b->pathGap); }
        }
        else if (deferred) { b->pathPending = 1; if (dist2d(b->pathGoal, goal) > 5) b->pathLen = 0; }   /* planner busy: keep the old route to the same flag, else wait */
        else {
            /* 1.6.6: no route is no route - 1.6.5 drove in a straight line at the flag instead (170 times in one round:
               into stairwells, dividers, alleys) */
            b->pathLen = 0; b->pathPending = 0; if (!b->noRouteSince) b->noRouteSince = now;
            if (navg_ready() && now > b->pathFailLogAt) { b->pathFailLogAt = now + 30; rt_log("vehicles: no drivable route for %s's '%s' from (%.0f, %.0f) to flag %c - %s", b->name, vi.name, vi.pos[0], vi.pos[2], 'A' + f, navg_last_error()); }
        }
        memcpy(b->pathGoal, goal, 12);
        if (!b->pathPending) b->pathAt = n > 0 || n == -1 ? now : now - 11;   /* no route: try again in 4 s */
    }
    /* 1.6.6: never drive blind - wait for the planner (25 s at most), and get out when there is no route at all */
    if (!b->pathLen) {
        if(b->chaseTarget && !b->pathPending){
            b->chaseUntil=now; b->noRouteSince=0; veh_hold(b,c); return;
        }
        if (!b->routeWaitSince) b->routeWaitSince = now;
        veh_hold(b, c); b->vehProgressAt = now;
        if (!b->pathPending && b->noRouteSince && now - b->noRouteSince > 8) { b->noRouteSince = 0; b->routeWaitSince = 0; veh_ban(veh, now, 45); vehicle_leave(b, now, "no drivable route to the flag"); return; }
        /* 1.6.10: the planner still working on it is not "no route": wait up to 60 s, and leave the vehicle unmarked */
        if (now - b->routeWaitSince > (b->pathPending ? 30 : 25)) { b->routeWaitSince = 0; if (!b->pathPending) veh_ban(veh, now, 45); vehicle_leave(b, now, b->pathPending ? "waited 30 s for the planner" : "waited 25 s for a route"); return; }
        if (!engaged) { b->yaw = yaw_from_heading(heading_to(vi.pos, goal)); b->pitch = 0; }
        return;
    }
    b->routeWaitSince = 0;
    /* An early return for calibration or spacing can skip several samples. */
    float sdt = dt > 0.005f ? dt : 1.0f / 30;
    float speed = inFor>.3 && b->groundSample && now>b->groundSample ?
        dist2d(vi.pos,b->hPrevPos)/(float)(now-b->groundSample):fabsf(b->vFwd);
    b->groundSample=now;
    if (speed > 40) speed = 40;
    float fwdSpeed = b->vFwd * c->fwdSign;   /* + = forward, the way the throttle drives */
    int tracked = veh_tracked(vi.name);
    if (dist2d(vi.pos, b->vStart) > 85) b->hqDeparture = 0;
    if (b->hqDeparture || (vi.kind==VK_GROUND && b->pathLen>=2 && !b->bypassN &&
        now>=b->reverseUntil && now>=b->escUntil)) {
        veh_traffic(b, &vi, vehHeading, fwdSpeed, now);
        if (gate_wait(b, &vi, now) || (b->hqDeparture && b->hqHold)) {
            veh_hold(b, c);
            b->stuckTime = 0; b->pvPrevThr = 0;
            b->reverseUntil = b->escUntil = b->backRoundUntil = 0;
            b->vehProgressAt = now;
            memcpy(b->hPrevPos, vi.pos, 12);
            return;
        }
    }
    if(now<b->passBackUntil){
        float rear[3]={vi.pos[0]-sinf(vehHeading)*7,vi.pos[1],vi.pos[2]-cosf(vehHeading)*7};
        if(!b->gateWait && !b->hqHold && now>=b->gateLease && b->trafEnt==b->passBackEntity &&
           b->trafSpeed<1.5f && b->trafGap<6 && dist2d(vi.pos,b->passStart)<6 &&
           rn_leg(b->team,vi.pos,rear) && can_reverse(b,&vi,vehHeading,now)){
            b->levels[c->steerAction]=0;b->levels[BC2_EiaThrottle]=fwdSpeed > -3 ? -.55f : 0;
            b->vehProgressAt=now;b->stuckTime=0;memcpy(b->hPrevPos,vi.pos,12);return;
        }
        b->passBackUntil=0;b->trafAt=0;
    }
    if(b->bypassN && veh_armoured(vi.name) && !pass_clear(b,&vi,now,vehHeading,fwdSpeed)){
        veh_hold(b,c);b->vehProgressAt=now;b->stuckTime=0;memcpy(b->hPrevPos,vi.pos,12);return;
    }
    if(vi.kind==VK_GROUND && now>=b->escUntil && now>=b->reverseUntil && fwdSpeed>=-0.3f){
        float hw,hl;veh_size(vi.name,&hw,&hl);
        if(friendly_crossing(b,&vi,vehHeading,fmaxf(2.5f,fwdSpeed),hw,hl,0)){
            veh_hold(b,c);
            b->vehProgressAt=now;b->pvPrevThr=0;b->stuckTime=0;b->thrOnSince=0;
            memcpy(b->hPrevPos,vi.pos,12);
            return;
        }
    }
    if (b->pvPrevThr > 0.4f) { if (!b->thrOnSince) b->thrOnSince = now; } else b->thrOnSince = 0;
    if (c->presetGround == 1 && inFor > 1 && speed > 2.5f && now > b->reverseUntil + 2.5 && now > b->wiggleUntil + 1.5 && now > b->escUntil + 1.0) {
        /* check the preset: speeding up backwards with the throttle held for a while means +z is the rear; turning the
           wrong way means the steering is the other way round. (1.4 flipped on a vehicle still rolling back after a
           reverse and flipped back a second later - Gaz-69 and M151 drove back and forth while it did) */
        if (b->thrOnSince && now - b->thrOnSince > 1.5) {
            if (fwdSpeed < -2.0f && b->vFwd * c->fwdSign < b->vFwdPrev * c->fwdSign - 0.01f) { if (++c->pvBack > 30) { c->fwdSign = -c->fwdSign; c->pvBack = 0; rt_log("vehicles: '%s' drives the other way round - fixed", vi.name); } }
            else if (fwdSpeed > 1.0f && c->pvBack > 0) c->pvBack -= 2;
        }
        float turned = wrap_pi(vehHeading - b->pvPrevHeading);
        if (fabsf(b->pvPrevErr) > 0.35f && fabsf(turned) > 0.002f) c->pvScore += (turned > 0) == (b->pvPrevErr > 0) ? 1 : -1;
        if (c->pvScore <= -25) { c->steerSign = -c->steerSign; c->pvScore = 0; rt_log("vehicles: '%s' steers the other way round - fixed", vi.name); }
        if (c->pvScore >= 40) { c->presetGround = 2; rt_log("vehicles: '%s' drives as expected", vi.name); }
    }
    memcpy(b->hPrevPos, vi.pos, 12);
    /* 1.6.6: follow the route LINE (pure pursuit). 1.6.5 aimed at the first waypoint 8-22 m away, so in a bend it aimed
       at the next corner and cut across the inside - the building, the wall, the alley mouth. Now: the point on the
       route a speed-dependent distance ahead of where the vehicle is along it, never past a sharp corner (it aims just
       beyond the corner instead), and only where the straight line to it stays on the drive map. */
    float target[3]; memcpy(target, goal, 12);
    float bend = 0, offRoute = 0, tankRise = 0;
    if (b->pathLen >= 2) {
        int k0 = b->pathIdx < 1 ? 1 : b->pathIdx, kBest = k0; float best = 1e30f, proj[3]; memcpy(proj, &b->path[(k0 - 1) * 3], 12);
        for (int k = k0 > 1 ? k0 - 1 : 1; k < b->pathLen && k <= k0 + 6; k++) {
            const float *p0 = &b->path[(k - 1) * 3], *p1 = &b->path[k * 3];
            float sx = p1[0] - p0[0], sz = p1[2] - p0[2], L2 = sx * sx + sz * sz;
            float t = L2 > 1e-4f ? ((vi.pos[0] - p0[0]) * sx + (vi.pos[2] - p0[2]) * sz) / L2 : 1; t = fmaxf(0, fminf(1, t));
            float q[3] = {p0[0] + sx * t, p0[1] + (p1[1] - p0[1]) * t, p0[2] + sz * t}, d = dist2d(q, vi.pos);
            /* Reject other decks and distant return legs of a switchback. */
            if (k>k0 && (fabsf(q[1]-vi.pos[1])>2.5f || dist2d(vi.pos,p0)>8.0f)) break;
            if (k!=k0 && fabsf(q[1]-vi.pos[1])>2.5f) continue;
            if (d < best - 0.01f || (k > kBest && d < best + 0.5f)) { best = d; kBest = k; memcpy(proj, q, 12); }
        }
        b->pathIdx = kBest; offRoute = best;
        if (tracked && offRoute < 5) tankRise = route_rise_ahead(b, proj, 18);
        /* 1.6.10: how much route is left, and whether the vehicle has rolled past its end - a tank at 10 m/s passed the
           "within 8 m of the last point" check between two looks, turned round for the point now behind it, and drove
           back and forth there ("driving like ..." on Panama Canal) */
        {
            float rem = dist2d(proj, &b->path[kBest * 3]);
            for (int k = kBest + 1; k < b->pathLen; k++) rem += dist2d(&b->path[(k - 1) * 3], &b->path[k * 3]);
            const float *pl = &b->path[(b->pathLen - 1) * 3], *pp = &b->path[(b->pathLen - 2) * 3];
            b->routeLeft = rem;
            b->pastEnd = kBest >= b->pathLen - 1 && (vi.pos[0] - pl[0]) * (pl[0] - pp[0]) + (vi.pos[2] - pl[2]) * (pl[2] - pp[2]) > 0;
        }
        /* 1.7.0: on a saved route a closer aim point (5-11 m) keeps the vehicle on the line all the time */
        float La = fmaxf(5.0f, fminf(11.0f, 4.0f + speed * 0.55f)), walked = 0, cur[3]; memcpy(cur, proj, 12);
        float prevHd = heading_to(&b->path[(kBest - 1) * 3], &b->path[kBest * 3]);
        memcpy(target, &b->path[(b->pathLen - 1) * 3], 12);
        for (int k = kBest; k < b->pathLen; k++) {
            const float *p1 = &b->path[k * 3]; float seg = dist2d(cur, p1);
            if (walked + seg >= La) { float t = seg > 1e-3f ? (La - walked) / seg : 0;
                for (int j = 0; j < 3; j++) target[j] = cur[j] + (p1[j] - cur[j]) * t;
                break; }
            walked += seg; memcpy(cur, p1, 12);
            if (k + 1 < b->pathLen) {
                float hd = heading_to(p1, &b->path[(k + 1) * 3]);
                if (fabsf(wrap_pi(hd - prevHd)) > 0.6f && walked > 3.0f) {   /* a corner within reach: just past it */
                    target[0] = p1[0] + sinf(hd) * 2.5f; target[1] = p1[1]; target[2] = p1[2] + cosf(hd) * 2.5f; break; }
                prevHd = hd;
            }
        }
        /* 1.7.9: a fork or corner coming up (within 5 m + 0.6 s of travel): aim 5 m down the road it turns onto, so the
           vehicle starts its turn in time and takes it on an arc - 1.7.3 switched to the new road only once the corner was
           within the 5-11 m look-ahead, late at speed, and ran wide at the forks (ThugBot 0.4.7 / FloodBots) */
        {
            float turnIn = fminf(16.0f, 5.0f + speed * 0.6f), wk = dist2d(proj, &b->path[kBest * 3]);
            for (int k = kBest; k + 1 < b->pathLen && wk <= turnIn; k++) {
                if (k > kBest) wk += dist2d(&b->path[(k - 1) * 3], &b->path[k * 3]);
                if (wk > turnIn) break;
                const float *v = &b->path[k * 3];
                float hin = heading_to(k > 0 ? &b->path[(k - 1) * 3] : proj, v), hout = heading_to(v, &b->path[(k + 1) * 3]);
                if (dist2d(v, &b->path[(k + 1) * 3]) < 1.0f) continue;
                if (fabsf(wrap_pi(hout - hin)) > 0.6f && wk > 1.0f) {
                    float leg = fminf(5.0f, dist2d(v, &b->path[(k + 1) * 3]));
                    target[0] = v[0] + sinf(hout) * leg; target[1] = v[1]; target[2] = v[2] + cosf(hout) * leg;
                    break;
                }
            }
        }
        for (int tries = 0; tries < 3 && !navg_drive_line_ok(proj, target); tries++)
            for (int j = 0; j < 3; j++) target[j] = proj[j] + (target[j] - proj[j]) * 0.5f;
        /* 1.6.10: the whole body must clear the way to the aim point, not just its centre line. Aiming just past a corner
           (or at a point the drive map allows) sent the vehicle diagonally across the bend: its centre passed, its front
           corner caught the building and it stayed there. Every 0.2 s two rays from the front corners of the hull to the
           aim point, offset by half the vehicle's width; blocked, the aim point is pulled back along the route (towards
           the vehicle's own spot on it) until the body clears - the vehicle keeps to its line round the corner. */
        if (now >= b->ppAt) {
            b->ppAt = now + 0.2; b->ppScale = 1.0f;
            int quad = name_has(vi.name, "QUAD") || name_has(vi.name, "ATV");
            float hw = quad ? 0.8f : tracked ? 2.0f : 1.4f, fb = quad ? 0.9f : tracked ? 3.0f : 2.2f;
            float rx = cosf(vehHeading), rz = -sinf(vehHeading), fx = sinf(vehHeading), fz = cosf(vehHeading);
            for (int tries = 0; tries < 4; tries++, b->ppScale *= 0.5f) {
                float t[3]; for (int j = 0; j < 3; j++) t[j] = proj[j] + (target[j] - proj[j]) * b->ppScale;
                if (dist2d(vi.pos, t) < fb + 2.0f) break;   /* close in: nothing left to cut */
                int blocked = 0;
                for (int sd = -1; sd <= 1 && !blocked; sd += 2) {
                    float a[3] = {vi.pos[0] + fx * fb + rx * hw * sd, vi.pos[1] + 0.9f, vi.pos[2] + fz * fb + rz * hw * sd};
                    float e[3] = {t[0] + rx * hw * sd, t[1] + 0.9f, t[2] + rz * hw * sd}, h[3], n[3];
                    if (eng_ray(a, e, h, n) && n[1] < 0.6f) blocked = 1;
                }
                if (!blocked) break;
            }
        }
        if (b->ppScale < 0.99f) for (int j = 0; j < 3; j++) target[j] = proj[j] + (target[j] - proj[j]) * b->ppScale;
        if (offRoute > 2.0f) {   /* off the line (an escape, a push, a turn onto a target): back onto it - 1.7.0: from 2 m on a saved route, 3 m otherwise (was 5 m) */
            float hd = heading_to(&b->path[(kBest - 1) * 3], &b->path[kBest * 3]), ahead = fmaxf(2.5f, fminf(La * 0.5f, 6.0f - offRoute * 0.4f));
            target[0] = proj[0] + sinf(hd) * ahead; target[1] = proj[1]; target[2] = proj[2] + cosf(hd) * ahead;
        }
        /* 1.7.9: going round a stopped vehicle: the way round first, then straight back onto the route */
        if (b->bypassN) {
            if(now>b->bypassUntil){
                b->bypassN=0;b->trafAt=0;
            }
            else {
                while(b->bypassI<b->bypassN){
                    float d=dist2d(vi.pos,b->bypass[b->bypassI]);
                    if(veh_armoured(vi.name) && d<b->passBest-1){
                        b->passBest=d;b->bypassUntil=fmin(b->passDeadline,fmax(b->bypassUntil,now+10));
                    }
                    if(d>=pass_radius(veh_armoured(vi.name),b->bypassI==b->bypassN-1))break;
                    b->bypassI++;b->passProbe=0;b->passBest=1e6f;
                }
                if (b->bypassI >= b->bypassN) {
                    if(veh_armoured(vi.name))rt_log("tank merged: %08x past %08x",vi.entity,b->trafEnt);
                    b->trafAt=0;b->trafEnt=0;b->bypassN = 0; static int bd; if (bd++ < 40 || g_cfg.verbose) rt_log("vehicles: %s is past it and back on its route", b->name); }
                else { memcpy(target, b->bypass[b->bypassI], 12); offRoute = 0; }
            }
        }
        if (!b->bypassN && now < b->laneUntil) {   /* oncoming: keep right of the line */
            float hd = heading_to(vi.pos, target), rx = cosf(hd), rz = -sinf(hd);
            target[0] += rx * 2.5f; target[2] += rz * 2.5f;
        }
        if (!b->pathStrict && offRoute > 25.0f && now - b->pathAt > 3) { b->pathAt = 0; memcpy(b->pathFrom, vi.pos, 12); }   /* far off: a new route from here (a saved route is never dropped) */
        if (b->pathPartial && kBest >= b->pathLen - 1 && (dist2d(vi.pos, &b->path[(b->pathLen - 1) * 3]) < 12 || b->pastEnd) && now - b->pathAt > 2) { b->pathAt = 0; memcpy(b->pathFrom, vi.pos, 12); }
        else if (b->pastEnd && now - b->pathAt > 2) { b->pathAt = 0; memcpy(b->pathFrom, vi.pos, 12); }   /* 1.6.10: rolled past the end: plan on from here, never back */
        /* past the end: stop there and wait for the next route (the first 1.6.10 build drove straight on meanwhile - with a
           route that ended short, 35 m off into nowhere); none in 12 s, the crew walks from here */
        /* 1.6.10: never stop - keep driving towards the flag (10 m at a time, kept on the drive map) while the next route
           is planned. Stopping and getting out after 12 s left vehicles abandoned all over the map. */
        if (b->pastEnd) {
            b->pathLen=0; b->pathAt=0; b->pathStrict=0; memcpy(b->pathFrom,vi.pos,12);
            veh_hold(b,c); return;
        }
        if(vi.kind==VK_GROUND&&rn_restricted()&&!rn_leg(b->team,vi.pos,target)){
            b->bypassN=0;b->laneUntil=0;
            if(!rn_leg(b->team,vi.pos,&b->path[3*kBest])){
                b->pathLen=b->pathStrict=0;b->pathAt=0;veh_hold(b,c);return;
            }
            memcpy(target,&b->path[3*kBest],12);
        }
        /* how sharp the route gets 8-35 m ahead (for braking) */
        float along = 0, h0 = heading_to(vi.pos, target); const float *pv = proj;
        for (int k = kBest; k < b->pathLen && along < 35; k++) {
            along += dist2d(pv, &b->path[k * 3]); pv = &b->path[k * 3];
            if (along > 8 && k + 1 < b->pathLen && dist2d(pv, &b->path[(k + 1) * 3]) > 1) { float t = fabsf(wrap_pi(heading_to(pv, &b->path[(k + 1) * 3]) - h0)); if (t > bend) bend = t; }
        }
        /* 1.7.3: a corner speed for every corner in the next 60 m. The way into a corner (the last 8 m of route before it)
           against the way out (the first 8 m after it) gives how sharp it is - a 90 degree fork drawn as two or three
           points still reads as 90 degrees - and that gives the speed to take it at (90 degrees: 5 m/s, a tank 4); the
           speed allowed now is what can still be braked down to that by the corner. 1.7.2 only lifted off above 9 m/s:
           a jeep reached a T junction at 15 m/s and slid straight on into the wall across it. */
        b->cornerV = 99;
        {
            float dk = dist2d(vi.pos, &b->path[kBest * 3]);
            for (int k = kBest; k + 1 < b->pathLen && dk < 60; k++) {
                if (k > kBest) dk += dist2d(&b->path[(k - 1) * 3], &b->path[k * 3]);
                const float *v = &b->path[k * 3], *pin = v, *pout = v; float back = 0, fwd = 0;
                /* 1.8.1: over 12 m either side (was 8): a hand-drawn line wiggles every few metres, and every wiggle read as
                   a 20-30 degree corner capped the speed at 12-15 m/s all the way; and 7 m/s at a right angle (was 5) */
                for (int j = k; j > 0 && back < 12; j--) { back += dist2d(&b->path[(j - 1) * 3], &b->path[j * 3]); pin = &b->path[(j - 1) * 3]; }
                for (int j = k; j + 1 < b->pathLen && fwd < 12; j++) { fwd += dist2d(&b->path[j * 3], &b->path[(j + 1) * 3]); pout = &b->path[(j + 1) * 3]; }
                if (back < 3 || fwd < 3) continue;
                float th = fabsf(wrap_pi(heading_to(v, pout) - heading_to(pin, v)));
                if (th < 0.5f) continue;
                float vc = 18.0f - 11.0f * (th - 0.5f) / 1.07f; if (vc < 7.0f) vc = 7.0f; if (tracked) vc -= 1.0f;
                float downhill = fmaxf(0, fmaxf((pin[1]-v[1])/back,(v[1]-pout[1])/fwd));
                float allow = bend_speed_limit(vc,downhill,dk);
                if (allow < b->cornerV) b->cornerV = allow;
            }
        }
    } else if (b->pathLen == 1) memcpy(target, b->path, 12);
    float want = heading_to(vi.pos, target);
    /* 1.8.0: dips and climbs on a saved route - "gun it". Panama Canal has a stretch where the road goes down into a
       channel and straight up the other side like a half-pipe: the hazard check read the bottom and the top of it as
       steps, the wall feelers read the far slope as a wall, and the drivers lifted off, braked or stopped for a new
       route half-way down. On the route you drew (under 4 m off it), where it drops or climbs 2.5 m within the next 40 m
       or the vehicle itself is pitched 9 degrees or more: full throttle and boost, no hazard stops, no braking for the
       slope ahead. */
    if (now >= b->gunItAt) {
        b->gunItAt = now + 0.25;
        if (b->pathStrict && offRoute < 4 && b->pathLen >= 2 && !b->pastEnd) {
            /* (heights along the route itself, from the route point behind the vehicle - a route's heights can sit a metre off
               the vehicle's origin) */
            int k0 = b->pathIdx > 0 ? b->pathIdx : 1; float ref = b->path[(k0 - 1) * 3 + 1], lo = ref, hi = ref, along = 0; const float *pv = vi.pos;
            for (int k = k0; k < b->pathLen && along < 40; k++) { along += dist2d(pv, &b->path[k * 3]); pv = &b->path[k * 3]; lo = fminf(lo, pv[1]); hi = fmaxf(hi, pv[1]); }
            if (hi - ref > 2.5f || ref - lo > 2.5f || (fabsf(vi.fwd[1]) > 0.2f && hi - lo > 1.5f)) {   /* (1.8.2: pitch only with 1.5 m of height change - live it fired on gentle slopes, "0.0 m down, 0.0 m up") */
                if (now > b->gunItUntil && now > b->gunLogAt) { b->gunLogAt = now + 30; static int gl; if (gl++ < 30 || g_cfg.verbose) rt_log("vehicles: %s guns '%s' through the dip / climb on its route (%.1f m down, %.1f m up in 40 m)", b->name, vi.name, ref - lo, hi - ref); }
                b->gunItUntil = now + 2.0;
            }
        }
    }
    int gunIt = now < b->gunItUntil && !(b->cornerV < 50 && fwdSpeed >= b->cornerV - 1);
    /* 1.8.1: on a route you drew, under 3 m off it, trust the route (ThugBot 0.4.8): the wall feelers and the hazard
       check no longer brake, hold or re-plan for what their rays think is there - live, drivers on drawn roads braked
       for fences, kerbs, lamp posts and the road's own banks and crawled. Vehicles in the way are still the traffic
       check's job, and the stuck escape still backs out of anything real. */
    int trustRoute = b->pathStrict && offRoute < 3.0f && !b->pastEnd && !b->bypassN;
    /* obstacle avoidance (1.2): three feelers from the front bumper - straight and 26 degrees either side - at 1.2 m;
       an obstacle on the line steers the vehicle to the freer side and slows it down before it hits anything */
    float clearL = 0, clearR = 0;
    if (now >= b->avoidAt) {
        b->avoidAt = now + 0.15;
        float L = fmaxf(7.0f, fminf(20.0f, speed * 1.2f + 6.0f)), clear[3];
        /* 1.6.10: from the vehicle's own bumper - 3 m ahead of the centre suits a tank, but a quad is 2 m long: with a wall
           1-2 m ahead the feeler started beyond it, read "clear" and the quad drove on into the wall at full throttle */
        float bump = name_has(vi.name, "QUAD") || name_has(vi.name, "ATV") ? 1.2f : tracked ? 3.0f : 2.4f;
        for (int k = 0; k < 3; k++) {
            float hh = vehHeading + (k - 1) * 0.45f;
            float a[3] = {vi.pos[0] + sinf(vehHeading) * bump, vi.pos[1] + 1.0f, vi.pos[2] + cosf(vehHeading) * bump}, e[3] = {a[0] + sinf(hh) * L, a[1], a[2] + cosf(hh) * L}, h[3], n[3];
            clear[k] = L;
            if (eng_ray(a, e, h, n) && n[1] < 0.6f) clear[k] = dist2d(a, h);   /* walls, rocks, vehicles - not the slope of a hill */
        }
        /* 1.6.10: a feeler that hit nothing is clear, not "clear for L metres". At low speed L is 7-8 m, under the 8 m
           "something close in front" limit, so a slow vehicle always believed it was blocked, kept the throttle at 0.4 and
           never got faster (Panama Canal: half of all driving samples under 1 m/s, "clear 7.0" in most of them) */
        /* 1.6.10: and the vehicle's own width - two rays straight ahead from the corners of the bumper. The three fanned
           feelers start at the middle of the bumper, so a tree trunk in front of one side of the hull was between them:
           a tank drove straight into a tree it had all the room to miss and stopped there. */
        float hwF = name_has(vi.name, "QUAD") || name_has(vi.name, "ATV") ? 0.8f : tracked ? 1.9f : 1.3f, side2[2] = {L, L};
        for (int sd = 0; sd < 2; sd++) {
            float s = sd ? 1.0f : -1.0f, rx = cosf(vehHeading) * s, rz = -sinf(vehHeading) * s;   /* sd 1: the +heading side (as k=2) */
            float a[3] = {vi.pos[0] + sinf(vehHeading) * bump + rx * hwF, vi.pos[1] + 1.0f, vi.pos[2] + cosf(vehHeading) * bump + rz * hwF};
            float e[3] = {a[0] + sinf(vehHeading) * L, a[1], a[2] + cosf(vehHeading) * L}, h[3], n[3];
            if (eng_ray(a, e, h, n) && n[1] < 0.6f) side2[sd] = dist2d(a, h);
        }
        float cMin = fminf(clear[1], fminf(side2[0], side2[1]));
        b->frontClear = cMin < L ? cMin : 99.0f; clearL = clear[0]; clearR = clear[2];
        float bias = 0;
        if (side2[0] < L || side2[1] < L) {   /* something in front of one side of the hull: steer the other way */
            float side = side2[0] < side2[1] ? 1.0f : -1.0f;
            bias = side * (0.35f + 0.5f * (1.0f - cMin / L));
        } else if (clear[1] < L) {
            float side = clear[0] > clear[2] ? -1.0f : 1.0f;   /* k=0 is towards -heading */
            bias = side * (0.35f + 0.5f * (1.0f - clear[1] / L));
        }
        b->avoidBias = b->avoidBias * 0.5f + bias * 0.5f;
    }
    (void)clearL; (void)clearR;
    /* 1.6.6: hazards the wall feelers cannot see (wheeled vehicles; tanks roll over barrels and kerbs) */
    if (!tracked && now >= b->hazAt && now >= b->reverseUntil && fwdSpeed > -0.5f && !gunIt && !trustRoute) {
        b->hazAt = now + 0.25;
        int quad = name_has(vi.name, "QUAD") || name_has(vi.name, "ATV");
        float bumper = quad ? 1.6f : 3.2f, stepMax = quad ? 0.3f : 0.38f, range = fmaxf(5.0f, fminf(10.0f, speed * 0.9f + 4.0f));
        int kind = 0; float where[3] = {0, 0, 0}, hz = veh_hazard(&vi, vehHeading, bumper, stepMax, range, &kind, where);
        if (kind == 1 && veh_other_near(where, vi.entity, 2.5f)) kind = 0;   /* 1.7.9: that "low obstacle" is a vehicle - traffic, gone round or waited for, not cut from the map */
        if (kind) {
            b->frontClear = fminf(b->frontClear, hz);
            /* on the route itself and close: cut the spot from the drive map and plan round it before the bumper is there */
            if (hz < 7.0f && fabsf(wrap_pi(heading_to(vi.pos, target) - vehHeading)) < 0.45f && now > b->hazCutAt + 4 && dist2d(where, b->hazSpot) > 2.0f) {
                int cut = navg_vehicle_block(where, 1.3f); vroute_drop_near(where);
                /* 1.6.9: follow the obstacle sideways - a row of barriers or a divider across the road is cut as a line, not
                   as one cell the next route then grazes (the harness: the same barrier hit again and again) */
                int solidSides=0;
                if (kind == 1) for (int sd = -1; sd <= 1; sd += 2) for (int k = 1; k <= 4; k++) {
                    float px = where[0] + cosf(vehHeading) * sd * 2.5f * k, pz = where[2] - sinf(vehHeading) * sd * 2.5f * k;
                    float a2[3] = {px - sinf(vehHeading) * 1.5f, vi.pos[1] + 0.5f, pz - cosf(vehHeading) * 1.5f}, b2[3] = {px + sinf(vehHeading) * 1.5f, vi.pos[1] + 0.5f, pz + cosf(vehHeading) * 1.5f}, h2[3], n2[3];   /* bumper height above the vehicle's ground */
                    if (!eng_ray(a2, b2, h2, n2) || n2[1] > 0.7f) break;   /* the obstacle ends here */
                    if(k==1)solidSides++;
                    float sp[3] = {px, where[1], pz}; cut += navg_vehicle_block(sp, 1.3f);
                }
                b->hazCutAt = now; memcpy(b->hazSpot, where, 12);
                if (cut) {
                    if (solidSides==2 && !veh_other_near(where,vi.entity,7) && dist2d(where,b->vStart)>35)
                        learn_vehicle_stuck(where);
                    static const char *kname[] = {"?", "a low obstacle", "a step", "a drop"};
                    static int hl; if (hl++ < 40 || g_cfg.verbose) rt_log("vehicles: %s sees %s %.1f m ahead of '%s' at (%.0f, %.0f) - %d drive cell(s) cut, new route", b->name, kname[kind], hz, vi.name, where[0], where[2], cut);
                    float onLine = 99; for (int k = b->pathIdx > 0 ? b->pathIdx : 1; k < b->pathLen && k < b->pathIdx + 8; k++) { const float *p0 = &b->path[(k - 1) * 3], *p1 = &b->path[k * 3];
                        float sx = p1[0] - p0[0], sz = p1[2] - p0[2], L2 = sx * sx + sz * sz, t = L2 > 1e-4f ? ((where[0] - p0[0]) * sx + (where[2] - p0[2]) * sz) / L2 : 0; t = fmaxf(0, fminf(1, t));
                        onLine = fminf(onLine, hypotf(where[0] - p0[0] - sx * t, where[2] - p0[2] - sz * t)); }
                    if (b->pathStrict && kind == 1 && dist2d(where, b->vStart) > 35 && onLine < 2.5f) rn_vehicle_block(where, 8, now);   /* (1.7.9: only something across the road itself, not a wall beside it) */   /* 1.7.7: a barrier across the road - the road is closed here for everyone (1.7.9: not in the HQ it started from - live, a quad closed the HQ's road out for 4 minutes) */
                    if (b->pathStrict) { b->pathStrict = 0; rt_log("routes: %s's saved route is blocked there - it goes round and back onto the route", b->name); }   /* 1.7.0 */
                    b->pathAt = 0; memcpy(b->pathFrom, vi.pos, 12);
                    /* 1.6.9: and stop on the spot - 1.6.8 drove on along the old route while the new one was planned, into the
                       very barrier it had just seen (the harness: "sees a low obstacle 6.8 m ahead", "stuck" 8 s later) */
                    b->pathLen = 0; b->pathPending = 0; veh_hold(b, c); return;
                }
            }
        }
    }
    /* escaping from a dead end (1.5): turn to the freest heading and drive out along it before taking the route again */
    int escaping = now < b->escUntil;
    if (escaping) want = b->escHeading;
    else if (fabsf(wrap_pi(want - vehHeading)) < 1.2f) want += b->avoidBias;
    /* Intercept only on the current straight stretch. Steering is bounded
       and the normal collision, convoy and braking checks still apply. */
    int intercept=0;
    if(tracked && !b->bypassN && engaged && !b->tTgtVeh && b->tTgtRef && !escaping && !b->armourContact &&
       !b->gateWait && !b->hqHold && !b->hqDeparture && now>=b->reverseUntil &&
       b->pathLen>=2 && !b->pastEnd && offRoute<2 && bend<0.4f && b->routeLeft>14 &&
       fabsf(b->avoidBias)<0.05f && fabsf(wrap_pi(want-vehHeading))<0.32f){
        float d=dist2d(vi.pos,b->tTarget);
        float h=heading_to(vi.pos,b->tTarget),delta=wrap_pi(h-want);
        if(d>2 && d<16 && b->frontClear>d && fabsf(delta)<0.34f && fabsf(sinf(delta)*d)<2.7f &&
           fabsf(b->tTarget[1]-1.2f-vi.pos[1])<1.8f){
            float eye[3]={vi.pos[0],vi.pos[1]+1.5f,vi.pos[2]};
            int safe=veh_los(eye,b->tTarget,0.5f);
            for(int j=0;safe && j<g_world.obs.count;j++){
                const BC2ObservedPlayer *a=&g_world.obs.players[j];
                if((int)a->team!=b->team || !a->transformValid || !a->soldierValid || a->entry ||
                   a->pointer==b->player || a->health<=0) continue;
                float x=a->position[0]-vi.pos[0],z=a->position[2]-vi.pos[2];
                float along=x*sinf(h)+z*cosf(h);
                if(along>0 && along<d+6 && fabsf(x*cosf(h)-z*sinf(h))<3.8f) safe=0;
            }
            if(safe){want+=fmaxf(-0.19f,fminf(0.19f,delta));intercept=1;}
        }
    }
    float err = wrap_pi(want - vehHeading);
    b->pvPrevHeading = vehHeading; b->pvPrevErr = err;
    float steerCmd = fmaxf(-1, fminf(1, err * 1.8f)) * c->steerSign;
    float thr = fabsf(err) < 0.6f ? 1.0f : fabsf(err) < 1.2f ? 0.75f : 0.5f;   /* (1.8.1: 0.6 / 0.75 / 0.5, was 0.5 / 0.65 / 0.45) */
    if (tracked && fabsf(err) > 0.75f && speed < 6) {
        /* Some tracks steer only while rolling. Ease forward through a failed
           pivot when the bumper is clear; traffic limits still apply below. */
        thr = advancing && b->frontClear > 8 && offRoute < 5 ? 0.32f : 0; steerCmd = (err > 0 ? 1.0f : -1.0f) * c->steerSign; }   /* tanks turn on the spot */
    if (b->pathLen >= 2 && !b->pastEnd && !escaping && b->cornerV < 50) {   /* 1.7.3: down to the corner speed in time */
        if (fwdSpeed > b->cornerV + 3.0f) thr = -0.6f;          /* brake (throttle against the motion) */
        else if (fwdSpeed > b->cornerV + 1.0f) thr = fminf(thr, 0.0f); /* coast (1.8.1: from 1 m/s over, braking from 3) */
        else if (fwdSpeed > b->cornerV - 1.0f) thr = fminf(thr, 0.7f);
    }
    if (bend > 1.0f && speed > 9) thr = fminf(thr, 0.0f);          /* hairpin ahead: lift off */
    else if (bend > 0.6f && speed > 12) thr = fminf(thr, 0.45f);
    if (fabsf(err) > 0.9f && fwdSpeed > 10) thr = -0.5f;                 /* too fast for the turn: brake (throttle against the motion) */
    if (!escaping && !gunIt && !(trustRoute && b->frontClear > 2.0f) && b->frontClear < 8) { if (fwdSpeed > 5) thr = -0.6f; else thr = fminf(thr, 0.4f); }   /* something close in front: slow, steer round it */
    if (distFlag < 50) thr = fminf(thr, 0.75f);   /* 1.6.10: 50 m / 0.75 (was 80 m / 0.6: half throttle is a crawl in BC2) */
    /* 1.6.10: run out of route gently - slower in the last 30 m, braking from speed in the last 15 m (the flag zone or
       the end of a route that stops short of it), instead of arriving at 10 m/s and overshooting */
    if (b->pathLen >= 2 && !b->pastEnd && !escaping && !b->pathPartial && b->pathGap < 25) {   /* only a route that really ends at the flag */
        if (b->routeLeft < 30) thr = fminf(thr, b->routeLeft < 12 ? 0.5f : 0.75f);
        if (b->routeLeft < 15 && fwdSpeed > 9) thr = -0.5f;
    }
    if (offRoute > 3.0f) thr = fminf(thr, offRoute > 6.0f ? 0.55f : 0.75f);   /* back onto the route steadily (1.7.0: from 3 m, was 5 m) */
    if (!escaping) {   /* 1.7.9: the vehicle in front on the route: follow, wait or go round it */
        veh_traffic(b, &vi, vehHeading, fwdSpeed, now);
        if (b->trafThr < 1.0f) thr = fminf(thr, b->trafThr);
        if (b->bypassN) thr = fminf(thr, tracked && speed>7 ? 0 : 0.7f);
    }
    if (engaged && !intercept && !advancing && !gunIt) thr = fminf(thr, 0.75f);   /* fighting: ease off so the gun settles (1.6.10: 0.75, was 0.55) */
    if (gunIt && !b->bypassN && !escaping && now >= b->reverseUntil && b->trafThr >= 1.0f && !(b->cornerV < 50 && fwdSpeed > b->cornerV + 4) && fabsf(err) < 0.9f) thr = 1.0f;   /* 1.8.0: through the dip at full throttle */
    if (escaping && now > b->escDriveUntil && fabsf(err) < 0.35f) b->escDriveUntil = now + 2.5;   /* lined up: drive out */
    /* 1.6.10: a wheeled vehicle not yet facing the way out turns by reversing (the wheel the other way swings the nose
       round) - 1.6.9 turned it with the throttle on, which against a wall only pushes the nose into it */
    int escTurnBack = 0;
    if (escaping && fabsf(err) >= 0.35f && now > b->escDriveUntil) { if (tracked) thr = 0; else { thr = -0.6f; escTurnBack = 1; } }
    /* nose at a wall, facing wrong: back round. 1.7.9: only with the nose really at it (2.5 m) - 1.7.8 also backed up with
       4 m in front whenever the route lay to the side, so a vehicle parked in the HQ with another one in front of it backed
       out first instead of turning forwards onto the road */
    if (!tracked && !escaping && b->frontClear < 2.5f && fabsf(err) > 0.6f && now >= b->backRoundUntil) b->backRoundUntil = now + 1.5;
    /* (and once backing round, keep at it for 1.5 s or until facing the way - 1.7.8 flipped between forward and back
       every few frames with the wall 2.2 - 2.8 m off, and stood there for seconds) */
    if (!tracked && !escaping && now < b->backRoundUntil) { if (fabsf(err) < 0.45f || b->frontClear > 5.0f) b->backRoundUntil = 0; else { thr = -0.6f; escTurnBack = 1; } }
    if (escaping && now < b->escDriveUntil) { thr = 0.8f; b->escUntil = fmax(b->escUntil, b->escDriveUntil); }
    /* stuck: pushing without moving for 3 s. 1.4 backed up 0.6 s and drove at the same wall again, every 2.5 s - "forward
       back forward back" for half a minute. Now: find the freest heading (rays round the front half); a tank pivots onto
       it, anything else backs up for a second turning its nose that way, then drives out along it for 2.5 s. Twice at the
       same spot: the spot is cut from the drive map and the route planned again; five times: get out. */
    /* breadcrumbs every 4 m: the way back out (1.6.5) */
    if (b->vTrailVeh != vi.entity) { b->vTrailVeh = vi.entity; b->vTrailN = 0; }
    if (!b->vTrailN || dist2d(vi.pos, b->vTrail[b->vTrailN - 1]) > 4) {
        if (b->vTrailN == 8) { memmove(b->vTrail, b->vTrail + 1, sizeof b->vTrail[0] * 7); b->vTrailN = 7; }
        memcpy(b->vTrail[b->vTrailN++], vi.pos, 12);
    }
    /* Measure actual displacement independently of M-COM changes and route retries.
       A tracked vehicle pivoting against a wall may never request forward throttle. */
    int pinned=0;
    if (tracked && vi.kind==VK_GROUND) {
        if (!b->pinCheck || dist2d(vi.pos,b->pinAnchor)>3.5f) {
            memcpy(b->pinAnchor,vi.pos,12); b->pinSeconds=0; b->pinAttempts=b->straightTried=0; b->straightUntil=0;
        } else if (!b->gateWait && !b->hqHold && !b->trafEnt && !b->reliefUntil &&
                   !b->pastEnd && (!engaged || advancing) && distFlag>22 && b->trafThr>.35f &&
                   now>=b->reverseUntil && now>=b->escUntil && now>=b->wiggleUntil) {
            double delta=now-b->pinCheck;
            if (delta>0 && delta<.25) b->pinSeconds+=(float)delta;
            if (!b->straightTried && b->pinSeconds>=1.8f && speed<1.0f) {
                b->straightTried=1;
                if (pullout_clear(b,&vi,vehHeading)) {
                    b->straightUntil=now+2.4; b->straightProbe=now+.18;
                    b->straightHd=vehHeading;
                    rt_log("armour: %s pulling straight clear before turning",vi.name);
                } else b->pinSeconds=5;
            }
            if (b->pinSeconds>=5) {
                b->pinSeconds=0;
                if (++b->pinAttempts>3) {
                    veh_ban(veh,now,45);vehicle_leave(b,now,"armour pinned after three escapes");return;
                }
                pinned=1;
                rt_log("armour: %s pinned at %.1f %.1f, heading error %.2f, throttle %.2f, escape %d",
                       vi.name,vi.pos[0],vi.pos[2],err,thr,b->pinAttempts);
            }
        }
        if (b->straightUntil) {
            int ok=now<b->straightUntil && now-b->pinCheck<.25 && !b->gateWait &&
                !b->hqHold && !b->trafEnt && !b->reliefUntil && !b->pastEnd &&
                (!engaged || advancing) && distFlag>22 && b->trafThr>.35f && now>=b->reverseUntil &&
                now>=b->escUntil && now>=b->wiggleUntil && !pinned &&
                fabsf(wrap_pi(vehHeading-b->straightHd))<.10f &&
                !friendly_crossing(b,&vi,vehHeading,3.5f,2.0f,3.8f,0);
            if (ok && now>=b->straightProbe) {
                ok=pullout_clear(b,&vi,vehHeading); b->straightProbe=now+.18;
            }
            if(ok) {
                thr=fwdSpeed<2.6f?fminf(.68f,b->trafThr):0;
                steerCmd=0; escTurnBack=0; b->stuckTime=0;
            } else b->straightUntil=0;
        }
        b->pinCheck=now;
    }
    if (now >= b->reverseUntil && now >= b->wiggleUntil) {
        if (thr > 0.3f && speed < 1.0f && !(tracked && fabsf(err) > 0.75f)) b->stuckTime += sdt; else b->stuckTime = fmaxf(0, b->stuckTime - sdt * 2);
        if (pinned || b->stuckTime > 3.0f) {
            b->stuckTime = 0;
            if (dist2d(vi.pos, b->revSpot) > 15) { b->revCount = 0; memcpy(b->revSpot, vi.pos, 12); }
            b->revCount++; b->unpinTries++;
            float best = vehHeading + PI, bestClear = -1, bestScore = -1e9f;
            /* 1.6.10: all round, and towards the route - 1.6.9 looked only across the front half and took the freest
               heading whatever the route wanted, so a quad against a wall kept choosing another heading into the wall */
            for (int k = -6; k <= 6; k++) {
                float hh = vehHeading + k * 0.5f, L = 14, r0 = 1.0f;
                float a[3] = {vi.pos[0] + sinf(hh) * r0, vi.pos[1] + 1.0f, vi.pos[2] + cosf(hh) * r0}, e[3] = {a[0] + sinf(hh) * L, a[1], a[2] + cosf(hh) * L}, h[3], n[3];
                float cl = (eng_ray(a, e, h, n) && n[1] < 0.6f) ? dist2d(a, h) : L;
                float sc = cl + 5.0f * cosf(wrap_pi(hh - want)) - (k == 0 ? 6 : 0);   /* not straight on again */
                if (cl >= 4.0f && sc > bestScore) { bestScore = sc; bestClear = cl; best = hh; }
                else if (bestScore < -1e8f && cl > bestClear) { bestClear = cl; best = hh; }
            }
            b->escHeading = wrap_pi(best); b->escUntil = now + 6.0; b->escDriveUntil = 0;
            if (pinned && can_reverse(b,&vi,vehHeading,now)) b->reverseUntil=now+1.25;
            if (!tracked && b->frontClear < 5) b->reverseUntil = now + 1.0;   /* wheels: back off first, nose swinging towards the way out */
            /* 1.6.5: boxed in (an alley, a dead end: nothing open ahead or to the sides) - back out the way we came, tail
               towards where the vehicle was 10-20 m ago, for up to 4 s, instead of pivoting against the walls */
            if (bestClear < 6 && b->vTrailN > 0) {
                int k = -1; for (int i = b->vTrailN - 1; i >= 0; i--) { float dd = dist2d(vi.pos, b->vTrail[i]); if (dd > 10) { k = i; break; } }
                if (k < 0) k = 0;
                b->escHeading = heading_to(b->vTrail[k], vi.pos); b->reverseUntil = now + 4.0; b->escUntil = now + 8.0;
                static int bo; if (bo++ < 12) rt_log("vehicles: %s boxed in with '%s' at (%.0f, %.0f) - backing out the way it came", b->name, vi.name, vi.pos[0], vi.pos[2]);
            }
            if (b->revCount == 2) {
                float ahead[3] = {vi.pos[0] + sinf(vehHeading) * 5, vi.pos[1], vi.pos[2] + cosf(vehHeading) * 5};
                int n = navg_vehicle_block(ahead, 3.5f); vroute_drop_near(ahead);
                if(!b->hqHold&&!b->trafEnt&&!engaged&&!veh_other_near(ahead,vi.entity,5))rn_stall(b->team,ahead);
                learn_vehicle_stuck(ahead);   /* 1.6.5: kept for the map, cut every round */
                if (dist2d(ahead, b->vStart) > 35) rn_vehicle_block(ahead, 8, now);   /* 1.7.7: and that stretch of road is closed for a while: drivers take another */
                rn_vehicle_jam(ahead, 3, now);   /* 1.7.9: and counts as jammed for longer */
                b->pathStrict = 0;
                rt_log("vehicles: %s stuck in '%s' at (%.0f, %.0f) - blocked %d drive cell(s) there, new route", b->name, vi.name, ahead[0], ahead[2], n);
                b->pathAt = 0; b->pathLen = 0;
            }
        }
        if (speed > 3) b->unpinTries = 0;
    }
    if (b->unpinTries >= 5) { vehicle_leave(b, now, "stuck"); return; }
    if (now < b->reverseUntil) {
        thr = -0.7f; float e2 = wrap_pi(b->escHeading - vehHeading);
        steerCmd = -fmaxf(-1, fminf(1, e2 * 2.0f)) * c->steerSign;   /* reversing: the wheel the other way swings the nose towards the way out */
    }
    if (escTurnBack && now >= b->reverseUntil) steerCmd = -fmaxf(-1, fminf(1, err * 2.0f)) * c->steerSign;   /* backing round */
    if (thr < 0 && fwdSpeed < -3.0f && now >= b->reverseUntil && !escTurnBack) thr = 0;   /* never keep reversing by accident */
    if (escTurnBack && fwdSpeed < -4.0f) thr = 0;   /* (backing round slowly) */
    if (thr < 0 && fwdSpeed < 0.5f && !can_reverse(b, &vi, vehHeading, now)) thr = 0;
    b->levels[BC2_EiaThrottle] = thr; b->levels[c->steerAction] = steerCmd; b->levels[BC2_EiaBrake] = 0;
#ifdef PHX_HARNESS
    { extern double g_hStartT, g_hStartRev; if (inFor < 12) { g_hStartT += sdt; if (thr < 0 && fwdSpeed < 0.5f) g_hStartRev += sdt; } }
#endif
    /* 1.6.10: boost (Sprint, the Shift key) going uphill - when the vehicle points up more than ~4 degrees, or the route
       climbs 1.5 m or more over the next 25 m, with the throttle on and nothing close in front */
    if (tracked) {
        float pitch = vi.fwd[1] * c->fwdSign;
        int driving = thr > 0 && !escaping && now >= b->reverseUntil && !b->pastEnd &&
                      b->frontClear > 4 && b->trafThr >= 1 && !b->bypassN &&
                      fabsf(err) < 0.75f && fwdSpeed < b->cornerV - 1 &&
                      !(bend > 0.6f && speed > 9);
        int boost = tank_climb_boost(now, &b->climbBoostUntil, pitch, tankRise, driving);
        if(thr>0 && speed<5 && b->frontClear<9 && !escaping && !b->pastEnd &&
           !b->gateWait && !b->hqHold && !b->trafEnt && b->trafThr>=1 && !b->bypassN &&
           now>=b->reverseUntil && now>=b->wiggleUntil && fabsf(err)<.24f && offRoute<3 &&
           debris_push(b,&vi,vehHeading,now)){
            boost=1;b->levels[BC2_EiaThrottle]=thr=1;
        }
        b->levels[BC2_EiaSprint] = boost;
        if (boost && speed < 4 && offRoute < 3 && b->frontClear > 8 &&
            (b->pathPartial || b->routeLeft > 15) && distFlag > 15) {
            thr = 1;
            b->levels[BC2_EiaThrottle] = thr;
        }
        if (boost && now>=b->pushUntil && g_cfg.verbose && now >= b->boostLogAt) {
            rt_log("vehicles: %s holds climb boost in '%s' (pitch %.2f, rise %.1f m, throttle %.2f)", b->name, vi.name, pitch, tankRise, thr);
            b->boostLogAt = now + 5;
        }
    } else {
        float pitchUp = vi.fwd[1] * (float)c->fwdSign, climb = 0, along = 0; const float *pv = vi.pos;
        for (int k = b->pathIdx; k < b->pathLen && along < 25; k++) { along += dist2d(pv, &b->path[k * 3]); pv = &b->path[k * 3]; if (pv[1] - vi.pos[1] > climb) climb = pv[1] - vi.pos[1]; }
        int boost = thr > 0.5f && !escaping && now >= b->reverseUntil && (b->frontClear > 8 || gunIt) && (pitchUp > 0.07f || climb > 1.5f || gunIt);
        b->levels[BC2_EiaSprint] = boost ? 1.0f : 0.0f;
        if (boost && g_cfg.verbose && now > b->boostLogAt) { b->boostLogAt = now + 20; rt_log("vehicles: %s boosts '%s' uphill (pitch %.2f, route climbs %.1f m in 25 m)", b->name, vi.name, pitchUp, climb); }
    }
    if(vi.kind==VK_GROUND && now>=b->trainSampleAt){
        b->trainSampleAt=now+2;
        if (tracked) rt_log("armour sample %s at %.1f %.1f speed %.2f throttle %.2f turn %.2f wait %d traffic %.2f end %d",
            vi.name,vi.pos[0],vi.pos[2],speed,thr,steerCmd,!!(b->gateWait||b->hqHold||b->trafEnt),b->trafThr,b->pastEnd);
        rt_log("drive sample %d %d %d %d",speed>1.0f,thr<-.2f,b->levels[BC2_EiaSprint]>.5f,engaged!=0);
    }
    b->pvPrevThr = thr;
    if (!engaged && !veh_test_running(veh, b)) { b->yaw = yaw_from_heading(want); b->pitch = 0; }

    if (g_cfg.verbose && now - b->steerAt > 2) { b->steerAt = now;
        rt_log("vehicles: %s drives at (%.0f, %.0f) heading %.2f want %.2f err %.2f thr %.2f steer %.2f v %.1f, flag %c %.0f m, path %d/%d off %.1f bend %.2f clear %.1f%s%s", b->name, vi.pos[0], vi.pos[2],
               vehHeading, want, err, thr, steerCmd, fwdSpeed, 'A' + f, distFlag, b->pathIdx, b->pathLen, offRoute, bend, b->frontClear, now < b->reverseUntil ? " REVERSING" : "", escaping ? " ESCAPING" : ""); }
}
/* ---------------------------------------------------------------- anti-vehicle (1.0.1)
   Enemy-crewed vehicles in sight: engineers fire their launcher at armour and helicopters (leading moving targets);
   everyone else puts rifle fire on a low helicopter when no soldier is in front of them. */
static int main_tank(const char *name)
{
    return veh_tracked(name) && !name_has(name,"BRADLEY") && !name_has(name,"BMD") &&
           !name_has(name,"BMP") && !name_has(name,"M3A3");
}
static int at_target(Bot *b, double now, const float *eye, float *aim)
{
    int best = -1; float bd = 1e30f; VehicleInfo bv;
    for (int i = 0; i < g_world.vehCount; i++) {
        const VehicleInfo *v = &g_world.veh[i];
        uint32_t occ = 0; for (int s2 = 0; s2 < v->seats && !occ; s2++) occ = eng_vehicle_occupant(v->entity, s2);
        if (!occ) continue;
        if (v->entity == b->atSkipVeh && now < b->atSkipUntil) continue;
        int tm = player_team(occ); if (tm < 1 || tm == b->team) continue;
        VehicleInfo nv; if (!world_vehicle_read(v->entity, &nv)) continue;
        nv.kind = v->kind;
        float d = dist3(nv.pos, eye);
        /* 1.8.0: rifles also on light vehicles (quads, jeeps, boats, open emplacements: the crew sits in the open) out to
           70 m - 1.7.9 rifles fired only at helicopters, so a jeep crew drove through a squad untouched; launchers on
           every kind of vehicle (armour first by being the bigger threat at the same range) */
        int light = nv.kind != VK_HELI && !veh_armoured(v->name);
        float maxd = b->hasAT && b->rockets > 0 ? (nv.kind == VK_HELI ? 300 : 220) : b->hasGL && b->rockets>0 && nv.kind != VK_HELI ? 90 : (nv.kind == VK_HELI ? 110 : light ? 70 : 0);
        if (d > maxd || d < (light ? 8 : 5)) continue;
        float c[3] = {nv.pos[0], nv.pos[1] + 1.2f, nv.pos[2]};
        if (!los_clear(eye, c, 5.0f)) continue;
        int tank=nv.kind==VK_GROUND && main_tank(v->name);
        if(b->hasAT && b->rockets>0 && friendly_in_line(b,eye,c))continue;
        d=launcher_score(d,b->hasAT && b->rockets>0,tank,nv.kind==VK_GROUND && veh_armoured(v->name),v->entity==b->atVeh);
        if (d < bd) { bd = d; best = i; bv = nv; memcpy(bv.name, v->name, sizeof bv.name); }
    }
    if (best < 0) return 0;
    b->atTank=bv.kind==VK_GROUND && main_tank(bv.name);
    b->atLight = bv.kind != VK_HELI && !veh_armoured(bv.name);
    if (bv.entity != b->atVeh) { b->atVeh = bv.entity; memcpy(b->atPrev, bv.pos, 12); b->atPrevAt = now; memset(b->atVel, 0, 12); }
    else if (now - b->atPrevAt >= .09) {
        at_motion_sample(b->atVel,bv.pos,b->atPrev,(float)(now-b->atPrevAt),bv.kind==VK_HELI);
        memcpy(b->atPrev, bv.pos, 12); b->atPrevAt = now;
    }
    b->atHeli = bv.kind == VK_HELI;
    /* Use the same nominal launcher speed as the drop calculation. */
    b->atGL = !(b->hasAT && b->rockets > 0) && b->hasGL && b->rockets>0 && !b->atHeli;
    float tf=intercept_time(eye,bv.pos,b->atVel,b->hasAT && b->rockets>0 ? 140.f : b->atGL ? 75.f : 400.f);
    for (int j = 0; j < 3; j++) aim[j] = bv.pos[j] + b->atVel[j] * tf;
    aim[1] += 0.8f;   /* centre of the hull */
    return 1;
}

#include "tactics.inc"
#include "footwatch.inc"
#include "roomfrag.inc"
#include "rushposts.inc"

/* ---------------------------------------------------------------- per-tick brain */
static void brain(Bot *b, double now, float dt, const BC2ObservedPlayer *self)
{
    memset(b->levels, 0, sizeof b->levels);
    for (int a = 0; a < BC2_EiaUndefined; a++) if (now < b->heldUntil[a]) b->levels[a] = 1;
    memcpy(b->pos, self->position, 12); memcpy(b->fwd, self->forward, 12);
    if (now>=b->inventoryAt) inspect_inventory(b,now);

    /* objective: the director's assignment (flags first); hunting only on maps without flags */
    int inZone = 0;
    if (b->aFlag >= 0 && b->aFlag < g_world.cpCount) {
        objective_goal(b, now);
        inZone = dist2d(b->pos, g_world.cps[b->aFlag].pos) < fmaxf(cp_reach(b->aFlag) + 1.0f, g_world.cps[b->aFlag].radius * 0.6f);
    } else if (!g_world.cpCount || g_world.mode == MODE_SQDM) {
        /* Squad spawn markers can exist even though there is no flag to take. */
        if (!b->haveGoal || now - b->goalChosenAt > (g_world.mode == MODE_SQDM ? 12 : 30) || dist2d(b->pos, b->goal) < 6) hunt_goal(b, now);
    } else { b->haveGoal = 0; b->goalCp = -1; }   /* waiting one director pass for a job */
    b->holding = inZone && b->aRole != OBJ_ATTACK;
    /* 1.8.4 Rush: our M-COM is armed - run to it and defuse, fighting on the move (harness: defenders were 100-200 m away
       when an M-COM was armed, stood to trade shots on the way and never once got there inside the 25 s fuse). An attacker
       at our M-COM (not yet armed) makes its guards hurry the same way, just without the sprint. */
    const CapturePoint *acp = b->aFlag >= 0 && b->aFlag < g_world.cpCount ? &g_world.cps[b->aFlag] : NULL;
    rush_post(b,acp,now);
    int ownObj = acp && acp->isObj && acp->owner == b->team && !b->vehRole;
    int rushJob=g_cfg.objectives && acp && acp->isObj && !b->vehRole && now<b->rushUntilJob &&
        (ownObj ? acp->armed : !acp->armed);
    int defuseRun = rushJob && ownObj;
    int rushPush = rushJob && !ownObj;
    int assault=acp && acp->isObj && !acp->locked && !ownObj && !acp->armed &&
        b->aRole==OBJ_ATTACK && !b->vehRole;
    int screening=0;
    if(rushJob){b->owOn=b->viaOn=b->holding=0;b->reviveP=b->repairVeh=0;b->coverUntil=0;}
    if(!acp || !acp->isObj || b->vehRole || now-b->useAt>.4 || b->soldier!=b->useSoldier)b->armStart=0;
    int mcomThreat = ownObj && !inZone && (acp->armed || now - acp->enemyNearAt < 12);

    incoming_fire(b,now);
    /* perception */
    if (now >= b->perceiveAt) { b->perceiveAt = now + (b->visible ? 0.16 : 0.24) + 0.04 * rt_randf(); perceive(b, now, self); }
    int ti = b->target ? world_find_player(b->target, b->targetId) : -1;
    const BC2ObservedPlayer *tgt = ti >= 0 ? &g_world.obs.players[ti] : NULL;
    if (tgt && (tgt->entry || tgt->team<1 || (int)tgt->team>nteams() || (int)tgt->team==b->team)) { b->visible=0; b->target=0; tgt=NULL; }
    if (tgt && (!tgt->soldierValid || !tgt->transformValid || tgt->health <= 0)) {
        if (now - b->lastVisible < 1.5 && now - b->lastShotAt < 1.5) {   /* our kill (most likely) */
            b->kills++; learn_kill(b->pos);
            if (g_cfg.botChat == 2 && tgt->isAI && tgt->soldierValid && tgt->health <= 0 && (b->kills % 3) == 1) {
                for (int j = 0; j < MAX_BOTS; ++j) {
                    if (g_bots[j].used && g_bots[j].player == tgt->pointer) {
                        bot_chat(b, now, CHAT_BANTER, g_bots[j].name);
                        break;
                    }
                }
            }
            if (b->owOn && dist2d(b->pos, b->owSpot) < 3) learn_spot_result(b->owSpot, 0, 1, 0);
        }
        tgt = NULL; b->target = 0;
    }
    if (tgt && b->lastVisible == now && b->visible && !tgt->entry && tgt->health > 0 &&
        self->health > 0 && now >= b->nextMark && now - b->targetSince >= 0.3 &&
        fabsf(wrap_pi(heading_to(self->position, tgt->position) - heading_from_yaw(b->yaw))) < 0.55f) {
        b->nextMark = now + 12;
        if (eng_mark_enemy(b->player, tgt->controllable)) {
            b->spottedAt=now; b->spotLevel=g_world.levelSerial; b->spotTeam=b->team;
            memcpy(b->spottedPos,tgt->position,12);
            static unsigned confirmed;
            if (confirmed++ < 8) rt_log("spot: %s marked enemy slot %u", b->name, tgt->id);
            bot_chat(b, now, CHAT_MARK, NULL);
        }
    }
    int engaging = tgt && (b->visible || now - b->lastVisible < 1.2);
    if (engaging) { if (!b->engageSince || now - b->engageLast > 4) b->engageSince = now; b->engageLast = now; }
    const float *contact = b->visible && tgt ? tgt->position : b->lastContact;
    float tdist = tgt ? dist3(contact,self->position) : 0;
    note_position(b,now);
    if (b->flame && !b->primaryEmpty) {
        int loaded,reserve;
        b->combatSlot=engaging && tdist>12 && b->hasPistol &&
            slot_rounds(b->soldier,1,&loaded,&reserve) && loaded+reserve>0;
    }
    if (g_cfg.botChat && g_world.humans[b->team] && now >= b->nextAmmoCheck) {
        uint32_t weapon = 0;
        int reserve = eng_primary_reserve(b->soldier, &weapon);
        if (reserve >= 0 && b->ammoWeapon == weapon) {
            if (reserve <= 10 && b->lastReserve > 10) bot_chat(b, now, CHAT_LOW_AMMO, NULL);
        }
        b->ammoWeapon = reserve >= 0 ? weapon : 0;
        b->lastReserve = reserve;
        b->nextAmmoCheck = now + 0.75;
    }
    if (b->thanking) {
        if (now <= b->thanksUntil && b->soldier == b->thankedSoldier && now >= b->nextChat && now >= nextTeamChat[b->team]) {
            bot_chat(b, now, b->thanking == BAG_MED ? CHAT_MED_THANKS : CHAT_AMMO_THANKS, NULL);
            b->thanking = 0;
        } else if (now > b->thanksUntil) b->thanking = 0;
    }
    if (self->health > 0 && b->previousHealth == 0 && self->controllable == b->soldier)
        bot_chat(b, now, CHAT_REVIVE, NULL);
    if (self->health > 0 && self->health < 42 && b->previousHealth >= 42)
        bot_chat(b, now, CHAT_MEDIC, NULL);
    if (engaging && b->visible && self->health > 0 && b->previousHealth > self->health + 2 && now - b->engageSince > 1)
        bot_chat(b, now, CHAT_SUPPORT, NULL);
    if(b->previousHealth>self->health+2) b->hurtUntil=now+1.2;
    b->previousHealth=self->health;

    /* where to walk: revive a teammate close by > the objective */
    const float *dest = b->haveGoal ? b->goal : NULL;
    float destBuf[3]; int holdHere = 0, atOverwatch = 0, seekingAmmo=0;
    if (b->owOn && (now > b->owUntil || b->aFlag < 0)) { b->owOn = 0; b->owNext = now + 45; }
    /* 1.6.10: snipers go back up now and then - 1.6.9 only picked a high spot (a roof, an upper floor, a ridge that sees the
       flag from 35-125 m) when the bot got a new job, so most recons fought at ground level for the whole round */
    if (acp && !acp->isObj && b->cls == CLS_RECON && b->scoped && !b->owOn && !b->vehRole && b->aFlag >= 0 && now > b->owNext) {
        b->owNext = now + randr(40, 80);
        if (rt_randf() < 0.5f && overwatch_pick(b, b->aFlag, 0, now)) {
            b->pathLen = 0; b->pathAt = 0;
            if (g_cfg.verbose) rt_log("bot %s: recon heads for high ground at (%.0f, %.0f, %.0f) over flag %c", b->name, b->owSpot[0], b->owSpot[1], b->owSpot[2], 'A' + b->aFlag);
        }
    }
    if (b->owOn) { dest = b->owSpot; if (dist2d(b->pos, b->owSpot) < 1.6f && fabsf(b->pos[1] - b->owSpot[1]) < 2.0f) { holdHere = 1; atOverwatch = 1;
        if (!b->owCounted) { perch_failure(b->owSpot,now,-1); b->owCounted = 1; learn_spot_result(b->owSpot, 1, 0, 0); } } }
    else if (b->viaOn && b->aFlag >= 0 && b->aFlag < g_world.cpCount) {
        const float *fp = g_world.cps[b->aFlag].pos;
        if (dist2d(b->pos, b->via) < 10 || dist2d(b->pos, fp) < dist2d(b->via, fp) + 5) b->viaOn = 0;
        else dest = b->via;
    }
    /* Rush (1.5.1): attackers arm the M-COM they are sent to, defenders defuse an armed one. BC2 skips ServerPlayer::update
       for AI players - that is where a human's held Interact reaches the M-COM (entityInteract) - so 1.5.0's bots held
       Interact for nothing. Now a bot walks onto the M-COM, holds Interact for the hold time and Phoenix calls the
       interaction itself, as entityInteract does (ServerInteractionEntity::interact with the bot's soldier). */
    int arming = 0; float armAt[3];
    if (g_cfg.objectives && b->aFlag >= 0 && b->aFlag < g_world.cpCount && g_world.cps[b->aFlag].isObj && !b->vehRole) {
        CapturePoint *oc = &g_world.cps[b->aFlag];
        float d = dist2d(b->pos, oc->pos), dy = fabsf(b->pos[1] - oc->pos[1]);
        int attacker = b->team != oc->owner;
        uint32_t target = attacker ? (oc->armed ? 0 : oc->armEnt) : (oc->armed ? oc->disarmEnt : 0);
        int want = target && now > b->armBlockUntil && now>=oc->pendingUntil && (attacker ? (b->aRole == OBJ_ATTACK && d < 70 && (!b->viaOn || d < 35)) : d < 250);
        if(b->useTarget!=target || b->useSoldier!=b->soldier){
            b->armStart=0;b->armTries=0;b->armBest=1e9f;b->approachValid=0;b->approachAt=0;
            b->useTarget=target;b->useSoldier=b->soldier;
        }
        /* Covering soldiers keep shooting while the closest runner works. */
        int partner=0;
        if(want && d<12)for(int i=0;i<MAX_BOTS;i++){
            Bot *o=&g_bots[i];
            if(o!=b && o->used && o->team==b->team && o->state==BS_ALIVE &&
               o->useTarget==target && o->useSoldier==o->soldier && o->armStart>0 &&
               now-o->useAt<0.4 && dist2d(o->pos,oc->pos)<2.4f){partner=1;break;}
        }
        if(partner && b->armStart<=0){
            /* A nearby second soldier screens the interaction. Recheck every tick for a handoff. */
            rushPush=defuseRun=0;rushJob=1;screening=1;
            float side=((b-g_bots)&1)?1.f:-1.f;
            float wish[3]={oc->pos[0]+side*4,oc->pos[1],oc->pos[2]-side*2},screen[3];
            if(d>=3 && d<=8 && engaging)holdHere=1;
            else if(navg_snap(wish,screen) && dist2d(screen,wish)<2 && fabsf(screen[1]-oc->pos[1])<1.6f){
                memcpy(destBuf,screen,12);dest=destBuf;holdHere=dist2d(screen,b->pos)<1.8f;
            }else holdHere=d<7;
        }
        if (want && (!partner || b->armStart>0) && (rushJob || d<2.4f || b->armStart>0)) {
            memcpy(armAt, oc->pos, 12);
            /* Keep the original interaction radius and hold time. */
            if (d < b->armBest - 0.3f) { b->armBest = d; b->armBestAt = now; }
            if (d > 6 || b->armBest <= 0) { b->armBest = 1e9f; b->armBestAt = now; }
            int reach = dy<2.0f && (d<2.0f || (d<2.4f && (b->armStart>0 || now-b->armBestAt>0.8)));   /* (UseWithinRadius is 2 m) */
            if (!reach) { memcpy(destBuf, oc->pos, 12); dest = destBuf; b->armStart = 0; }
            else {
                holdHere = 1; arming = 1; b->useAt=now;
                /* Own the interaction for the entire map-defined hold. Do not let
                   knife rushes, sighted enemies, gadget changes or recovery displace it. */
                memset(b->levels,0,sizeof b->levels);memset(b->pulse,0,sizeof b->pulse);
                b->levels[BC2_EiaInteract]=1;
                b->yaw=yaw_from_heading(heading_to(b->pos,armAt));b->pitch=-.5f*g_cfg.pitchSign;
                b->frozenSince=now;b->lastShotAt=0;b->redeploy=0;
                if (b->armStart <= 0) { bot_chat(b, now, attacker ? CHAT_ARM : CHAT_DEFUSE, NULL);
                    b->armStart = now; rt_log("objectives: %s starts %s %s (hold %.1f s)", b->name, attacker ? "arming" : "defusing", oc->name, attacker ? oc->armHold : oc->disarmHold); }
                if (now - b->armStart >= (attacker ? oc->armHold : oc->disarmHold) + 0.2) {
                    int r = b->soldier ? eng_interact(target, b->soldier) : -1;
                    b->armStart = 0; b->armTries++;
                    {
                        uint32_t data = 0, uses = 0, maxUses = 0; uint8_t flags = 0; float last = 0, delay = 0;
                        eng_u32(target + 0x0c, &data); eng_read(target + 0x26, &flags, 1); eng_u32(target + 0x84, &uses); eng_read(target + 0x80, &last, 4);
                        if (eng_ptr(data)) { eng_u32(data + 0x80, &maxUses); eng_read(data + 0xb4, &delay, 4); }
                        int why = eng_interact_why() % 10;
                        rt_log("objectives: %s %s %s from %.1f m -> %s%s (interaction %s, used %u of %u, last %.1f, delay %.1f)", b->name, attacker ? "arms" : "defuses", oc->name, d,
                               r == 1 ? "done" : r == 2 ? "done (with the human-only checks skipped)" : r == 0 ? "refused by the game" : "not an interaction / no soldier",
                               r == 0 || r == 2 ? (why == 3 ? " - arm animation would not start" : why == 1 ? " - soldier / area check" : "") : "", (flags & 8) ? "on" : "off", uses, maxUses, last, delay);
                    }
                    if (r >= 1) {
                        b->armTries=0;oc->pendingUse=attacker?1:2;oc->pendingUntil=now+2;
                        b->armBlockUntil=now+.5;g_directorAt=0;
                    }
                    else { b->armTries=0; b->armBlockUntil=now+1.5; g_directorAt=0; }
                }
            }
        } else b->armStart = 0;
    }
    if(arming)return;
    int repairing=0;float repairAt[3];
    if(!rushJob){
    /* a stationary weapon close by, or a ride towards a far flag */
    emplacement_consider(b, now, engaging, tdist);
    vehicle_consider(b, now, engaging);
    if (b->vehRole && !b->vehSince) { const float *vp = vehicle_board(b, now); if (vp) { memcpy(destBuf, vp, 12); dest = destBuf; } }
    /* engineers repair damaged vehicles of their side that stand close by (1.5): walk up, repair tool out, aim, hold */

    if (b->canRepair && !b->atOn && g_cfg.equipment && !b->vehRole && !b->reviveP && (!engaging || tdist > 45)) {
        if (now > b->repairCheckAt) { b->repairCheckAt = now + 1.5; if (!b->repairVeh) { b->repairVeh = repair_target(b, 30); if (b->repairVeh) b->repairUntil = now + 25; } }
        VehicleInfo rv;
        if (b->repairVeh && (now > b->repairUntil || !world_vehicle_read(b->repairVeh, &rv) || !veh_needs_repair(&rv, 0.97f))) {
            if (b->repairVeh && now <= b->repairUntil) { static int rl; if (rl++ < 8) rt_log("bot %s: vehicle repaired", b->name); }
            b->repairVeh = 0; b->repairCheckAt = now + 4;
        } else if (b->repairVeh) {
            memcpy(repairAt, rv.pos, 12);
            if (dist2d(b->pos, rv.pos) < 4.8f) {
                holdHere = 1; repairing = 1;
                if (b->eqState == EQ_IDLE) {
                    { const VehicleInfo *kn = veh_info(b->repairVeh); snprintf(rv.name, sizeof rv.name, "%s", kn && kn->name[0] ? kn->name : "vehicle"); }
                    float pit = atan2f(rv.pos[1] + 0.8f - (b->pos[1] + 1.55f), fmaxf(1.0f, dist2d(b->pos, rv.pos)));
                    if (eq_start(b, now, BC2_EiaDynamicGadget1, 3.5, 1, pit, BC2_EiaSwitchPrimaryWeapon)) { static int rl2; if (rl2++ < 8) rt_log("bot %s: repairing '%s' (health %.0f)", b->name, rv.name, rv.health); }
                }
            } else { memcpy(destBuf, rv.pos, 12); dest = destBuf; }
        }
    }
    if (b->canSense && b->cls==CLS_RECON && engaging && b->visible && tdist>=8 && tdist<=28 &&
        !arming && !b->vehRole && now>=b->senseAt && b->eqState==EQ_IDLE) {
        int loaded,reserve;
        if (slot_rounds(b->soldier,5,&loaded,&reserve) && loaded+reserve>0 &&
            eq_start(b,now,BC2_EiaDynamicGadget1,0.6,1,0.18f,BC2_EiaSwitchPrimaryWeapon)) {
            b->senseAt=now+20;
            rt_log("equipment: %s selected motion sensor",b->name);
        }
    }
    if (b->canRevive && g_cfg.revive && g_cfg.equipment && b->eqState==EQ_IDLE) {
        if (b->reviveP) {
            const BC2ObservedPlayer *p = NULL;
            int pi = world_find_player(b->reviveP, b->reviveId); if (pi >= 0) p = &g_world.obs.players[pi];
            if (!p || !p->soldierValid || !p->transformValid || (int)p->team!=b->team || p->health > 0 || now > b->reviveUntil) b->reviveP = 0;
            else if (dist3(b->pos, p->position) < 1.8f) {
                /* kit slot 2 (the selectable gadget: defibrillator / rocket / 40 mm / mortar) is the GrenadeLauncher action;
                   DynamicGadget1 is the fixed slot-5 gadget (medkit, ammo, repair drill, C4) - live 0.8.0 */
                if (eq_start(b, now, BC2_EiaGrenadeLauncher, 0.7, 1, -1.05f, BC2_EiaSwitchPrimaryWeapon)) {
                    memcpy(b->revivePoint,p->position,sizeof b->revivePoint);
                    rt_log("bot %s: reviving a downed teammate", b->name);
                    b->reviveP = 0; b->reviveCheckAt = now + 6;
                }
                holdHere = 1;
            } else { memcpy(destBuf, p->position, 12); dest = destBuf; }
        } else if (now > b->reviveCheckAt && (!engaging || tdist > 30)) {
            b->reviveCheckAt = now + 1.0;
            const BC2ObservedPlayer *p = downed_teammate(b, 35);
            if (p) { b->reviveP = p->pointer; b->reviveId = p->id; b->reviveUntil = now + 14; }
        }
    }
    if (g_cfg.equipment && !b->vehRole && !b->reviveP && !b->repairVeh && !arming &&
        (!engaging || tdist > 12) && b->eqState == EQ_IDLE && now >= b->gadgetAt) {
        if (now >= b->supplyCheck) { find_supply_target(b,now); b->supplyCheck = now + 1; }
        const BC2ObservedPlayer *p = b->supplyKind ? supply_target(b) : NULL;
        if (p || (b->routeBag && b->supplyKind==BAG_AMMO)) {
            if (p && !b->routeBag) { memcpy(destBuf,p->position,sizeof destBuf); dest=destBuf; }
            holdHere = 0;
            if ((b->routeBag || dist3(b->pos,p->position) < 3) && eng_soldier_set_weapon(b->soldier,b->supplySlot)) {
                static unsigned attempts[3];
                if (b->routeBag && g_cfg.verbose) rt_log("supplies: %s deploying route ammo box",b->name);
                if (!b->routeBag && attempts[b->supplyKind]++ < 20) rt_log("supplies: %s selected %s from slot %d for teammate %u",
                    b->name,b->supplyKind==BAG_MED?"medkit":"ammo box",b->supplySlot,p?p->id:b->id);
                if (p && !p->isAI) b->humanBagAt=now+45;
                if (b->routeBag) { b->routeBagAt=now+35; memcpy(b->routeBagPos,b->pos,sizeof b->pos); }
                holdHere = 1; b->eqState = EQ_SELECTING; b->eqAt = now;
                b->eqUseFor = 0.6; b->eqPitchMode=1; b->eqPitch=-1.0f;
                b->eqBackAction=BC2_EiaSwitchPrimaryWeapon; b->gadgetAt=now+10;
            }
        }
    }
    if (b->supplyKind && (b->eqState==EQ_SELECTING || b->eqState==EQ_USING)) holdHere=1;
    /* Give a friendly carrier time to deploy the bag when they reach a bot. */
    if (!engaging && !arming && !b->vehRole && !b->repairVeh && !b->reviveP) {
        for (int i=0; i<MAX_BOTS; ++i) {
            Bot *carrier=&g_bots[i];
            if (carrier->used && carrier->state==BS_ALIVE && carrier->team==b->team &&
                carrier->supplyKind && carrier->supplySoldier==b->soldier &&
                (carrier->eqState==EQ_SELECTING || carrier->eqState==EQ_USING) &&
                dist3(carrier->pos,b->pos)<4) { holdHere=1; break; }
        }
    }
    if (b->primaryEmpty && !arming && !rushJob && !b->vehRole && !b->reviveP &&
        !b->repairVeh && b->eqState==EQ_IDLE) {
        const AmmoDrop *drop=nearest_ammo(b,now,1e9f);
        if (drop && drop->entity!=b->seekingDrop && g_cfg.verbose)
            rt_log("supplies: %s heading to active ammo box %08x, %.0f m",b->name,drop->entity,dist3(b->pos,drop->pos));
        b->seekingDrop=drop?drop->entity:0;
        if (drop) { seekingAmmo=1; memcpy(destBuf,drop->pos,sizeof destBuf); dest=destBuf; holdHere=dist3(b->pos,drop->pos)<2.0f; }
    }
    } else {
        if(!screening){dest=acp->pos;holdHere=atOverwatch=0;}
    }
    int pressured=now<b->tac.pressuredUntil;
    int freeToManeuver=!rushJob && dest && acp && b->aRole==OBJ_ATTACK && !inZone && !b->inOn &&
        !holdHere && !atOverwatch && !b->owOn && !b->viaOn && !b->vehRole && !arming &&
        !defuseRun && !mcomThreat && !seekingAmmo && !b->reviveP && !repairing && !b->swimHave &&
        !b->knifeLeft && !b->atOn && b->eqState==EQ_IDLE && !b->primaryEmpty &&
        now>=b->recoverUntil && now>=b->vaultUntil && now>=b->detourUntil &&
        now>=b->coverUntil && (!engaging || tdist>14) && dist2d(b->pos,acp->pos)>15;
    int maneuver=squad_move(b,now,freeToManeuver,tdist,&dest);
    /* movement wish */
    float moveHeading = heading_from_yaw(b->yaw), remaining = 0, wayDist = 0; int moving = 0;
    follow(b, now, dest, &moveHeading, &moving, &remaining, &wayDist);
    /* Aim for a reachable stance on the near face of the crate, not the
       solid centre. Never change the interaction range or hold timer. */
    int lastLeg=0;
    if(rushJob && !screening && !holdHere && !b->swimHave && acp &&
       fabsf(b->pos[1]-acp->pos[1])<1.65f){
        float gap=dist2d(b->pos,acp->pos);
        if(gap>=2 && gap<=6 && now>=b->approachAt){
            b->approachAt=now+.22;b->approachValid=0;
            float hd=heading_to(acp->pos,b->pos);
            for(int k=0;k<3;k++){
                float side=hd+(k==0?0:k==1?.7f:-.7f);
                float x=acp->pos[0]+1.35f*sinf(side),z=acp->pos[2]+1.35f*cosf(side),fy;
                if(foot_corridor(eng_ray,b->pos,x-b->pos[0],z-b->pos[2],&fy) && fabsf(fy-acp->pos[1])<1.65f){
                    b->approach[0]=x;b->approach[1]=fy;b->approach[2]=z;
                    b->approachValid=1;b->approachId=b->useTarget;break;
                }
            }
        }
        if(gap>=2 && gap<=6 && b->approachValid && b->approachId==b->useTarget && now<b->approachAt){
            moveHeading=heading_to(b->pos,b->approach);moving=1;lastLeg=1;
            wayDist=dist2d(b->pos,b->approach);remaining=gap;
        }
    }
    if (holdHere) moving = 0;
    int pathMoving=moving;
    /* fight on the way: stand only for close enemies or enemies on the route; everything else is shot
       while moving on to the flag (AltBotMod threat-in-path rule) */
    /* BC2 spreads shots a lot while moving, so a bot that sees its enemy plants its feet to shoot
       (0.7.1 shot on the move and missed): close or on-route enemies for up to 10 s, others for 5 s,
       recon at any range it engages; then it pushes on to the flag, firing as it goes. */
    if (engaging && !seekingAmmo) {
        int inPath = b->haveGoal && threat_in_path(b->pos, b->goal, contact);
        double fightFor = now - b->targetSince, fight = now - b->engageSince;
        /* 1.8.3: the stand is per fight, not per target - 1.8.2 bots switched between enemies and each new one started
           the clock again, so they stood in one spot shooting for minutes instead of taking the flag. An attacker still on
           its way stands less (and never for far targets); after the fight's budget it fires on the move. */
        int attacker = (b->aRole == OBJ_ATTACK && !inZone) || mcomThreat;
        float budget = attacker ? (b->personality==PUSHER?6.0f:b->personality==SUPPORT?10.0f:9.0f) : 16.0f;
        /* Advance sooner against distant contacts. Keep close defence and recon timing. */
        if (attacker && b->haveGoal && b->cls != CLS_RECON && !inPath && tdist > 25)
            budget = b->personality == PUSHER ? 1.25f : b->personality == SUPPORT ? 2.75f : 2.0f;
        if(assault && !screening)budget=assault_pause(tdist,inPath);
        if (fight > budget || defuseRun || (rushPush && (tdist>6 || fight>0.6))) { /* fire on the move */ }
        else if (b->cls == CLS_RECON && fightFor < (attacker ? 6 : 12)) moving = 0;
        else if ((tdist < 25 || inPath) && fightFor < (attacker ? 6 : 10)) moving = 0;
        else if (b->visible && tdist < (attacker ? 45 : 70) && fightFor < (attacker ? 3 : 5)) moving = 0;
    }
#ifdef PHX_HARNESS
    { extern double g_hEng[2]; if (engaging && !b->holding && !holdHere) g_hEng[moving ? 1 : 0] += dt; }
#endif
    if(maneuver==BOUND_WATCH && !(assault && remaining<40)) moving=0;
    else if(maneuver==BOUND_MOVE || maneuver==FLANK || maneuver==ESCORT) moving=pathMoving;
    if (b->knifeLeft > 0) moving = 0;
    /* an enemy within 7 m while we reload, or one facing away: go in with the knife */
    if (!rushJob && engaging && tdist < 7.0f && tdist > 2.2f && b->visible && b->eqState == EQ_IDLE &&
        (now < b->reloadUntil || fabsf(wrap_pi(heading_to(tgt->position, b->pos) - atan2f(tgt->forward[0], tgt->forward[2]))) > 2.0f)) {
        moving = 1; moveHeading = heading_to(b->pos, tgt->position); b->rushUntil = now + 0.5;
    }

    if(!engaging || !b->visible || tdist<18 || dist2d(b->pos,b->exposedPos)>2.5f || !b->exposedAt) {
        b->exposedAt=now; memcpy(b->exposedPos,b->pos,12);
    }
    int seekingCover=0,duck=0;
    int urgent=now<b->reloadUntil || now<b->hurtUntil || pressured;
    int priority=(assault && !urgent && !screening && remaining>6) || seekingAmmo || arming || rushJob || repairing || b->reviveP || b->vehRole ||
        b->swimHave || b->knifeLeft || b->eqState!=EQ_IDLE || b->atOn || now<b->vaultUntil ||
        now<b->recoverUntil || now<b->grenadeHold || (engaging && tdist<8);
    if(priority) {
        if(b->shelter) leave_shelter(b,now);
        b->coverUntil=0;
    } else {
        if(b->shelter && (now>=b->coverUntil || (inZone && dist2d(b->pos,b->coverPoint)>1.0f)))
            leave_shelter(b,now);
        if(engaging && b->visible && tdist>8 && now>=b->coverCheckAt && now>=b->coverUntil &&
           (urgent || (maneuver==FREE_MOVE && ((!moving && now-b->exposedAt>
             (b->personality==CAREFUL?0.7:b->personality==PUSHER?1.8:1.2)) || now-b->exposedAt>4.5)))){
            b->coverCheckAt=now+randr(1.3f,2.1f);
            combat_cover(b,now,inZone || atOverwatch || holdHere || b->inOn,urgent);
        }
        if(maneuver==FREE_MOVE && !moving && engaging && b->visible && tdist>24 && b->dryBursts>=3 &&
           now>=b->angleAt && now>=b->coverUntil && now>b->reloadUntil && now>b->hurtUntil &&
           !holdHere && !b->holding && !inZone && !atOverwatch) change_firing_angle(b,now);
        if(now<b->coverUntil) seekingCover=use_shelter(b,now,&moving,&moveHeading,&duck);
    }
    if(!priority && !seekingCover && pressured && now<b->tac.duckUntil){
        duck=1; moving=0;
    }
    if(now<b->tac.yieldUntil){
        if(priority || urgent || seekingCover || mcomThreat || b->inOn || dist2d(b->pos,b->tac.yieldSpot)<0.55f)
            b->tac.yieldUntil=0;
        else{
            moveHeading=heading_to(b->pos,b->tac.yieldSpot);
            moving=1;duck=0;seekingCover=1;maneuver=ESCORT;
        }
    }
    int rear=priority?0:clear_rear(b,now,&moveHeading);
    if(rear){moving=rear>0;duck=0;seekingCover=1;maneuver=ESCORT;}
    if(!priority && !urgent && !seekingCover && !moving && engaging && !mcomThreat)
        plan_gl(b,now,tdist);
    int steerAct = STEER_FREE; float steerHeading = moveHeading;
    if (moving && !b->inOn && !lastLeg) steerHeading = steer(b, now, moveHeading, &steerAct);   /* (on a surveyed way in: walk it as surveyed - steps read as obstacles) */
    /* vault: jump and keep pushing straight for a second (AltBotMod: 30 frames) */
    if (moving && steerAct == STEER_VAULT && now - b->vaultAt > 1.4 && now > b->vaultUntil) {
        b->vaultAt = now; b->vaultUntil = now + 1.0; b->vaultHeading = steerHeading; press(b, BC2_EiaJump); if (b->lspot >= 0) b->lastAct = LA_JUMP;
    }
    if (now < b->vaultUntil) { moving = 1; steerHeading = b->vaultHeading; }
    /* Share a single pose toggle with obstacle clearance. */
    int underBar=moving && steerAct==STEER_CROUCH;
    if(underBar){
        b->crouchUntil=now+1.0; b->duckedForCover=0;
        if(b->lspot>=0) b->lastAct=LA_CROUCH;
    }
    int wantLow=underBar || duck || (b->crouched && !b->duckedForCover && now<b->crouchUntil);
    if(now<b->vaultUntil || b->swimHave) wantLow=0;
    if(wantLow!=b->crouched && now>=b->poseAt && !b->pulse[BC2_EiaChangePose]){
        press(b,BC2_EiaChangePose); b->crouched=wantLow;
        b->duckedForCover=duck && !underBar;
        b->poseAt=now+0.24; b->perceiveAt=0; b->checkLineAt=0; b->settleAt=0;
        b->burstUntil=0; b->lineOpen=0;
    }
    if(moving && !engaging && !defuseRun && !b->swimHave && now>b->vaultUntil && now>b->recoverUntil &&
       slope_yield(b,steerHeading,now)) { moving=0; b->progressAt=now; }
    stuck_check(b, now, moving, moveHeading, wayDist);
    /* doors: a closed door right in front, with the route going on through it, opens with the knife (BC2) */
    if (moving && b->knifeLeft <= 0 && now > b->doorAt && wayDist > 2.0f && now > b->vaultUntil) {
        b->doorAt = now + 0.35;
        float a[3] = {b->pos[0], b->pos[1] + 1.1f, b->pos[2]}, c[3] = {a[0] + sinf(moveHeading) * 0.9f, a[1], a[2] + cosf(moveHeading) * 0.9f}, h[3], n[3];
        float a2[3] = {a[0], b->pos[1] + 0.35f, a[2]}, c2[3] = {c[0], b->pos[1] + 0.35f, c[2]};
        if (eng_ray(a, c, h, n) && fabsf(n[1]) < 0.35f && eng_ray(a2, c2, h, n) && wayDist > dist2d(b->pos, h) + 0.8f) {
            b->knifeLeft = 1; b->knifeAt = now - 1; b->knifeHeading = moveHeading; b->doorAt = now + 6.0;
            static int doorLogs; if (doorLogs++ < 6) rt_log("move: %s knifes a door (or a thin wall) on its route at (%.0f, %.0f, %.0f)", b->name, h[0], h[1], h[2]);
        }
    }

    /* learning: did the last action get us past the stuck spot? */
    if (b->lspot >= 0) {
        float dx = b->pos[0] - b->lspotPos[0], dz = b->pos[2] - b->lspotPos[2];
        float along = dx * sinf(b->lspotHeading) + dz * cosf(b->lspotHeading);
        if (along > 2.5f && hypotf(dx, dz) > 3.0f) { learn_stuck_result(b->lspot, b->lastAct, 1); b->lspot = -1; }
        else if (now - b->lspotAt > 25) { learn_stuck_result(b->lspot, -1, 0); b->lspot = -1; }
    }
    /* ... and use what was learned: a spot ahead where a jump / knife / crouch / side-step worked before */
    if (g_cfg.learn && moving && now > b->hintAt && b->knifeLeft <= 0 && now > b->vaultUntil) {
        b->hintAt = now + 0.4;
        int act = learn_hint(b->pos, moveHeading);
        if (act == LA_JUMP && now - b->vaultAt > 1.4 && vault_face(b->pos,moveHeading,obstacle_profile(b->pos,moveHeading,1.3f))) { b->vaultAt = now; b->vaultUntil = now + 1.0; b->vaultHeading = moveHeading; press(b, BC2_EiaJump); b->hintAt = now + 2.0; }
        else if (act == LA_KNIFE) { b->knifeLeft = 2; b->knifeAt = now; b->knifeHeading = moveHeading; b->hintAt = now + 4.0; }
        else if (act == LA_CROUCH && !b->crouched && !seekingCover && now>=b->poseAt) { press(b, BC2_EiaChangePose); b->crouched = 1; b->crouchUntil = now + 2.0; b->hintAt = now + 2.5; }
        else if (act == LA_DETOUR && now > b->detourUntil && !b->inOn && !b->swimHave &&
                 !defuseRun && !seekingCover && b->stuckCount>0 && !walk_heading(b->pos,moveHeading,2.2f)) {
            for (int k = 0; k < 4; k++) {
                float h = moveHeading + (k & 1 ? 1.0f : -1.0f) * randr(0.6f, 1.25f), d = 3.0f;
                if (ray_free(b->pos, h, d, 1.0f) && walk_heading(b->pos,h,fminf(d,3))) { b->detour[0] = b->pos[0] + sinf(h) * d; b->detour[1] = b->pos[1]; b->detour[2] = b->pos[2] + cosf(h) * d; b->detourUntil = now + 3.5; break; }
            }
            b->hintAt = now + 5.0;
        }
    }

    /* pinned: the bot wants to walk but has not moved 0.6 m whatever it tried - wedged in rubble, a fence
       corner, on a ledge lip (0.7.0 logs: velocity -0.63 down, every input ignored for minutes). Push the
       character free with a hop away from the obstacle; redeploy it as the last resort. */
    {
        int wants = moving || now < b->recoverUntil;
        if (!wants || dist2d(b->pos, b->frozenPos) > 0.6f || fabsf(b->pos[1] - b->frozenPos[1]) > 0.8f) {
            memcpy(b->frozenPos, b->pos, 12); b->frozenSince = now; b->unpinTries = 0;
        }
        double frozen = now - b->frozenSince;
        int cstate = b->soldier ? eng_character_state(b->soldier) : -1;
        if (frozen > 6 && now > b->unpinAt) {
            /* hop only from the ground: an upward kick in the air is what sent 0.7.1 bots walking up into the sky */
            b->unpinAt = now + 2.5; b->unpinUntil = now + 0.45; b->unpinKick = cstate == 0 && b->unpinTries < 4; b->unpinTries++;
            b->unpinHeading = (b->unpinTries & 1) ? wrap_pi(moveHeading + PI + randr(-0.8f, 0.8f)) : wrap_pi(moveHeading + randr(-1.4f, 1.4f));
            static int logs;
            if (logs < 12 && (b->unpinTries == 1 || b->unpinTries == 4)) {
                logs++; char dbg[400] = "";
                if (b->soldier) eng_debug_character(b->soldier, dbg, sizeof dbg);
                rt_log("bot %s: pinned at (%.1f, %.1f, %.1f) for %.0f s - pushing it free (try %d) - %s", b->name, b->pos[0], b->pos[1], b->pos[2], frozen, b->unpinTries, dbg);
            }
        }
        if (g_cfg.frozenRespawn > 0 && frozen > g_cfg.frozenRespawn) b->redeploy = 1;
        /* walking on air: nothing under the bot for 4 s (and not falling back) -> redeploy */
        if (cstate != 6 && b->swimHave) {   /* 1.6.9: out of the water - drop the bank and plan a route from where it climbed out */
            b->swimHave = 0; b->detourUntil = 0; b->pathAt = 0; b->pathLen = 0; b->pathPending = 0;
            static int outLogs; if (outLogs++ < 12 || g_cfg.verbose) rt_log("bot %s: out of the water at (%.0f, %.0f, %.0f) after %.0f s - back on a route", b->name, b->pos[0], b->pos[1], b->pos[2], now - b->swimSince);
        }
        if (cstate == 6) {   /* swimming (Nelson Bay's river: 1.2 took swimmers for sky-walkers and redeployed 60 of them) */
            b->skyCount = 0;
            if (!b->swimSince) { b->swimSince = now; b->swimHave = 0; b->swimBest = 1e30f; b->swimBestAt = now; }
            if (now > b->swimAt) {
                b->swimAt = now + 1.5;
                /* 1.5.2: the grid took this water for ground (Valparaiso's harbour) - flag the surface as water so routes keep
                   out of it. 1.6.9: swim for the best bank within 120 m - one that can be climbed, on the connected map, on
                   the way to where the bot is going (it is chosen again every 6 s, the bank kept while it gets closer) */
                learn_water(b->pos);
                b->pathAt = 0; b->pathLen = 0; b->pathPending = 0;
                if (!b->swimHave || now - b->swimBestAt > 6) {
                    float land[3]; int got = navg_land_best(b->pos, 120, b->haveGoal ? b->goal : NULL, land);
                    if (!got) got = navg_land_near(b->pos, 45, land);
                    if (got && (!b->swimHave || dist2d(land, b->swimBank) > 4)) { memcpy(b->swimBank, land, 12); b->swimHave = 1; b->swimBest = dist2d(b->pos, land); b->swimBestAt = now; }
                    static int swimLogs; if (swimLogs++ < 12 || g_cfg.verbose) rt_log("bot %s: swimming at (%.0f, %.0f, %.0f) - %s", b->name, b->pos[0], b->pos[1], b->pos[2],
                                                                                    got ? "heading for the best bank to climb out" : "no bank within 120 m");
                }
                if (b->swimHave) { memcpy(b->detour, b->swimBank, 12); b->detourUntil = now + 2.0; }
            }
            if (b->swimHave) {
                float d = dist2d(b->pos, b->swimBank);
                if (d < b->swimBest - 1.0f) { b->swimBest = d; b->swimBestAt = now; }
                if (d < 4.0f && now > b->swimJumpAt) { b->swimJumpAt = now + 0.8; press(b, BC2_EiaJump); }   /* at the bank: climb out over the lip */
            }
            /* 1.6.9: redeployed only when it stops getting closer to land (20 s) or after 2 minutes - 1.6.8 gave every
               swimmer 25 s, however near the bank it was */
            if ((b->swimHave ? now - b->swimBestAt > 20 : now - b->swimSince > 25) || now - b->swimSince > 120) {
                b->redeploy = 1; b->swimSince = 0; b->swimHave = 0; b->frozenSince = now;
                rt_log("bot %s: could not get out of the water - redeploying it", b->name);
            }
        } else if ((b->swimSince = 0), now > b->skyCheckAt) {
            b->skyCheckAt = now + 1.0;
            float a[3] = {b->pos[0], b->pos[1] + 0.3f, b->pos[2]}, c[3] = {b->pos[0], b->pos[1] - 6.0f, b->pos[2]}, hh[3], nn[3];
            if (!eng_ray(a, c, hh, nn) && b->pos[1] >= b->skyY - 0.5f) b->skyCount++; else b->skyCount = 0;
            b->skyY = b->pos[1];
            if (b->skyCount >= 4) { b->skyCount = 0; rt_log("bot %s: in the air with no ground below at (%.0f, %.0f, %.0f), state %d - redeploying", b->name, b->pos[0], b->pos[1], b->pos[2], cstate); b->redeploy = 1; b->frozenSince = now - 999; }
        }
    }

    /* aim */
    float wantYaw, wantPitch = -0.05f * (float)g_cfg.pitchSign;
    if (engaging) {
        float eye[3] = {self->position[0], self->position[1] + eye_height(b), self->position[2]};
        float aimPt[3] = {contact[0], contact[1] + b->sightHeight, contact[2]};
        /* lead a moving target (bullet flight + a frame of input lag) and hold over for drop at range (1.2) */
        if(b->visible) {
            float k = b->svAt > 0 && now - b->svAt > 0.02 && now - b->svAt < 0.6 && b->svRef == tgt->pointer ? 1.0f / (float)(now - b->svAt) : 0;
            for (int j = 0; j < 3; j++) b->svVel[j] = k ? b->svVel[j] * 0.7f + (tgt->position[j] - b->svPrev[j]) * k * 0.3f : 0;
            memcpy(b->svPrev, tgt->position, 12); b->svAt = now; b->svRef = tgt->pointer;
            firearm_aim(b,eye,aimPt,tdist,now,tgt->pointer);
        }
        if (now - b->aimErrAt > (b->scoped && tdist>85?.40:.60)) {   /* new error each burst-ish, shrinking while the target is tracked */
            b->aimErrAt = now;
            float settle = fmaxf(0.25f, 1.0f - (float)(now - b->targetSince) * 0.6f);
            float e = skill_error() * settle * (pressured?1.25f:1.0f);
            if(b->scoped && !b->combatSlot && !moving && tdist>65 && now-b->targetSince>.4)
                e=fminf(e,.31f/tdist);
            b->aimErr[0] = randr(-e, e); b->aimErr[1] = randr(-e, e) * 0.6f;
        }
        float h = heading_to(eye, aimPt) + b->aimErr[0];
        float horiz = hypotf(aimPt[0] - eye[0], aimPt[2] - eye[2]);
        float p = atan2f(aimPt[1] - eye[1], horiz) + b->aimErr[1];
        wantYaw = yaw_from_heading(h); wantPitch = p * (float)g_cfg.pitchSign;
    } else if (repairing) {
        wantYaw = yaw_from_heading(heading_to(b->pos, repairAt));
    } else if (arming) {
        wantYaw = yaw_from_heading(heading_to(b->pos, armAt)); wantPitch = -0.5f * (float)g_cfg.pitchSign;
    } else if (pressured && !moving && !b->reviveP && !b->atOn) {
        wantYaw=yaw_from_heading(b->tac.incoming);
    } else if (atOverwatch && b->aFlag >= 0) {   /* watch the flag and the ways into it */
        const RushPost *post=&posts[b-g_bots];
        const float *fp = post->active?post->look:g_world.cps[b->aFlag].pos;
        if (now > b->owScanAt) { b->owScanAt = now + randr(2, 4); b->owScan = randr(-0.6f, 0.6f); }
        float preferred = heading_to(b->pos, fp) + b->owScan*(post->active?.32f:1.f);
        float watch = watch_heading(b, now, preferred);
        wantYaw = yaw_from_heading(watch);
        if (fabsf(wrap_pi(watch - preferred)) < 0.35f)
            wantPitch = atan2f(fp[1] + (post->active?0:1.0f) - (b->pos[1] + 1.55f), dist2d(b->pos, fp)) * (float)g_cfg.pitchSign;
    } else {
        wantYaw = yaw_from_heading(moving ? steerHeading : watch_heading(b, now, heading_from_yaw(b->yaw)));
    }

    /* anti-vehicle: pick the vehicle (2x a second) and aim at its lead point */
    int rocketReady=b->hasAT && b->rockets>0;
    int guardUse=defuseRun || (rushJob && (!rushPush || dist2d(b->pos,acp->pos)<12));
    if(guardUse || (rushJob && !rocketReady))b->atOn=0;
    if (now >= b->atUntil - 0.01) {
        float eyeA[3] = {self->position[0], self->position[1] + eye_height(b), self->position[2]}, ap[3];
        int launcher = (b->hasAT && b->rockets > 0) || b->hasGL;
        /* 1.8.3: a launcher goes onto a vehicle unless an enemy soldier is right on top of us (1.8.2: 25 m - an engineer
           in a firefight let the tank roll through) */
        int want = (!rushJob || (rocketReady && !guardUse)) && (rocketReady || !b->tac.breach) && g_cfg.equipment && (launcher ? (!engaging || b->hasAT || tdist > 12) : !engaging);
        uint32_t prevVeh = b->atVeh;
        b->atOn = want && (!b->flame || (b->hasAT && b->rockets>0)) && at_target(b, now, eyeA, ap) && ((b->hasAT && b->rockets > 0) || b->atGL || b->atHeli || b->atLight);
        if (b->atOn) {
            /* All occupied hostile vehicle classes qualify during an approach. */
            memcpy(b->atPt, ap, 12);
            if (b->atVeh != prevVeh || !b->atSince) b->atSince = now;
            /* 1.8.3: no standing duel with one vehicle: after 25 s (armour 40 s) it is left alone for a while and the bot
               moves on (live: an assault soldier fired 40 mm at the same vehicle 8 m away for a minute) */
            if (!(b->hasAT && b->rockets>0) && now - b->atSince > (b->atLight ? 25 : 40)) { b->atSkipVeh = b->atVeh; b->atSkipUntil = now + (b->atLight ? 30 : 15); b->atSince = 0; b->atOn = 0; }
        } else b->atSince = 0;
        b->atUntil = now + (rocketReady ? (b->atOn?.105:.19) : .4);
    }
    if(rocketReady && !b->rocketTarget && now<b->glAt-.65 && engaging)b->atOn=0;
    if (b->atOn && b->knifeLeft <= 0) {
        float eyeA[3] = {self->position[0], self->position[1] + eye_height(b), self->position[2]};
        float h = heading_to(eyeA, b->atPt), horiz = dist2d(eyeA, b->atPt);
        float vs = b->atGL ? 75.0f : 140.0f;   /* rocket ~140 m/s, 40 mm ~75 m/s */
        float drop = (b->hasAT && b->rockets > 0) || b->atGL ? 0.5f * asinf(fminf(1.0f, 9.81f * horiz / (vs * vs))) : 0;
        wantYaw = yaw_from_heading(h); wantPitch = (atan2f(b->atPt[1] - eyeA[1], horiz) + drop) * (float)g_cfg.pitchSign;
    }
    if (b->knifeLeft > 0) {   /* knife the obstacle in front */
        wantYaw = yaw_from_heading(b->knifeHeading); wantPitch = -0.15f * (float)g_cfg.pitchSign;
        if (now - b->knifeAt > 0.6) {
            b->knifeAt = now; b->knifeLeft--; press(b, BC2_EiaMeleeAttack);
            if (b->knifeLeft == 0) { b->recoverUntil = now + 0.8; b->recoverStrafe = 0; b->recoverBack = 0; }
        }
    }
    if(b->tac.breach){
        float *pt=b->tac.impact,d=dist2d(b->pos,pt);
        moving=0;
        wantYaw=yaw_from_heading(heading_to(b->pos,pt));
        wantPitch=(atan2f(pt[1]-b->pos[1]-eye_height(b),d)+
             0.5f*asinf(fminf(1,9.81f*d/(75*75))))*g_cfg.pitchSign;
    }
    int reviving=b->canRevive && !b->supplyKind && b->eqExpectedSlot==2 &&
        (b->eqState==EQ_SELECTING || b->eqState==EQ_USING);
    if (reviving) {
        wantYaw=yaw_from_heading(heading_to(b->pos,b->revivePoint));
        b->eqPitch=-atan2f(1.4f,fmaxf(.1f,dist2d(b->pos,b->revivePoint)));
        moving=0;
    }
    if (b->eqState != EQ_IDLE && b->eqPitchMode == 1) wantPitch = b->eqPitch * (float)g_cfg.pitchSign;
    if (b->eqState != EQ_IDLE && b->eqPitchMode == 2) wantPitch += b->eqPitch * (float)g_cfg.pitchSign;
    if(now<b->grenadeHold){wantYaw=b->fragYaw;wantPitch=b->fragPitch;}
    float maxTurn = (g_cfg.difficulty >= 3 ? 9.0f : g_cfg.difficulty == 2 ? 6.5f : 4.5f) * dt;
    float dy = wrap_pi(wantYaw - b->yaw);
    if (dy > maxTurn) dy = maxTurn; if (dy < -maxTurn) dy = -maxTurn;
    b->yaw += dy; while (b->yaw < 0) b->yaw += TWO_PI; while (b->yaw >= TWO_PI) b->yaw -= TWO_PI;
    float dp = wantPitch - b->pitch; float maxP = maxTurn * 0.8f;
    if (dp > maxP) dp = maxP; if (dp < -maxP) dp = -maxP;
    b->pitch += dp;
    float yawErr = fabsf(wrap_pi(wantYaw - b->yaw));

    /* legs: forward/strafe relative to where the bot looks */
    float lookHeading = heading_from_yaw(b->yaw);
    if (moving) {
        float rel = wrap_pi(steerHeading - lookHeading);
        float fwd = cosf(rel), side = sinf(rel);
        b->levels[BC2_EiaThrottle] = fmaxf(-1, fminf(1, fwd));
        /* strafe +1 moved the captured soldier towards -right; right = (fz, -fx) of the forward vector */
        b->levels[BC2_EiaStrafe] = fmaxf(-1, fminf(1, -side));
        int clearRun = steerAct == STEER_FREE && !b->inOn && !b->crouched && !b->swimHave &&
                       now >= b->vaultUntil && now >= b->recoverUntil && b->eqState == EQ_IDLE;
        if (clearRun && maneuver!=ESCORT && !engaging && remaining > 12 && fabsf(rel) < 0.45f && now - b->lastVisible > 2)
            b->levels[BC2_EiaSprint] = 1;
        if (now < b->vaultUntil) { b->levels[BC2_EiaThrottle] = 1; b->levels[BC2_EiaStrafe] = 0; }
        if (clearRun && maneuver!=ESCORT && fwd > 0.85f && now < b->rushUntil) b->levels[BC2_EiaSprint] = 1;
        if (clearRun && (rushJob || (assault && remaining>8 && maneuver!=ESCORT && !urgent)) && fabsf(rel) < 0.6f && (!engaging || tdist > 35) && b->eqState == EQ_IDLE) b->levels[BC2_EiaSprint] = 1;
    }
    if(maneuver==ESCORT && !seekingCover && dist2d(b->pos,b->tac.trail)<2.5f){
        b->levels[BC2_EiaThrottle]*=0.5f; b->levels[BC2_EiaStrafe]*=0.5f;
    }
    if (now < b->recoverUntil) {
        b->levels[BC2_EiaStrafe] = b->recoverStrafe;
        b->levels[BC2_EiaThrottle] = b->recoverBack ? -0.8f : 0.3f;
        b->levels[BC2_EiaSprint] = 0;
        /* Recovery strafes on clear ground. Vaulting is gated by current geometry. */
    }

    /* equipment owns the trigger while it is out */
    guard_gl(b,now,arming || defuseRun || repairing || seekingAmmo || b->reviveP || b->swimHave ||
             urgent || !tgt || mcomThreat || b->atOn || b->knifeLeft || tdist<16,yawErr,fabsf(wantPitch-b->pitch));
    int rocketActive=b->rocketTarget && b->eqSelect==BC2_EiaGrenadeLauncher &&
        (b->eqState==EQ_SELECTING || b->eqState==EQ_USING);
    if(rocketActive){
        float eyeAT[3]={b->pos[0],b->pos[1]+eye_height(b),b->pos[2]};
        if(!b->atOn || b->atVeh!=b->rocketTarget || guardUse || b->knifeLeft || now<b->vaultUntil ||
           (now-b->eqAt>.65 && (yawErr>.06f || fabsf(wantPitch-b->pitch)>.08f)) ||
           !los_clear(eyeAT,b->atPt,5) || friendly_in_line(b,eyeAT,b->atPt)){
            b->eqState=EQ_RETURNING;b->eqAt=now;b->glAt=now+.8;b->rocketTarget=0;
            eng_soldier_set_weapon(b->soldier,b->combatSlot);
        }
    }
    int eqBusy = eq_update(b, now);
    if(rocketActive && b->rocketTarget && b->levels[BC2_EiaFire]>0 && b->eqState==EQ_USING &&
       now-b->eqAt<.12 && b->lastRocketLog+1<now){
        rt_log("combat: %s anti-vehicle trigger %s at %.0f m lead %.1f m",b->name,b->atTank?"tank":b->atHeli?"heli":b->atLight?"light":"armour",dist3(b->pos,b->atPt),dist2d(b->atPrev,b->atPt));
        b->lastRocketLog=now;
    }
    if(b->eqState!=EQ_SELECTING && b->eqState!=EQ_USING)b->rocketTarget=0;
    if(b->eqState!=EQ_SELECTING && b->eqState!=EQ_USING) b->tac.breach=0;
    /* the primary weapon in hand whenever no gadget is in use (1.6): a repair tool, launcher or pistol left out after a
       gadget, a vehicle or a respawn is put away */
    if (!eqBusy && b->soldier && now > b->wpnCheckAt) {
        b->wpnCheckAt = now + (engaging ? 0.15 : 0.5);
        int w = eng_soldier_weapon(b->soldier);
        if (w>=0 && w!=b->combatSlot) { if (!b->wpnOffSince) b->wpnOffSince = now; } else b->wpnOffSince = 0;
        if (b->wpnOffSince && now - b->wpnOffSince > (engaging ? 0.1 : 0.9)) {   /* an enemy in sight: the gun out at once */
            int ok = eng_soldier_set_weapon(b->soldier, b->combatSlot); b->wpnOffSince = 0;
            static int wl; if (wl++ < 12) rt_log("bot %s: switched from slot %d to combat slot %d%s", b->name, w,b->combatSlot, ok ? "" : " (refused)");
        }
    }

    /* anti-vehicle fire */
    if (b->atOn && b->knifeLeft<=0 && now>=b->grenadeHold && now>=b->vaultUntil) {
        b->levels[BC2_EiaSprint] = 0;
        if ((b->hasAT && b->rockets > 0) || b->atGL) {
            /* stand to shoot - 1.8.3: only for the shot itself (launcher ready); while it reloads the bot keeps going */
            if (!moving || (dist2d(b->pos, b->atPt) < 90 && now > b->glAt - 0.8)) { b->levels[BC2_EiaThrottle] = 0; b->levels[BC2_EiaStrafe] = 0; }
            float atTol = fminf(0.04f, 0.008f + 1.5f / fmaxf(20.0f, dist3(b->pos, b->atPt)));
            if (!eqBusy && yawErr < atTol && fabsf(wantPitch - b->pitch) < atTol * 1.5f && now > b->glAt) {
                if (eq_start(b, now, BC2_EiaGrenadeLauncher, b->atGL ? 0.15 : 0.25, 0, 0, b->atGL ? BC2_EiaGrenadeLauncher : BC2_EiaSwitchPrimaryWeapon)) {
                    if (b->atGL) b->glAt = now + randr(4.0f, 6.0f); else { b->glAt = now + 4.0; b->rocketTarget=b->atVeh; }   /* reload, then again */
#ifdef PHX_HARNESS
                    { extern int g_hAT[4]; g_hAT[b->atGL ? 1 : 0]++; }
#endif
                    g_atFired[b->atGL ? 1 : 0]++;
                    static int atLogs; if (atLogs++ < 16) rt_log("combat: %s fires %s at an enemy %s %.0f m away%s", b->name, b->atGL ? "a 40 mm grenade" : "a rocket", b->atHeli ? "helicopter" : "vehicle",
                                                                 dist3(b->pos, b->atPt), !b->atGL && b->rockets == 0 ? " (last rocket)" : "");
                }
                eqBusy = b->eqState != EQ_IDLE;
            }
        } else if (!eqBusy && yawErr < 0.08f) {   /* rifle fire at a low helicopter or a light vehicle's crew */
            if (now < b->burstUntil) b->levels[BC2_EiaFire] = 1;
            else if (now > b->pauseUntil) { b->burstUntil = now + randr(0.3f, 0.7f); b->pauseUntil = b->burstUntil + randr(0.3f, 0.6f); b->levels[BC2_EiaFire] = 1;
#ifdef PHX_HARNESS
                { extern int g_hAT[4]; g_hAT[b->atHeli ? 2 : 3]++; }
#endif
            }
            b->fireTime += dt;
        }
    }

    /* combat */
    if (engaging && !(b->atOn && ((b->hasAT && b->rockets > 0) || b->atGL))) {
        if (now > b->strafeUntil) {
            b->sideProbe=0; b->strafeUntil = now + randr(0.6f, 1.6f); b->strafe = tdist < 50 ? (rt_randf() < 0.5f ? -1.0f : 1.0f) * randr(0.4f, 1.0f) : 0;
            /* 1.6.10: strafe along the route, not away from it - more than 2.5 m off the current leg, the side-step goes back
               towards it; 1.5 m off, never further away (strafe +1 moves to the left of where the bot faces) */
            if (b->pathLen && b->pathIdx < b->pathLen) {
                const float *a = b->pathIdx > 0 ? &b->path[(b->pathIdx - 1) * 3] : b->pathFrom, *c2 = &b->path[b->pathIdx * 3];
                float vx = c2[0] - a[0], vz = c2[2] - a[2], L2 = vx * vx + vz * vz, u = L2 > 1e-4f ? ((b->pos[0] - a[0]) * vx + (b->pos[2] - a[2]) * vz) / L2 : 1;
                u = u < 0 ? 0 : u > 1 ? 1 : u;
                float px = a[0] + vx * u - b->pos[0], pz = a[2] + vz * u - b->pos[2], off = hypotf(px, pz), hf = heading_from_yaw(b->yaw);
                float toLine = -px * cosf(hf) + pz * sinf(hf);   /* > 0: the route line is to the left */
                if (off > 2.5f) b->strafe = (toLine > 0 ? 1.0f : -1.0f) * 0.8f;
                else if (off > 1.5f && b->strafe * toLine < 0) b->strafe = -b->strafe;
            }
        }
        if (!moving && !duck && maneuver!=BOUND_WATCH && maneuver!=ESCORT && !b->tac.breach && !seekingCover && !(tdist>=30 && now-b->targetSince<0.36)) {
            if (b->strafe && now>=b->sideProbe) {
                b->sideProbe=now+0.22;
                float side=heading_from_yaw(b->yaw)+(b->strafe>0?-1.570796f:1.570796f);
                if (!walk_heading(b->pos,side,1.45f))
                    b->strafe=walk_heading(b->pos,side+PI,1.45f)?-b->strafe:0;
            }
            b->levels[BC2_EiaStrafe]=(b->scoped && tdist>85 && !moving && !pressured)?0:b->strafe;
        }
        b->levels[BC2_EiaSprint] = 0;
        int zoom = b->cls == CLS_RECON ? tdist > 12 : tdist > 25;
        if ((zoom || b->scoped) && !eqBusy && !moving) b->levels[BC2_EiaZoom] = 1;   /* aim down sights when standing */
        float tol = atanf(0.55f / fmaxf(tdist, 1.0f)) + 0.03f;
        int ready = now - b->targetSince > reaction_time() && now > b->reloadUntil && b->visible &&
            !duck && now>=b->poseAt && !(b->shelter && b->peeking && moving);
        float eye[3] = {self->position[0], self->position[1] + eye_height(b), self->position[2]};
        float exposed[3]={contact[0],contact[1]+b->sightHeight,contact[2]};
        float alignment=hypotf(yawErr,wantPitch-b->pitch);
        if(ready && !eqBusy && now>=b->checkLineAt){
            b->lineOpen=los_clear(eye,exposed,0.42f);
            b->checkLineAt=now+0.09;
        }
        int clear=ready && b->lineOpen && !friendly_in_line(b,eye,exposed);
        if(!b->visible || eqBusy || alignment>0.14f) b->settleAt=0;
        else if(!b->settleAt) b->settleAt=now;
        int precision=b->scoped && !b->combatSlot && tdist>85;
        if(precision)tol=fminf(tol,.52f/tdist+.0006f);
        int settled=tdist<30 || b->combatSlot==1 || (b->lastShotAt>b->targetSince && now-b->lastShotAt<1.0) ||
            (b->settleAt && now-b->settleAt>=(moving?0.34:0.20));
        /* heavier tools first: rocket (engineer), grenade launcher (assault), hand grenade (everyone) */
        if (eqBusy) { /* equipment is firing */ }
        else if (b->visible && !seekingCover && tdist < 3.0f && now > b->meleeAt) {   /* close: the knife (one hit) */
            press(b, BC2_EiaMeleeAttack); b->meleeAt = now + 1.0; b->burstUntil = 0;
            static int knLogs; if (knLogs++ < 6) rt_log("combat: %s knifes an enemy at %.1f m", b->name, tdist);
        }
        else if (ready && settled && alignment < tol * 1.75f && clear && now>=b->grenadeHold) {
            if (b->hasPistol && eng_soldier_weapon(b->soldier) == 1) {
                if (now >= b->pistolNext && !b->pulse[BC2_EiaFire]) {
                    press(b, BC2_EiaFire);
                    b->lastShotAt = now;
                    trial_fire(b,now,4,tdist,tgt->pointer);
                    b->pistolNext = now + (tdist < 35 ? 0.15 : 0.21)*range_cost(4,tdist);
                }
            } else if (now < b->burstUntil) { b->levels[BC2_EiaFire] = 1; b->fireTime += dt; b->lastShotAt = now; }
            else if (now > b->pauseUntil) {
                float burst, pause;
                switch (b->cls) {
                case CLS_RECON: burst = 0.07f; pause = randr(0.60f, 0.90f); break;
                case CLS_MEDIC: burst = randr(0.4f, 0.9f); pause = randr(0.12f, 0.25f); break;
                default: burst = tdist > 60 ? randr(0.12f, 0.25f) : randr(0.25f, 0.6f); pause = randr(0.10f, 0.26f); break;
                }
                if (tdist>65 && b->cls!=CLS_RECON) {
                    burst=fminf(burst,tdist>100?0.15f:0.24f);
                    pause=fmaxf(pause,0.20f);
                }
                if(tdist>=24 && b->burstPending && b->visible && now>b->burstUntil+0.09) {
                    if(tgt->health>=b->observedHealth-0.1f && b->dryBursts<8) ++b->dryBursts;
                    b->burstPending=0;
                }
                if(tdist>=30 && b->dryBursts>=2 && b->cls!=CLS_RECON) {
                    burst=fminf(burst,0.13f); pause=fmaxf(pause,0.26f);
                }
                if(tdist>=30 && b->cls>=0 && b->cls<4){
                    float adj=range_cost(b->cls,tdist);pause*=adj;
                    if(b->cls!=CLS_RECON)burst/=adj;
                }
                b->burstUntil = now + burst; b->pauseUntil = b->burstUntil + pause;
                b->levels[BC2_EiaFire] = 1; b->lastShotAt = now;
            }
        }
        /* 1.6: never pull the trigger on a gadget slot (repair tool, launcher, kit) outside its own use - gun first */
        if (!eqBusy && b->levels[BC2_EiaFire] && b->soldier) {
            int w = eng_soldier_weapon(b->soldier);
            if (w >= 2) { b->levels[BC2_EiaFire] = 0; b->burstUntil = 0; eng_soldier_set_weapon(b->soldier, 0); b->wpnOffSince = 0;
                static int gl; if (gl++ < 8) rt_log("bot %s: about to shoot with weapon %d (a gadget) - primary out first", b->name, w); }
        }
        if(!eqBusy && b->combatSlot==0 && b->levels[BC2_EiaFire] && now<b->burstUntil)
        {
            b->burstPending=1;
            if(b->cls>=0 && b->cls<4)trial_fire(b,now,b->cls,tdist,tgt->pointer);
        }
        float magSeconds = b->cls == CLS_MEDIC ? 9.0f : b->cls == CLS_RECON ? 0.5f : 2.6f;
        if (!eqBusy && b->combatSlot == 0 && b->fireTime > magSeconds) { press(b, BC2_EiaReload); b->fireTime = 0; b->reloadUntil = now + (b->cls == CLS_MEDIC ? 5.0 : 2.8); b->burstUntil = 0; }
        if(g_cfg.grenades && clear && !eqBusy && !tgt->entry && !defuseRun && !arming &&
           !reviving && !repairing && !b->atOn && !b->tac.breach && !b->knifeLeft &&
           now>b->vaultUntil && now>b->recoverUntil && now>b->reloadUntil &&
           alignment<0.11f && tdist>16 && tdist<35){
            int assault=acp && acp->isObj && !ownObj && !acp->armed && dist2d(contact,acp->pos)<30;
            try_frag(b,now,eye,contact,assault);
        }
    } else {
        b->strafe = 0;
        if (!eqBusy && b->combatSlot == 0 && b->fireTime > 0.8f && now > b->reloadUntil) { press(b, BC2_EiaReload); b->fireTime = 0; b->reloadUntil = now + 2.8; }
    }
    if (reviving) {
        b->levels[BC2_EiaThrottle]=b->levels[BC2_EiaStrafe]=b->levels[BC2_EiaSprint]=0;
    }
    if(now<b->grenadeHold){
        b->levels[BC2_EiaFire]=b->levels[BC2_EiaZoom]=b->levels[BC2_EiaSprint]=0;
        b->levels[BC2_EiaThrottle]=b->levels[BC2_EiaStrafe]=0;
    }
    /* Never let ordinary burst input activate a stale gadget during a swap. */
    if (b->levels[BC2_EiaFire]>0 && b->eqState!=EQ_USING) {
        int held=eng_soldier_weapon(b->soldier);
        if (held!=b->combatSlot || (held==0 && b->flame && (!engaging || tdist>12 || b->atOn || (tgt && tgt->entry))))
            b->levels[BC2_EiaFire]=0;
    }
}

static int g_physStep = 1, g_moveStrategy = 1;
static int now_unpin(const Bot *b) { return rt_now() < b->unpinUntil; }
static void push_input(Bot *b, float dt, uint32_t soldier)
{
    void *input = g_inputs[b->inputSlot]; unsigned char *st = g_staging[b - g_bots];
    for (int a = 0; a < BC2_EiaUndefined; a++) {
        float v = b->levels[a];
        if (b->pulse[a] > 0) { v = b->pulse[a] == 2 ? 1.0f : 0.0f; b->pulse[a]--; }   /* one tick down, one tick up */
        eng_state_set_level(st, a, v);
    }
    eng_state_set_dt(st, dt > 0 && dt < 0.2f ? dt : 1.0f / 30);
    float yaw = b->yaw, pitch = b->pitch;
    memcpy(st + ST_YAW, &yaw, 4); memcpy(st + ST_PITCH, &pitch, 4);
    /* The native AI stamps every input with the simulation frame number; the soldier's movement code
       ignores throttle/strafe from an input whose frame is stale (0.6 bots stood still because of this). */
    uint32_t tick = eng_game_tick(); memcpy(st + ST_TICK, &tick, 4);
    eng_input_push(input, st);
    if (soldier) eng_soldier_set_aiming(soldier, yaw, pitch);
    /* BC2 only walks a soldier when a network input frame arrives for it (ServerConnection -> soldier
       vt+0x110). AI players have no connection, so their throttle never moved them (0.6/0.6.1).
       Phoenix runs that same step: movement input, then the character physics step. */
    if (soldier && g_cfg.moveStep) {
        static int logged, failed, fastTotal;
        float stepDt = dt > 0 && dt < 0.2f ? dt : 1.0f / 30;
        /* 0.6.3-0.7.1 stopped Phoenix's physics step when a bot moved > 6.5 m/s for a while ("the server
           steps them itself"). Live 0.7.1 tripped it from a bot riding a vehicle, after which no bot walked
           properly. The step is confirmed needed on this server, so speed is only logged now. */
        if (b->stepPrevValid) {
            float v = dist2d(b->pos, b->stepPrev) / stepDt;
            static unsigned sprintSamples;
            if (sprintSamples < 5 && !b->vehRole && b->levels[BC2_EiaSprint] > 0.5f && v > 4.5f && v < 8.5f) {
                ++sprintSamples; rt_log("sprint: %s on foot at %.1f m/s", b->name, v);
            }
            if (v > 8.0f && v < 40 && b->levels[BC2_EiaSprint] < 0.5f) {
                if (++b->fastTicks == 90 && fastTotal++ < 3) rt_log("move: %s moved %.1f m/s for 3 s on foot (riding something?) - physics step kept", b->name, v);
            } else b->fastTicks = 0;
        }
        memcpy(b->stepPrev, b->pos, 12); b->stepPrevValid = 1;
        /* How the character is driven. 1: player-input mode (AI flag cleared, throttle/strafe drive it).
           2: AI mode driven by velocity, the way the single-player AI moves its soldiers.
           Phoenix starts with 1 and switches to 2 if bots that try to walk do not move. */
        {   static int modeLogged, modeFailed, fails, wins, announced;
            float speed = b->levels[BC2_EiaSprint] > 0.5f ? 6.3f : 3.5f;
            float thr = b->levels[BC2_EiaThrottle], str = b->levels[BC2_EiaStrafe];
            if (now_unpin(b)) {
                /* unpin: velocity-driven for a moment - a hop up and away from what holds the bot */
                float vx = sinf(b->unpinHeading) * 4.5f, vz = cosf(b->unpinHeading) * 4.5f;
                eng_character_ai_mode(soldier);
                if (b->unpinKick) { b->unpinKick = 0; eng_character_push(soldier, vx, 3.0f, vz); }
                else eng_character_drive_velocity(soldier, vx, vz);
            } else if (g_moveStrategy == 1 && b->levels[BC2_EiaSprint] <= 0.5f) {
                int m = eng_character_player_mode(soldier);
                if (m == 1 && modeLogged < 3) { modeLogged++; rt_log("move: %s character switched from AI-velocity mode to player-input mode", b->name); }
                if (m == 0 && modeFailed < 3) { modeFailed++; rt_log("move: %s character mode could not be switched (unknown layout or AI rigid body)", b->name); }
            } else {
                float h = -b->yaw, fx = sinf(h), fz = cosf(h);
                float vx = (fx * thr - fz * str) * speed, vz = (fz * thr + fx * str) * speed;
                eng_character_ai_mode(soldier);
                if (!eng_character_drive_velocity(soldier, vx, vz) && modeFailed < 6) { modeFailed++; rt_log("move: %s velocity could not be written", b->name); }
            }
            /* did trying to walk move the bot? */
            if (fabsf(thr) + fabsf(str) > 0.5f) {
                if (b->tryTime <= 0) memcpy(b->tryStart, b->pos, 12);
                b->tryTime += stepDt;
                if (b->tryTime > 5) {
                    float moved = dist2d(b->pos, b->tryStart); b->tryTime = 0;
                    if (moved < 0.75f) fails++; else wins++;
                    if (wins >= 3 && !(announced & g_moveStrategy)) { announced |= g_moveStrategy; rt_log("move: bots are walking (%s)", g_moveStrategy == 1 ? "player-input mode" : "AI velocity mode"); }
                    if (fails >= 4 && wins == 0) {
                        if (g_moveStrategy == 1) { g_moveStrategy = 2; fails = 0; rt_log("move: player-input mode did not move the bots - switching to AI velocity mode"); }
                        else if (fails == 4) { char dbg[400]; eng_debug_character(soldier, dbg, sizeof dbg); rt_log("move: AI velocity mode did not move the bots either - %s", dbg); }
                    }
                }
            } else b->tryTime = 0;
        }
        int r = eng_soldier_move_step(soldier, b->player, input, stepDt, g_physStep);
        if (r && logged < 3) { logged++; rt_log("move: %s soldier %08x stepped (%s)", b->name, soldier, r == 2 ? "movement input + character physics step" : "movement input only"); }
        if (!r && failed < 5) { failed++; rt_log("move: %s soldier %08x - entry/physics layout not recognised, movement step skipped", b->name, soldier); }
    }
}

/* ---------------------------------------------------------------- tick */
/* bot damage to human players (BotDamage, default 1.2): when a human loses health while a bot is shooting at them, the
   loss is scaled up by writing the soldier's health (a hit that would kill anyway is left to the game, so kills are
   still credited by the game itself) */
static void damage_boost(double now)
{
    static uint32_t who[64]; static float last[64];
    if (g_cfg.botDamage <= 1.001f && g_cfg.botDamage >= 0.999f) return;
    for (int i = 0; i < g_world.obs.count && i < 64; i++) {
        const BC2ObservedPlayer *p = &g_world.obs.players[i];
        if (p->isAI || !p->soldierValid || p->entry || !p->controllable) { who[i] = 0; continue; }
        if (who[i] != p->pointer) { who[i] = p->pointer; last[i] = p->health; continue; }
        float h = p->health, lost = last[i] - h;
        if (lost > 0.5f && h > 0) {
            int byBot = 0;
            for (int k = 0; k < MAX_BOTS && !byBot; k++) { const Bot *b = &g_bots[k];
                if (b->used && b->team != (int)p->team && ((b->target == p->pointer && now - b->lastShotAt < 0.3) || (b->tTgtRef == p->pointer && now < b->engageUntil))) byBot = 1; }
            if (byBot) {
                float nh = h - lost * (g_cfg.botDamage - 1.0f);
                if (nh > 1.0f && nh < h) { uint32_t bits; memcpy(&bits, &nh, 4); if (eng_write32(p->controllable + 0x34, bits)) h = nh; }
            }
        }
        last[i] = h;
    }
}
/* 1.5.1: what a human is next to / using: ServerPlayer::update (humans only) keeps the interaction in reach at +0xC98
   (weak reference: [[+0xC98]] - 4) and flags a finished arm (+0xCA4) or defuse (+0xCA5). Logged, and an M-COM Phoenix
   does not know yet starts a new search for them. */
static void human_interactions(double now)
{
    static uint32_t lastEnt[64]; static uint8_t lastArm[64], lastDis[64];
    for (int i = 0; i < g_world.obs.count && i < 64; i++) {
        const BC2ObservedPlayer *p = &g_world.obs.players[i];
        if (p->isAI || !p->soldierValid) { lastEnt[i] = 0; continue; }
        uint32_t w = 0, t = 0, ent = 0, vt = 0; uint8_t arm = 0, dis = 0;
        if (eng_u32(p->pointer + 0xc98, &w) && eng_ptr(w) && eng_u32(w, &t) && eng_ptr(t)) { ent = t - 4; if (!eng_u32(ent, &vt) || vt != RB(VA_INTERACTION_VT)) ent = 0; }
        eng_read(p->pointer + 0xca4, &arm, 1); eng_read(p->pointer + 0xca5, &dis, 1);
        if (ent && ent != lastEnt[i]) {
            uint32_t data = 0; int32_t type = 0, team = 0; float pos[3] = {0, 0, 0};
            eng_u32(ent + 0x0c, &data); if (eng_ptr(data)) { eng_read(data + 172, &type, 4); eng_read(data + 160, &team, 4); }
            eng_entity_position(ent, pos);
            int known = 0; for (int f = 0; f < g_world.cpCount; f++) for (int j = 0; j < g_world.cps[f].objN; j++) if (g_world.cps[f].objEnt[j] == ent) known = 1;
            static int hl; if (hl++ < 40) rt_log("objectives: a human (team %d) is at interaction 0x%08lx type %d team %d at (%.1f, %.1f, %.1f)%s", (int)p->team, (unsigned long)ent, type, team, pos[0], pos[1], pos[2],
                                                 known ? "" : " - not one Phoenix knows: searching again");
            if (!known && (type == 2 || type == 3) && (g_world.mode == MODE_RUSH || g_world.mode == MODE_SQRUSH)) { g_world.cpCount = 0; }
        }
        if (arm && !lastArm[i]) rt_log("objectives: a human (team %d) ARMED an M-COM (interaction 0x%08lx)", (int)p->team, (unsigned long)ent);
        if (dis && !lastDis[i]) rt_log("objectives: a human (team %d) DEFUSED an M-COM (interaction 0x%08lx)", (int)p->team, (unsigned long)ent);
        lastEnt[i] = ent; lastArm[i] = arm; lastDis[i] = dis;
    }
}
static void bot_died(Bot *b, double now)
{
    if (b->state != BS_ALIVE) return;
    cancel_foot_entry(b);
    b->rtOn = 0;
    b->rtPickAt = 0;
    rt_log("bot %s: died (life %d, %.0f s)", b->name, b->lives, now - b->stateSince);
    if (!b->vehSince && now - g_world.levelSince > 10) learn_death(b->pos);
    if (b->owOn && dist2d(b->pos, b->owSpot) < 3) learn_spot_result(b->owSpot, 0, 0, 1);
    if (b->lspot >= 0) b->lspot = -1;
    if (g_turOwner == (int)(b - g_bots)) turret_release(b);
}
/* 1.6.10: time spent in bot thinking, vehicle driving and the soldier movement step (seconds, since the last read) */
double g_perfBots[3];
void bots_perf(double *out) { memcpy(out, g_perfBots, sizeof g_perfBots); memset(g_perfBots, 0, sizeof g_perfBots); }
/* The soldier must exist before BC2 accepts a seat entry. Only fill a
   weapon seat with a live friendly driver and let normal vehicle AI adopt it. */
static void deploy_to_gunner_seat(Bot *b)
{
    if(!g_cfg.vehicles || b->crewBoard || !b->soldier)return;
    for(int priority=0;priority<2;priority++){
        for(int i=0;i<g_world.vehCount;i++){
            const VehicleInfo *v=&g_world.veh[i];
            int guns=priority?(v->kind==VK_GROUND && v->seats>1 && veh_armoured(v->name)?1:0):
                   (g_cfg.helicopters?air_guns(v):0);
            if(!guns)continue;
            uint32_t driver=eng_vehicle_occupant(v->entity,0);
            if(!driver || eng_player_controlled(driver)!=v->entity || player_team(driver)!=b->team)continue;
            for(int seat=1;seat<=guns;seat++){
                if(eng_vehicle_occupant(v->entity,seat))continue;
                if(eng_enter_vehicle(b->player,v->entity,seat)){
                    if(eng_vehicle_occupant(v->entity,seat)==b->player){
                        release_walkers(v->entity,seat,rt_now());
                        rt_log("crew spawn: %s team %d joined %s gunner seat %d",b->name,b->team,v->name,seat);
                    }
                    return;
                }
            }
        }
    }
}
static int command_player(const BC2ObservedPlayer *p)
{
    return !p->isAI && p->inGame && p->team>=1 && p->team<=4;
}
void bots_chat_command(uint32_t player,unsigned id,const char *text,double now)
{
    int index=world_find_player(player,id);
    if (index<0 || !command_player(&g_world.obs.players[index])) return;
    const BC2ObservedPlayer *p=&g_world.obs.players[index];
    if (!_stricmp(text,"!ride") || !_stricmp(text,"Need a ride")) {
        request_pickup(p,0,now);return;
    }
    if (_strnicmp(text,"!order ",7) || !text[7]) return;
    for (int f=0;f<g_world.cpCount;++f) {
        const CapturePoint *cp=&g_world.cps[f];
        const char *label=cp->isObj && !strncmp(cp->name,"M-COM ",6)?cp->name+6:cp->name;
        if (cp_capturable(cp) && !_stricmp(text+7,label)) {issue_objective(p,f,now);return;}
    }
}
static float aim_error(const float *eye,const float *direction,const float *point,float height)
{
    float dx=point[0]-eye[0],dy=point[1]+height-eye[1],dz=point[2]-eye[2];
    float along=dx*direction[0]+dy*direction[1]+dz*direction[2];
    if (along<=1) return 1;
    return fmaxf(0,(dx*dx+dy*dy+dz*dz)/(along*along)-1);
}
static void read_order_buttons(double now)
{
    static uint32_t previousOwner[64],previousLevel;
    static unsigned char held[64];
    if (previousLevel!=g_world.levelSerial) {memset(held,0,sizeof held);previousLevel=g_world.levelSerial;}
    for (int i=0;i<g_world.obs.count;++i) {
        const BC2ObservedPlayer *p=&g_world.obs.players[i];
        if (!command_player(p) || p->id>=64 || !p->inputValid) continue;
        int down=bc2_observed_action(p,BC2_EiaOrder)>0.5f;
        int edge=down && (!held[p->id] || previousOwner[p->id]!=p->pointer);
        previousOwner[p->id]=p->pointer;held[p->id]=(unsigned char)down;
        if (!edge || p->entry || !p->soldierValid || !p->transformValid || p->health<=0) continue;
        float yaw,pitch;
        if (!eng_read(p->state+ST_YAW,&yaw,4) || !eng_read(p->state+ST_PITCH,&pitch,4) ||
            !isfinite(yaw) || !isfinite(pitch)) continue;
        float h=heading_from_yaw(yaw),elevation=pitch*g_cfg.pitchSign;
        float dir[3]={sinf(h)*cosf(elevation),sinf(elevation),cosf(h)*cosf(elevation)};
        float eye[3]={p->position[0],p->position[1]+1.55f,p->position[2]};
        int flag=-1;uint32_t vehicle=0;float error=0.0049f;
        for (int f=0;f<g_world.cpCount;++f) {
            const CapturePoint *cp=&g_world.cps[f];
            float e=aim_error(eye,dir,cp->pos,2);
            if (cp_capturable(cp) && e<error) {error=e;flag=f;}
        }
        for (int k=0;k<g_world.vehCount;++k) {
            const VehicleInfo *v=&g_world.veh[k];
            if (!transport(v) || dist3(eye,v->pos)>38 || !spare_seat(v,p->pointer)) continue;
            uint32_t driver=eng_vehicle_occupant(v->entity,0);
            if (!driver || player_team(driver)!=(int)p->team) continue;
            float e=aim_error(eye,dir,v->pos,1.5f);
            if (e<error && veh_los(eye,v->pos,3)) {error=e;vehicle=v->entity;}
        }
        /* Aiming directly at a soldier is a spot or a soldier request. */
        for (int k=0;k<g_world.obs.count;++k) {
            const BC2ObservedPlayer *t=&g_world.obs.players[k];
            if (t->pointer==p->pointer || t->entry || !t->transformValid || t->health<=0) continue;
            if (aim_error(eye,dir,t->position,1.4f)<error && los_clear(eye,t->position,2)) {
                flag=-1;vehicle=0;break;
            }
        }
        if (vehicle) request_pickup(p,vehicle,now);
        else if (flag>=0) issue_objective(p,flag,now);
    }
}
static void enforce_health_limit(void)
{
    if (g_cfg.hardcore) {
        for (int i=0;i<g_world.obs.count;i++) {
            BC2ObservedPlayer *p=&g_world.obs.players[i];
            if (!p->soldierValid || p->health<=60) continue;
            float hp=60; uint32_t bits;
            memcpy(&bits,&hp,sizeof bits);
            if (eng_write32(p->controllable+0x34,bits)) {
                static unsigned samples;
                if (g_cfg.verbose && samples<8) {
                    float actual;
                    if (eng_read(p->controllable+0x34,&actual,sizeof actual)) {
                        rt_log("Hardcore readback: soldier %u %.1f -> %.1f",p->id,p->health,actual);
                        samples++;
                    }
                }
                p->health=hp;
            }
        }
    }
}

#ifdef PHX_HARNESS
int issue_regression(void)
{
    extern void mock_issue_roster(void);
    mock_issue_roster();
    enforce_health_limit();
    if (g_world.obs.players[0].health!=100) return 1;
    g_cfg.hardcore=1;
    enforce_health_limit();
    for (int i=0;i<4;i++) {
        const BC2ObservedPlayer *p=&g_world.obs.players[i];
        float hp;
        if (!eng_read(p->controllable+0x34,&hp,4) || hp!=p->health ||
            hp!=(i==2?31:i==3?0:60)) return 2;
    }
    Bot *b=&g_bots[0], *mate=&g_bots[1];
    b->team=mate->team=1;
    b->player=100;
    if (downed_teammate(b,35)!=&g_world.obs.players[3]) return 3;
    strcpy(g_cfg.primaryLimits,"NAM_Flamet:1, BU_rif_F2000:0");
    if (!flame_primary("NAM_Flamethower_M1") || primary_weight(b,"NAM_Flamethower_M1",1)<=0) return 4;
    mate->used=1;
    strcpy(mate->primaryFamily,"NAM_Flamethower_M1");
    if (primary_weight(b,"NAM_Flamethower_M1",1)!=0) return 5;
    mate->team=2;
    if (primary_weight(b,"NAM_Flamethower_M1",1)<=0) return 6;
    KitInfo kit={0};
    kit.cls=CLS_ASSAULT;
    kit.choiceCount=4;
    strcpy(kit.choices[0].name,"BU_rif_G3_Assault");
    strcpy(kit.choices[1].name,"BU_rif_F2000");
    strcpy(kit.choices[2].name,"US_rgl_XM8");
    strcpy(kit.choices[3].name,"C4");
    kit.choices[3].slot=2;
    PhxPair pairs[17];
    const UnlockChoice *picked[17];
    for (int i=0;i<100;i++) {
        int count;
        pick_unlocks(b,&kit,pairs,17,picked,&count);
        if (count!=1 || picked[0]!=&kit.choices[2]) return 7;
    }
    extern uint32_t mock_issue_kit(uint32_t *,const char *,const char *,const char *);
    strcpy(kit.choices[3].name,"NAM_At_mine");
    int selected;
    pick_unlocks(b,&kit,pairs,17,picked,&selected);
    if (selected!=1 || picked[0]!=&kit.choices[2]) return 14;
    b->soldier=mock_issue_kit(&b->player,"NAM_Flamethower_M1","C4","MotionSensor");
    inspect_inventory(b,1);
    if (!b->canSense || !b->flame || b->hasGL || b->hasAT || !b->hasPistol) return 8;
    if (!eq_start(b,1,BC2_EiaDynamicGadget1,.6,1,.18f,BC2_EiaSwitchPrimaryWeapon)) return 9;
    eq_update(b,1.81);
    eq_update(b,1.9);
    if (!b->levels[BC2_EiaFire] || eng_soldier_weapon(b->soldier)!=5) return 10;
    eng_soldier_set_weapon(b->soldier,2);
    eq_update(b,2);
    if (b->levels[BC2_EiaFire]) return 11;
    b->soldier=mock_issue_kit(&b->player,"US_rgl_XM8","US_rgl_XM320","Ammobox");
    inspect_inventory(b,3);
    if (!b->hasGL || b->rockets!=1 || b->canSense || b->flame) return 12;
    b->soldier=mock_issue_kit(&b->player,"M60","Defibrillator","MedKit");
    inspect_inventory(b,4);
    if (!b->canRevive || b->hasGL) return 13;
    puts("HP, downed teammate, caps, bans, Assault kit, live slots, sensor trigger and swap cancellation passed.");
    return 0;
}
#endif
#ifdef PHX_HARNESS
int playlist_capacity_test(void)
{
    g_cfg.botsPerTeam=15; g_cfg.fillToPerTeam=0;
    g_world.teamCount=2; g_world.mode=MODE_SQRUSH;
    if(wanted_on_team(1)!=3 || wanted_on_team(2)!=4 || wanted_on_team(3)!=0) return 1;
    g_world.humans[2]=1;
    if(wanted_on_team(1)!=4 || wanted_on_team(2)!=3) return 2;
    g_world.mode=MODE_SQDM;
    if(wanted_on_team(1)!=4 || wanted_on_team(3)!=0) return 3;
    g_world.teamCount=4;
    if(wanted_on_team(4)!=4 || wanted_on_team(2)!=3) return 4;
    g_world.humans[2]=0;
    if(wanted_on_team(1)!=3) return 5;
    g_world.teamCount=2;g_world.mode=MODE_RUSH;
    if(wanted_on_team(1)!=15 || wanted_on_team(3)!=0) return 6;
    puts("Squad playlist capacity, human seats and return to Rush passed.");
    return 0;
}
#endif
void bots_tick(double now, float dt)
{
    if (g_stopping || !g_world.obsReady || !g_world.manager) return;
    mark_load();mark_save(now,0);
    { static int tried; if (!tried && g_cfg.keepPlayers) { tried = 1; g_keepOn = eng_keep_ai_players(1);
        rt_log(g_keepOn ? "players: dead bots keep their player and redeploy (KeepBotPlayers=1) - no \"switched teams\" messages, scores add up"
                        : "players: could not find the AI-player deletion in onKilled - every bot life is a new player (as before 1.5)"); } }
    { static int silenced; if (!silenced) { silenced = 1;
        rt_log(eng_silence_spawn_assert() ? "spawn: 'AI already spawned from the spawnPoint' assert set to Ignore Always (no more dialogs)"
                                          : "spawn: could not find the spawn-point assert - the dialog may still appear (press Ignore Always)"); } }
    int levelReady = g_world.spawnCount > 0 && g_world.kitCount[1] > 0 && g_world.kitCount[2] > 0 && now - g_world.levelSince > 3;
    if(g_cfg.vehicles && g_world.vehCount) sample_traffic(now);
    roster_balance(now);
    announce_nearby_bags(now);
    {   /* scoreboard hunt (1.5): the ghosted player fields of the first human seen, next to a live bot's */
        static int humanDiag; static double diagAt;
        if (humanDiag < 1 && now > diagAt) { diagAt = now + 5;
            uint32_t hp = 0, bp = 0; const char *bn = "";
            for (int i = 0; i < g_world.obs.count; i++) if (!g_world.obs.players[i].isAI && g_world.obs.players[i].soldierValid) { hp = g_world.obs.players[i].pointer; break; }
            for (int i = 0; i < MAX_BOTS && hp; i++) if (g_bots[i].used && g_bots[i].state == BS_ALIVE && g_bots[i].player) { bp = g_bots[i].player; bn = g_bots[i].name; break; }
            if (hp && bp) { humanDiag++; ghost_fields(hp, "human", 0); ghost_fields(bp, bn, 1); }
        } }
    read_order_buttons(now);
    director_update(now);
    learn_tick(now);
    indoor_tick();
    { static double lhAt; if (now > lhAt) { lhAt = now + 0.5; learn_humans(now); human_interactions(now); } }
    enforce_health_limit();
    damage_boost(now);
    { static double vhAt; if (now > vhAt) { vhAt = now + 1.0;   /* full health of each vehicle (for repairs) */
        for (int i = 0; i < g_world.vehCount; i++) { VehicleInfo nv; if (world_vehicle_read(g_world.veh[i].entity, &nv)) veh_max_health(&nv); } } }
    { static double reachAt; if (now > reachAt) { reachAt = now + 1.0; reach_learn(now); } }
    /* flags are where walls get blown open: re-probe a patch around one flag every 8 s */
    { static double rpAt; static int rpFlag;
      if (now > rpAt && g_world.cpCount) { rpAt = now + 8.0; rpFlag = (rpFlag + 1) % g_world.cpCount;
        const CapturePoint *cp = &g_world.cps[rpFlag]; float a = randr(0, TWO_PI), r = randr(0, 25);
        float p[3] = {cp->pos[0] + cosf(a) * r, cp->pos[1], cp->pos[2] + sinf(a) * r}; navg_reprobe(p, 10.0f); } }
    for (int i = 0; i < MAX_BOTS; i++) {
        Bot *b = &g_bots[i];
        if (!b->used) continue;
        int idx = b->player ? world_find_player(b->player, b->id) : -1;
        const BC2ObservedPlayer *self = idx >= 0 ? &g_world.obs.players[idx] : NULL;
        if (b->player && (!self || !self->isAI)) {
            eng_release_bot_score(&b->score);
            /* the engine deleted it: the soldier died (or the round ended) */
            bot_died(b, now);
            b->player = b->id = b->soldier = 0; b->state = BS_WAIT; b->stateSince = now;
            b->nextAt = now + g_cfg.respawnDelay + randr(0, 2.5f);
            b->haveGoal = 0; b->goalCp = -1; b->pathLen = 0; b->target = 0;
            if (bots_on_team(b->team) > wanted_on_team(b->team)) { rt_log("roster: %s retires", b->name); b->used = 0; }
            continue;
        }
        if ((g_world.mode==MODE_SQRUSH || g_world.mode==MODE_SQDM) &&
            b->state==BS_DEPLOYING && self && !self->soldierValid && !self->controllable &&
            bots_on_team(b->team)>wanted_on_team(b->team)) {
            remove_player(b,"smaller playlist"); b->used=0; continue;
        }
        switch (b->state) {
        case BS_WAIT:
            if (!levelReady || now < b->nextAt || now < g_nextCreate) break;
            /* When BC2 deletes a player on death, it offers the lowest free slot
               to the next joiner. Let its previous owner take that turn even
               when another bot finishes its respawn delay first. */
            {
                int slot=eng_next_player_slot(g_world.manager), claimed=0;
                for (int j=0; slot>=0 && j<MAX_BOTS; ++j) {
                    Bot *owner=&g_bots[j];
                    if (owner!=b && owner->used && owner->homeSlotPlusOne==slot+1 &&
                        (!owner->player || world_find_player(owner->player,owner->id)<0)) {
                        claimed=1; break;
                    }
                }
                if (claimed || slot<0) break;
            }
            g_nextCreate = now + 0.25;
            if (!create_life(b, now)) { b->nextAt = now + 5; break; }
            break;
        case BS_DEPLOYING:
            if (self && self->soldierValid && self->transformValid) {
                if (b->newLife && !b->deployTries && self->health > 0 &&
                    now < b->nextAt && dist3(b->pos, self->position) < 4) {
                    bot_chat(b, now, CHAT_REVIVE, NULL);
                    b->newLife = 0;
                }
                b->state = BS_ALIVE; b->stateSince = now; b->soldier = self->controllable; b->lastSeenAlive = now;
                b->inChain=NULL;b->inOn=b->inIdx=0;b->inBanUntil=0;b->target = 0; b->haveGoal = 0; b->stuckCount = 0; b->fireTime = 0; b->pistolNext = 0;
                b->angleAt=b->exposedAt=b->slopeWait=b->slopeSeen=b->slopeProbe=b->slopeRelease=0;
                memset(&b->tac,0,sizeof b->tac);
                b->shelter=b->peeking=b->duckedForCover=0; b->poseAt=0;
                b->coverUntil=b->coverCheckAt=b->hurtUntil=0; b->previousHealth=self->health; b->pitch = 0;
                b->thanking = b->supplyKind = 0; b->lastBag = 0;
                b->eqState = EQ_IDLE; b->reviveP = 0; b->knifeLeft = 0; b->detourUntil = 0; b->pgAt = 0;
                b->aDist = 1e30f; b->aProgressAt = now; b->aArrivedAt = 0; b->goalCp = -1; b->owOn = 0; b->viaOn = 0; b->lspot = -1; b->owCounted = 0;
                b->vaultUntil = b->crouchUntil = b->unpinUntil = 0; b->crouched = 0; b->frozenSince = 0; b->unpinTries = 0; b->skyCount = 0; b->skyY = self->position[1]; b->giveUps = 0; if (!b->crewBoard) b->lastVeh = 0;
                b->identityCheckAt = now+2; b->tankStillAt = b->tankOrderUntil = 0;
                b->ridePlayer=b->ridingPlayer=0; b->vehicle = 0; b->vehRole = 0; b->vehSince = 0; b->vehCheckAt = now + randr(2, 6);
                posts[b-g_bots]=(RushPost){0};lightJams[b-g_bots].vehicle=0;
                footWatch[b-g_bots].steps=0; b->grenadeHold=b->fragProbe=0;
                b->grenadeAt = now + randr(6, 20); b->glAt = now + (b->cls==CLS_ENGINEER ? .7 : randr(5, 15)); b->atUntil=0;b->atVeh=0;b->rocketTarget=0; b->gadgetAt = now + randr(10, 30);
                memset(b->heldUntil, 0, sizeof b->heldUntil);
                b->yaw = yaw_from_heading(atan2f(self->forward[0], self->forward[2]));
                memcpy(b->progressPos, self->position, 12); b->progressAt = now;
                rt_log("bot %s: deployed as %s on team %d at (%.1f, %.1f, %.1f)%s", b->name, cls_name(b->cls), b->team,
                       self->position[0], self->position[1], self->position[2], b->retainedLife ? " (same player)" : "");
                if (b->retainedLife && g_keepOn && !g_keepWins++) rt_log("players: a kept bot player redeployed - bots stay the same players all round");
                b->ammoWeapon = 0;
                b->armStart=b->useAt=b->rushUntilJob=b->armBlockUntil=0;b->useTarget=0;b->rockets=0; b->inventoryAt=0; b->inventoriedLife=0; b->senseAt=0; b->atOn=0; b->routeBag=0;
                if (!self->entry) deploy_to_gunner_seat(b);
                break;
            }
            input_neutral_push(b, dt);
            if (!levelReady || now < b->nextAt) break;
            if (self && self->controllable) { b->nextAt = now + 0.5; break; }   /* soldier still attached (in a vehicle?) */
            if (b->newLife) {   /* a kept player: this life's class and weapons, as a new player would get */
                b->newLife = 0;
                if (rt_randf() < 0.6f) b->cls = life_class(b);
                if (!apply_kit(b)) { remove_player(b, "new kit refused"); b->state = BS_WAIT; b->nextAt = now + 3; break; }
                b->lives++;
            }
            if (b->lives > 1 && g_keepOn && b->deployTries >= 15) {
                /* the kept player does not spawn again: back to a new player per life for this bot */
                remove_player(b, "kept player would not redeploy"); b->state = BS_WAIT; b->nextAt = now + 2;
                if (++g_keepFails >= 4 && !g_keepWins) { g_keepOn = 0; eng_keep_ai_players(0); rt_log("players: kept bot players do not redeploy on this server - back to a new player per life"); }
                break;
            }
            {
                uint32_t sel = 0;
                if (!eng_u32(b->player + PL_SOLDIER_DAT, &sel) || !sel) { if (!apply_kit(b)) { remove_player(b, "kit lost"); b->state = BS_WAIT; b->nextAt = now + 5; break; } }
                uint32_t spawn = choose_spawn(b);
                if (!spawn) { b->nextAt = now + 1.5; if (++b->deployTries % 20 == 0) rt_log("bot %s: no enabled spawn point for team %d yet", b->name, b->team); break; }
                int si = g_lastSpawnIndex;
                if (si >= 0 && si < g_world.spawnCount) spawn_release_ai(g_world.spawns[si].entity);
                int ok = eng_selected_spawn(b->player, spawn);
                if (ok && si >= 0 && si < g_world.spawnCount) { g_spawnBusyEntity[si] = g_world.spawns[si].entity; g_spawnBusyUntil[si] = now + 1.6; }
                b->deployTries++;
                if (g_cfg.verbose || b->deployTries == 3) rt_log("bot %s: deploy try %d at spawn %lu -> %s", b->name, b->deployTries, (unsigned long)spawn, ok ? "accepted" : "refused");
                b->nextAt = now + (ok ? 2.0 : 1.2);
                if (!ok && b->deployTries >= 40) { remove_player(b, "spawn refused 40 times"); b->state = BS_WAIT; b->nextAt = now + 8; }
            }
            break;
        case BS_ALIVE: {
            if (b->persona && b->identityCheckAt && now >= b->identityCheckAt) {
                uint64_t net=0;
                if (eng_read(b->player+0xb0,&net,sizeof net) && net != b->persona) {
                    int ok=eng_set_net_online_id(b->player,(uint32_t)b->persona,(uint32_t)(b->persona>>32),b->name);
                    rt_log("roster: %s replicated persona restore %s after deployment",b->name,ok?"verified":"failed");
                    b->identityCheckAt=0; /* once per life, never churn the client */
                } else b->identityCheckAt=now+5;
            }
            uint32_t veh = b->player ? eng_player_controlled(b->player) : 0;
            if (veh && (veh == self->controllable || eng_vehicle_seats(veh) <= 0)) veh = 0;
            /* only the controlled entity decides (0.7.2 also trusted the seat list and a bot that the game had
               already put back on foot tried to leave a BMD-3 for minutes) */
            if (veh) {
                b->lastSeenAlive = now;
                cancel_foot_entry(b);
                b->rtOn = 0;
                { double tv0 = rt_now(); vehicle_brain(b, now, dt, veh); g_perfBots[1] += rt_now() - tv0; }
                { double tp0 = rt_now(); push_input(b, dt, 0); g_perfBots[2] += rt_now() - tp0; }   /* vehicle controls; no soldier step or aiming */
                break;
            }
            if (b->vehSince) { b->vehRole = VR_NONE; b->vehicle = 0; b->vehSince = 0; if (b->vehCheckAt < now + 6) b->vehCheckAt = now + 6; b->pathLen = 0; }   /* out of the vehicle */
          }
            if (!self->soldierValid || !self->transformValid) {
                /* soldier gone but player kept (1.5: a death with KeepBotPlayers; also round ends): a new life on the same player */
                if (!self->controllable) {
                    bot_died(b, now);
                    b->haveGoal = 0; b->goalCp = -1; b->pathLen = 0; b->pathPending = 0; b->target = 0; b->vehRole = VR_NONE; b->vehicle = 0; b->vehSince = 0;
                    if (bots_on_team(b->team) > wanted_on_team(b->team)) { remove_player(b, "team has enough bots"); rt_log("roster: %s retires", b->name); b->used = 0; break; }
                    b->state = BS_DEPLOYING; b->stateSince = now; b->deployTries = 0; b->nextAt = now + g_cfg.respawnDelay + randr(0, 2.5f); b->newLife = 1; b->retainedLife=1;
                }
                input_neutral_push(b, dt);
                break;
            }
            b->soldier = self->controllable; b->lastSeenAlive = now;
            { double tb0 = rt_now(); brain(b, now, dt, self); watch_travel(b,now); g_perfBots[0] += rt_now() - tb0; }
            if (b->redeploy) {
                b->redeploy = 0;
                const char *what = now - b->frozenSince > 900 ? "stuck in the air" : "pinned in place";
                /* 1.6.6: kill the soldier (the engine's own suicide) and let it respawn as the same player. 1.6.5 removed the
                   player with leaveGame, which only detaches a living soldier: it stayed behind as a ghost (no AI, no damage)
                   and floated off if it was detached mid-hop - 109 of them in one Panama Canal round */
                uint32_t ctl = 0; eng_u32(b->player + PL_CONTROLLED, &ctl);
                if ((!ctl || ctl == b->soldier || eng_vehicle_seats(ctl) <= 0) && eng_soldier_kill(b->soldier)) {
                    rt_log("bot %s: %s at (%.0f, %.0f, %.0f) - killed it to respawn (no soldier left behind)", b->name, what, b->pos[0], b->pos[1], b->pos[2]);
                    b->haveGoal = 0; b->goalCp = -1; b->pathLen = 0; b->target = 0; b->frozenSince = now;
                    input_neutral_push(b, dt);
                    break;
                }
                rt_log("bot %s: %s at (%.0f, %.0f, %.0f) - redeploying it", b->name, what, b->pos[0], b->pos[1], b->pos[2]);
                remove_player(b, "pinned/airborne");
                b->state = BS_WAIT; b->stateSince = now; b->nextAt = now + 1.0; b->haveGoal = 0; b->goalCp = -1; b->pathLen = 0; b->target = 0;
                break;
            }
            { double tp0 = rt_now(); push_input(b, dt, b->soldier); g_perfBots[2] += rt_now() - tp0; }
            break;
        default: break;
        }
    }
}

/* 1.6.6: stopping takes a few ticks. First every living bot soldier on foot is killed (the engine's suicide) and the
   KeepBotPlayers patch is taken off, so the engine itself removes those AI players when they die (onKilled: leaveGame +
   deletePlayer). The rest - dead, waiting, in vehicles - are removed as before. 1.6.5 removed living bots with leaveGame,
   which left their soldiers standing in the world as ghosts. Returns 1 when done. */
int bots_stop_step(double now)
{
    static double began; static int phase;
    if (!g_stopping) { g_stopping = 1; phase = 0; began = now; mark_save(now,1);learn_save_now(); }
    if (phase == 0) {
        int killed = 0;
        /* the patch off FIRST: whether the engine processes a death at once or a frame later, it then removes the AI
           player itself (deletePlayer) and we never leaveGame a player whose soldier is dying */
        if (g_keepOn) { eng_keep_ai_players(0); g_keepOn = 0; }
        for (int i = 0; i < MAX_BOTS; i++) { Bot *b = &g_bots[i]; if (!b->used || !b->player) continue;
            eng_release_bot_score(&b->score);
            uint32_t sol = living_soldier(b); if (sol && eng_soldier_kill(sol)) { killed++; b->stopKilled = 1; } }
        rt_log("stop: %d living bot soldier(s) killed, the engine removes their players", killed);
        phase = 1; began = now;
        if (killed) return 0;
    }
    BC2Observation o; int haveObs = phx_observe_now(&o), left = 0;
    for (int i = 0; i < MAX_BOTS; i++) {
        Bot *b = &g_bots[i]; if (!b->used) continue;
        if (b->player) {
            int present = 0;
            if (haveObs) for (int k = 0; k < o.count; k++) if (o.players[k].pointer == b->player && o.players[k].id == b->id) present = 1;
            if (!present && haveObs) { b->player = b->id = b->soldier = 0; }
            else if (!b->stopKilled && now - began < 3.0) {   /* in a vehicle: out first, then the same suicide */
                uint32_t sol = 0, ctl = 0; eng_u32(b->player + PL_SOLDIER, &sol); eng_u32(b->player + PL_CONTROLLED, &ctl);
                if (sol && ctl && ctl != sol) { if (now - b->stopExitAt > 0.5) { b->stopExitAt = now; eng_exit_vehicle(b->player); } left++; continue; }
                uint32_t live = living_soldier(b);
                if (live && eng_soldier_kill(live)) { b->stopKilled = 1; left++; continue; }
                remove_player(b, "stop requested");
            }
            else if (!b->stopKilled || now - began > 3.0) {
                uint32_t sol = 0; eng_u32(b->player + PL_SOLDIER, &sol);
                if (b->stopKilled && sol) { left++; continue; }   /* still dying: never leaveGame a player whose soldier is mid-death */
                remove_player(b, "stop requested");
            } else { left++; continue; }
        }
        if (!b->player) { b->used = 0; b->stopKilled = 0; }
    }
    if (left && now - began < 4.0) return 0;
    for (int i = 0; i < MAX_BOTS; i++) g_bots[i].used = 0;
    return 1;
}
void bots_stop_all(void)
{   /* one-shot stop (harness): run the steps on the spot */
    double t = rt_now();
    for (int k = 0; k < 200 && !bots_stop_step(t); k++) t += 0.05;
}

#ifdef PHX_HARNESS
double g_hStartT, g_hStartRev; int g_hAT[4]; double g_hEng[2];
#endif
static void scoreboard_probe(void)
{
    const BC2Observation *obs = &g_world.obs;
    uint32_t table = 0;
    int humans = 0, bots = 0;
    if (!g_world.obsReady || !obs->manager || !obs->count) return;
    if (!eng_u32(obs->manager + 0x70, &table) || !eng_ptr(table)) table = 0;
    for (int i = 0; i < obs->count; i++) {
        if (obs->players[i].isAI) bots++;
        else humans++;
    }
    rt_log("scoreboard probe: server roster level %u, %d humans and %d AI, ScoreboardNames=%d, KeepBotPlayers=%d",
           g_world.levelSerial, humans, bots, g_cfg.scoreboard, g_keepOn);
    for (int i = 0; i < obs->count; i++) {
        const BC2ObservedPlayer *p = &obs->players[i];
        uint32_t slot = 0;
        uint64_t online = 0, network = 0;
        char name[40] = "<human>";
        if (p->isAI) {
            snprintf(name, sizeof name, "<AI>");
            eng_string(p->pointer + 0xc2c, name, sizeof name);
        }
        int haveSlot = table && p->id < BC2_OBSERVER_UNITS &&
                       eng_u32(table + p->id * 0x1c + 0x14, &slot);
        int haveOnline = eng_read(p->pointer + 0x18, &online, sizeof online);
        int haveNetwork = eng_read(p->pointer + 0xb0, &network, sizeof network);
        rt_log("scoreboard probe: slot %u team %u %s '%s' inGame=%d soldier=%d networkSlot=%s onlineId=%s networkId=%s",
               p->id, p->team, p->isAI ? "AI" : "human", name, p->inGame, p->soldierValid,
               !haveSlot ? "unknown" : slot == p->pointer ? "yes" : "no",
               !haveOnline ? "unknown" : online ? "set" : "empty",
               !haveNetwork ? "unknown" : network ? "set" : "empty");
    }
}

void bots_status(void)
{
#ifdef PHX_HARNESS
    rt_log("HSTAT first 12 s of driving: %.1f s, reversing %.1f s (%.0f%%); anti-vehicle: %d rockets, %d 40 mm, %d rifle bursts at helicopters, %d at light vehicles", g_hStartT, g_hStartRev, g_hStartT > 0 ? 100 * g_hStartRev / g_hStartT : 0, g_hAT[0], g_hAT[1], g_hAT[2], g_hAT[3]);
    { extern double g_hEng[2]; rt_log("HSTAT fighting off the flag: standing %.0f s, moving %.0f s", g_hEng[0], g_hEng[1]); }
#endif
    int st[5][4] = {{0}};
    for (int i = 0; i < MAX_BOTS; i++) if (g_bots[i].used && g_bots[i].team >= 1 && g_bots[i].team <= 4) st[g_bots[i].team][g_bots[i].state]++;
    char flags[200]; int used = 0; flags[0] = 0;
    for (int c = 0; c < g_world.cpCount && used < 180; c++)
        used += snprintf(flags + used, sizeof flags - used, " %c:%d%s", 'A' + c, g_world.cps[c].owner, g_world.cps[c].attacker ? "*" : "");
    char nav[96]; navg_status(nav, sizeof nav);
    rt_log("status: team1 bots %d alive/%d deploying/%d waiting, humans %d | team2 bots %d/%d/%d, humans %d | flags%s | %s | rays %u",
           st[1][BS_ALIVE], st[1][BS_DEPLOYING], st[1][BS_WAIT], g_world.humans[1], st[2][BS_ALIVE], st[2][BS_DEPLOYING], st[2][BS_WAIT], g_world.humans[2],
           g_world.cpCount ? flags : " none found", nav, eng_ray_count());
    if (g_cfg.scoreboardProbe) scoreboard_probe();
    rt_log("footwatch: %u travel windows, %u possible loops, %u possible zigzags",footWindows,footLoops,footWeaves);
    footWindows=footLoops=footWeaves=0;
    /* movement check: a few bots, distance walked since the last status line */
    int shown = 0;
    for (int i = 0; i < MAX_BOTS && shown < 4; i++) {
        Bot *b = &g_bots[i]; if (!b->used || b->state != BS_ALIVE) continue;
        float moved = b->statusPosValid ? dist2d(b->pos, b->statusPos) : -1;
        memcpy(b->statusPos, b->pos, 12); b->statusPosValid = 1;
        if (moved >= 0 && moved < 1.0f && shown == 0 && fabsf(b->levels[BC2_EiaThrottle]) > 0.2f && b->soldier) {
            char dbg[400]; eng_debug_character(b->soldier, dbg, sizeof dbg); rt_log("  move: %s is not moving - %s", b->name, dbg);
        }
        rt_log("  move: %s t%d at (%.0f, %.0f, %.0f) walked %.1f m, %s %s %.0f m away, throttle %.2f strafe %.2f sprint %d, %s, stuck %d", b->name, b->team,
               b->pos[0], b->pos[1], b->pos[2], moved, b->vehRole ? (b->vehRole == 1 ? "driving to" : "passenger to") : role_name(b->aRole),
               b->goalCp >= 0 ? g_world.cps[b->goalCp].name : (b->haveGoal ? "enemies" : "-"),
               b->haveGoal ? dist2d(b->pos, b->goal) : 0, b->levels[BC2_EiaThrottle], b->levels[BC2_EiaStrafe], (int)b->levels[BC2_EiaSprint],
               b->target ? (b->visible ? "enemy in sight" : "enemy lost") : "no enemy", b->stuckCount);
        shown++;
    }
    if (g_cfg.verbose) for (int i = 0; i < MAX_BOTS; i++) {
        Bot *b = &g_bots[i]; if (!b->used || b->state != BS_ALIVE) continue;
        rt_log("  %s t%d %s at (%.0f, %.0f, %.0f) %s %c%s target %s path %d/%d stuck %d", b->name, b->team, cls_name(b->cls),
               b->pos[0], b->pos[1], b->pos[2], role_name(b->aRole), b->goalCp >= 0 ? 'A' + b->goalCp : '-', b->holding ? " (holding)" : "",
               b->target ? (b->visible ? "visible" : "lost") : "none", b->pathIdx, b->pathLen, b->stuckCount);
    }
    (void)state_name;
}
