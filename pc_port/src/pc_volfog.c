/* Game side of the volumetric fog (PsyCross PsyX_volfog.cpp): each frame of
 * play, the camera, where Harry stands and every character's place and speed.
 *
 * World units: the game keeps positions in Q12 metres with Y down; the GTE's
 * world space (GsWSMATRIX) is the same divided by 16, so 256 units a metre.
 * The fog works in metres with Y up. */

#include "game.h"

#include <math.h>
#include <string.h>

#include "bodyprog/bodyprog.h"
#include <psyq/libgs.h>
#include <PsyX/PsyX_public.h>

#include "pc_config.h"

static float s_prev[1 + NPC_COUNT_MAX][3];
static s32   s_prevChara[1 + NPC_COUNT_MAX];
static int   s_prevValid[1 + NPC_COUNT_MAX];

static void VolFog_ToMetres(const VECTOR3* p, float out[3])
{
    out[0] = (float)p->vx / 4096.0f;
    out[1] = -(float)p->vy / 4096.0f;
    out[2] = (float)p->vz / 4096.0f;
}

/* A body for character slot `slot`, its speed from where it stood last frame.
 * A jump of more than two metres is a teleport or a room change, not speed. */
static void VolFog_Body(int slot, s32 chara, const VECTOR3* pos, float radius, float dt, PsyXVolFogBody* b)
{
    float p[3];
    int   k;

    VolFog_ToMetres(pos, p);
    memcpy(b->pos, p, sizeof(p));
    b->radius = radius;
    b->height = 1.8f;
    b->vel[0] = b->vel[1] = b->vel[2] = 0.0f;
    if (s_prevValid[slot] && s_prevChara[slot] == chara && dt > 0.0f)
    {
        float d2 = 0.0f;

        for (k = 0; k < 3; k++)
            d2 += (p[k] - s_prev[slot][k]) * (p[k] - s_prev[slot][k]);
        if (d2 < 4.0f)
        {
            for (k = 0; k < 3; k++)
                b->vel[k] = (p[k] - s_prev[slot][k]) / dt;
        }
    }
    memcpy(s_prev[slot], p, sizeof(p));
    s_prevChara[slot] = chara;
    s_prevValid[slot] = 1;
}

/* view = R * gte + T; gte = R^-1 * (view - T); metres = (gte.x, -gte.y, gte.z) / 256. */
static int VolFog_ViewToWorld(float m[12])
{
    double r[3][3], inv[3][3], det;
    int    i, j;

    for (i = 0; i < 3; i++)
        for (j = 0; j < 3; j++)
            r[i][j] = (double)GsWSMATRIX.m[i][j] / 4096.0;
    inv[0][0] = r[1][1] * r[2][2] - r[1][2] * r[2][1];
    inv[0][1] = r[0][2] * r[2][1] - r[0][1] * r[2][2];
    inv[0][2] = r[0][1] * r[1][2] - r[0][2] * r[1][1];
    inv[1][0] = r[1][2] * r[2][0] - r[1][0] * r[2][2];
    inv[1][1] = r[0][0] * r[2][2] - r[0][2] * r[2][0];
    inv[1][2] = r[0][2] * r[1][0] - r[0][0] * r[1][2];
    inv[2][0] = r[1][0] * r[2][1] - r[1][1] * r[2][0];
    inv[2][1] = r[0][1] * r[2][0] - r[0][0] * r[2][1];
    inv[2][2] = r[0][0] * r[1][1] - r[0][1] * r[1][0];
    det       = r[0][0] * inv[0][0] + r[0][1] * inv[1][0] + r[0][2] * inv[2][0];
    if (fabs(det) < 1e-9)
        return 0;
    for (i = 0; i < 3; i++)
    {
        const double s = ((i == 1) ? -1.0 : 1.0) / (256.0 * det);
        double       t = 0.0;

        for (j = 0; j < 3; j++)
        {
            m[i * 4 + j] = (float)(inv[i][j] * s);
            t           -= inv[i][j] * s * (double)GsWSMATRIX.t[j];
        }
        m[i * 4 + 3] = (float)t;
    }
    return 1;
}

void Pc_VolFog_FrameUpdate(void)
{
    extern int     g_PcWorldDrawnThisFrame;
    PsyXVolFogBody bodies[PSYX_VOLFOG_MAX_BODIES];
    float          m[12], center[3];
    float          dt = (float)g_DeltaTime / 4096.0f;
    int            n = 0, i;

    g_PsyX_VolFog        = g_PcConfig.volFog;
    g_PsyX_VolFogDensity = g_PcConfig.volFogDensity;
    if (!g_PcConfig.volFog || !PsyX_VolFog_Supported() || g_GameWork.gameState != GameState_InGame ||
        !g_PcWorldDrawnThisFrame || !VolFog_ViewToWorld(m))
    {
        memset(s_prevValid, 0, sizeof(s_prevValid));
        return;
    }

    VolFog_Body(0, g_SysWork.playerWork.player.model.charaId, &g_SysWork.playerWork.player.position, 0.55f, dt,
                &bodies[n++]);
    memcpy(center, bodies[0].pos, sizeof(center));
    for (i = 0; i < NPC_COUNT_MAX; i++)
    {
        s_SubCharacter* npc = &g_SysWork.npcs[i];

        if (npc->model.charaId == Chara_None)
        {
            s_prevValid[1 + i] = 0;
            continue;
        }
        if (n < PSYX_VOLFOG_MAX_BODIES)
            VolFog_Body(1 + i, npc->model.charaId, &npc->position, 0.6f, dt, &bodies[n++]);
    }
    PsyX_VolFog_Frame(m, center, dt, bodies, n);
}
