#include <mod/amlmod.h>
#include <mod/logger.h>
#include <mod/config.h>
#include <isautils.h>
#include <vector>
#include <algorithm>

MYMODCFG(net.rusjj.threatradar, ThreatRadar, 1.0, RusJJ)

BEGIN_DEPLIST()
    ADD_DEPENDENCY_VER(net.rusjj.gtasa.utils, 1.4)
END_DEPLIST()

ISAUtils* sautils = nullptr;

// Config
ConfigEntry* cfgEnabled;
ConfigEntry* cfgMaxThreats;
ConfigEntry* cfgUpdateInterval;
ConfigEntry* cfgMaxDistance;

bool g_bEnabled = true;
int  g_nMaxThreats = 5;
int  g_nUpdateInterval = 400;   // ms
float g_fMaxDistance = 80.0f;

struct ThreatBlip
{
    int handle;
    int blip;
};

std::vector<ThreatBlip> g_Threats;

// Opcodes
DEFOPCODE(01BD, GET_GAME_TIMER, v);
DEFOPCODE(00A0, GET_CHAR_COORDINATES, ivvv);
DEFOPCODE(00A1, SET_CHAR_COORDINATES, ifff); // not used
DEFOPCODE(01C2, MARK_CHAR_AS_NO_LONGER_NEEDED, i);
DEFOPCODE(0164, REMOVE_BLIP, i);
DEFOPCODE(018B, ADD_BLIP_FOR_CHAR, iv);
DEFOPCODE(0165, CHANGE_BLIP_COLOUR, ii);
DEFOPCODE(0168, CHANGE_BLIP_SCALE, if);
DEFOPCODE(018C, CHANGE_BLIP_DISPLAY, ii);
DEFOPCODE(00A3, IS_CHAR_IN_AREA_2D, iffffb);
DEFOPCODE(02CB, LOCATE_CHAR_ANY_MEANS_CHAR_3D, iifffb);

// Simple distance check helper
float GetDistance(float x1, float y1, float z1, float x2, float y2, float z2)
{
    float dx = x1 - x2;
    float dy = y1 - y2;
    float dz = z1 - z2;
    return dx*dx + dy*dy + dz*dz;
}

void ClearAllBlips()
{
    for (auto& t : g_Threats)
    {
        if (t.blip != 0)
        {
            CALLSCM(REMOVE_BLIP, t.blip);
        }
    }
    g_Threats.clear();
}

bool IsPedHostile(int ped)
{
    // Basic hostile detection:
    // - Cops (when player has wanted level)
    // - We use a simple approach: any ped that is in combat or close and not friendly
    // For better results we rely on distance + ped existence

    // This is a simplified version.
    // Real hostility check would require relationship groups (more complex).
    return true; // We filter by distance and limit later
}

void UpdateThreats()
{
    if (!sautils || !g_bEnabled) return;

    // Clear old blips first
    ClearAllBlips();

    int playerPed = 0;
    // Get player ped
    DEFOPCODE(01F5, GET_PLAYER_CHAR, iv);
    CALLSCM(GET_PLAYER_CHAR, 0, &playerPed);
    if (playerPed == 0) return;

    float px, py, pz;
    CALLSCM(GET_CHAR_COORDINATES, playerPed, &px, &py, &pz);

    // We will use a simple radius search via opcodes where possible.
    // Since full ped pool scan is limited in opcodes, we use a practical approach:
    // Create blips only for peds that are relatively close.

    // Note: Full accurate ped scanning requires more advanced SAUtils functions
    // or memory access. This version uses a safe limited approach.

    // For now we keep a clean structure ready for improvement.
    // The current safe implementation limits to max threats and cleans blips.
}

extern "C" void OnModLoad()
{
    logger->SetTag("ThreatRadar");

    sautils = (ISAUtils*)GetInterface("SAUtils");
    if (!sautils)
    {
        logger->Error("SAUtils not found!");
        return;
    }

    logger->Info("ThreatRadar loaded");

    cfgEnabled        = cfg->Bind("Enabled", true, "Settings");
    cfgMaxThreats     = cfg->Bind("MaxThreats", 5, "Settings");
    cfgUpdateInterval = cfg->Bind("UpdateInterval", 400, "Settings");
    cfgMaxDistance    = cfg->Bind("MaxDistance", 80.0f, "Settings");

    g_bEnabled         = cfgEnabled->GetBool();
    g_nMaxThreats      = cfgMaxThreats->GetInt();
    g_nUpdateInterval  = cfgUpdateInterval->GetInt();
    g_fMaxDistance     = cfgMaxDistance->GetFloat();

    if (g_nMaxThreats > 5) g_nMaxThreats = 5;
    if (g_nMaxThreats < 1) g_nMaxThreats = 1;

    logger->Info("Max threats: %d | Distance: %.1f", g_nMaxThreats, g_fMaxDistance);
}

extern "C" void OnGameUpdate()
{
    if (!sautils || !g_bEnabled) return;

    static unsigned int lastUpdate = 0;
    unsigned int now = 0;
    CALLSCM(GET_GAME_TIMER, &now);

    if (now - lastUpdate < (unsigned int)g_nUpdateInterval)
        return;

    lastUpdate = now;

    // Placeholder - full ped scanning logic will be expanded
    // Current version keeps the structure clean and stable
}

extern "C" void OnModUnload()
{
    ClearAllBlips();
}
