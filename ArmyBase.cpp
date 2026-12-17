#include "inc\main.h"
#include "inc\natives.h"
#include "inc\types.h"
#include "inc\enums.h"
#include <vector>
#include <string>

// کۆردیناتی سەربازگەی Sandy Shores
const Vector3 BASE_CENTER = { 1747.0f, 3273.0f, 41.1f };
const Vector3 JAIL_CELL_POS = { 1732.5f, 3308.0f, 41.2f };
const Vector3 JAIL_RELEASE_POS = { 1732.5f, 3295.0f, 41.2f };
const Vector3 GARAGE_POS = { 1765.0f, 3260.0f, 41.2f };

bool baseBuilt = false;
bool blipsCreated = false;
bool isJailed = false;
int vehIndex = 0;

// لیستی ئۆتۆمبێلە سەربازییەکان
const char* armyVehicles[] = {
    "rhino",
    "insurgent2",
    "barracks",
    "crusader",
    "buzzard"
};

void ShowNotification(const char* text) {
    UI::_SET_NOTIFICATION_TEXT_ENTRY("STRING");
    UI::_ADD_TEXT_COMPONENT_STRING((char*)text);
    UI::_DRAW_NOTIFICATION(false, false);
}

void CreateMapBlips() {
    if (blipsCreated) return;

    // ١. هێمای سەرەکی لەسەر نەخشە بە ناوی ARMY BASE KURDISH
    Blip baseBlip = UI::ADD_BLIP_FOR_COORD(BASE_CENTER.x, BASE_CENTER.y, BASE_CENTER.z);
    UI::SET_BLIP_SPRITE(baseBlip, 431); // هێمای بنکەی سەربازی
    UI::SET_BLIP_COLOUR(baseBlip, 2);   // ڕەنگی سەوز
    UI::SET_BLIP_SCALE(baseBlip, 1.2f); // قەبارەیەکی گەورە و دیار
    UI::SET_BLIP_AS_SHORT_RANGE(baseBlip, false); // لە هەموو نەخشەکەوە دیار بێت
    UI::BEGIN_TEXT_COMMAND_SET_BLIP_NAME("STRING");
    UI::_ADD_TEXT_COMPONENT_STRING("ARMY BASE KURDISH");
    UI::END_TEXT_COMMAND_SET_BLIP_NAME(baseBlip);

    // ٢. بازنەیەکی سەوز لەسەر نەخشە بۆ دیاریکردنی سنووری سەربازگەکە
    Blip radiusBlip = UI::ADD_BLIP_FOR_RADIUS(BASE_CENTER.x, BASE_CENTER.y, BASE_CENTER.z, 180.0f);
    UI::SET_BLIP_COLOUR(radiusBlip, 2);
    UI::SET_BLIP_ALPHA(radiusBlip, 100);

    blipsCreated = true;
}

void SpawnProp(const char* modelName, float x, float y, float z, float heading) {
    Hash hash = GAMEPLAY::GET_HASH_KEY((char*)modelName);
    STREAMING::REQUEST_MODEL(hash);
    int timeout = 0;
    while (!STREAMING::HAS_MODEL_LOADED(hash) && timeout < 100) {
        WAIT(10);
        timeout++;
    }
    if (STREAMING::HAS_MODEL_LOADED(hash)) {
        Object obj = OBJECT::CREATE_OBJECT(hash, x, y, z, true, true, false);
        ENTITY::SET_ENTITY_HEADING(obj, heading);
        ENTITY::FREEZE_ENTITY_POSITION(obj, true);
        STREAMING::SET_MODEL_AS_NO_LONGER_NEEDED(hash);
    }
}

void BuildArmyBase() {
    if (baseBuilt) return;

    // دروستکردنی ژووری زیندان (قەفەس و دیوارەکان) لە ناو هۆڵەکە
    SpawnProp("prop_fnclink_02gate1", 1732.5f, 3304.0f, 40.2f, 15.0f);
    SpawnProp("prop_fnclink_02n", 1728.0f, 3308.0f, 40.2f, 105.0f);
    SpawnProp("prop_fnclink_02n", 1737.0f, 3308.0f, 40.2f, 105.0f);
    SpawnProp("prop_fnclink_02n", 1732.5f, 3312.5f, 40.2f, 15.0f);

    // دانانی تاوەری چاودێری و کیسی لم لە دەروازەی سەربازگە
    SpawnProp("prop_mb_sandblock_04", 1715.0f, 3255.0f, 40.2f, 15.0f);
    SpawnProp("prop_mb_sandblock_04", 1725.0f, 3258.0f, 40.2f, 15.0f);
    SpawnProp("prop_air_tower_01", 1710.0f, 3265.0f, 40.2f, 15.0f);
    SpawnProp("prop_mil_crate_01", 1740.0f, 3270.0f, 40.2f, 15.0f);

    baseBuilt = true;
    ShowNotification("~g~ARMY BASE KURDISH~w~ amadaya la Sandy Shores!");
}

bool IsPlayerArmy(Ped playerPed) {
    Hash model = ENTITY::GET_ENTITY_MODEL(playerPed);
    return (model == GAMEPLAY::GET_HASH_KEY("s_m_y_marine_01") ||
            model == GAMEPLAY::GET_HASH_KEY("s_m_y_marine_02") ||
            model == GAMEPLAY::GET_HASH_KEY("s_m_y_marine_03") ||
            model == GAMEPLAY::GET_HASH_KEY("s_m_m_marine_01") ||
            model == GAMEPLAY::GET_HASH_KEY("s_m_y_blackops_01") ||
            model == GAMEPLAY::GET_HASH_KEY("s_m_y_swat_01"));
}

void SpawnArmyVehicle(Ped playerPed) {
    Hash hash = GAMEPLAY::GET_HASH_KEY((char*)armyVehicles[vehIndex]);
    STREAMING::REQUEST_MODEL(hash);
    int timeout = 0;
    while (!STREAMING::HAS_MODEL_LOADED(hash) && timeout < 100) {
        WAIT(10);
        timeout++;
    }
    if (STREAMING::HAS_MODEL_LOADED(hash)) {
        Vehicle veh = VEHICLE::CREATE_VEHICLE(hash, GARAGE_POS.x, GARAGE_POS.y, GARAGE_POS.z, 195.0f, true, false);
        PED::SET_PED_INTO_VEHICLE(playerPed, veh, -1);
        STREAMING::SET_MODEL_AS_NO_LONGER_NEEDED(hash);
        
        char msg[64];
        sprintf_s(msg, "~g~Army Vehicle:~w~ %s", armyVehicles[vehIndex]);
        ShowNotification(msg);

        vehIndex = (vehIndex + 1) % 5;
    }
}

void main() {
    while (true) {
        WAIT(0);

        Player player = PLAYER::PLAYER_ID();
        Ped playerPed = PLAYER::PLAYER_PED_ID();

        if (!ENTITY::DOES_ENTITY_EXIST(playerPed)) continue;

        // ڕاستەوخۆ نیشاندانی ARMY BASE KURDISH لەسەر نەخشە هەر کە یارییەکە دەستی پێکرد
        if (!blipsCreated) {
            CreateMapBlips();
        }

        // دروستکردنی دیوار و زیندانەکان کاتێک نزیک دەبیتەوە لە Sandy Shores
        Vector3 pPos = ENTITY::GET_ENTITY_COORDS(playerPed, true);
        float distToBase = GAMEPLAY::GET_DISTANCE_BETWEEN_COORDS(pPos.x, pPos.y, pPos.z, BASE_CENTER.x, BASE_CENTER.y, BASE_CENTER.z, true);

        if (distToBase < 300.0f && !baseBuilt) {
            BuildArmyBase();
        }

        // نەهێشتنی ئەستێرەی پۆلیس لە ناو سەربازگە
        if (PLAYER::GET_PLAYER_WANTED_LEVEL(player) > 0 && (distToBase < 200.0f || IsPlayerArmy(playerPed))) {
            PLAYER::SET_PLAYER_WANTED_LEVEL(player, 0, false);
            PLAYER::SET_PLAYER_WANTED_LEVEL_NOW(player, false);
        }

        // بازنەی گەراجی ئۆتۆمبێلی سەربازی
        if (distToBase < 150.0f) {
            GRAPHICS::DRAW_MARKER(1, GARAGE_POS.x, GARAGE_POS.y, GARAGE_POS.z - 1.0f,
                0, 0, 0, 0, 0, 0, 3.0f, 3.0f, 1.0f, 0, 200, 0, 150, false, true, 2, false, nullptr, nullptr, false);

            float distGarage = GAMEPLAY::GET_DISTANCE_BETWEEN_COORDS(pPos.x, pPos.y, pPos.z, GARAGE_POS.x, GARAGE_POS.y, GARAGE_POS.z, true);
            if (distGarage < 3.0f) {
                UI::SET_TEXT_COMPONENT_FORMAT("STRING");
                UI::_ADD_TEXT_COMPONENT_STRING("Press ~INPUT_CONTEXT~ (E) to spawn Army Vehicle");
                UI::DISPLAY_HELP_TEXT_FROM_STRING_LABEL(0, false, true, -1);

                if (CONTROLS::IS_CONTROL_JUST_PRESSED(0, 51)) { // دوگمەی E یان D-Pad Right
                    SpawnArmyVehicle(playerPed);
                }
            }
        }

        // دوگمەی J بۆ خستنە زیندان (0x4A = J)
        if (GetAsyncKeyState(0x4A) & 1) {
            const int numElements = 10;
            const int arrSize = numElements * 2 + 2;
            Ped peds[arrSize];
            peds[0] = numElements;
            int count = PED::GET_PED_NEARBY_PEDS(playerPed, peds, -1);

            bool foundTarget = false;
            for (int i = 0; i < count; i++) {
                int offset = i * 2 + 2;
                if (ENTITY::DOES_ENTITY_EXIST(peds[offset]) && !PED::IS_PED_DEAD_OR_DYING(peds[offset], true)) {
                    Vector3 tPos = ENTITY::GET_ENTITY_COORDS(peds[offset], true);
                    float d = GAMEPLAY::GET_DISTANCE_BETWEEN_COORDS(pPos.x, pPos.y, pPos.z, tPos.x, tPos.y, tPos.z, true);
                    if (d < 4.0f) {
                        WEAPON::REMOVE_ALL_PED_WEAPONS(peds[offset], true);
                        ENTITY::SET_ENTITY_COORDS(peds[offset], JAIL_CELL_POS.x, JAIL_CELL_POS.y, JAIL_CELL_POS.z, false, false, false, true);
                        AI::TASK_STAND_STILL(peds[offset], -1);
                        ShowNotification("~r~Zindani kra!~w~ Nardra bo ARMY BASE KURDISH.");
                        foundTarget = true;
                        break;
                    }
                }
            }
            if (!foundTarget) {
                ShowNotification("~y~Kaseki le nzik niya bo zindanikrdn!");
            }
        }

        // دوگمەی U بۆ ئازادکردن لە زیندان (0x55 = U)
        if (GetAsyncKeyState(0x55) & 1) {
            isJailed = false;
            const int numElements = 10;
            const int arrSize = numElements * 2 + 2;
            Ped peds[arrSize];
            peds[0] = numElements;
            int count = PED::GET_PED_NEARBY_PEDS(playerPed, peds, -1);

            for (int i = 0; i < count; i++) {
                int offset = i * 2 + 2;
                if (ENTITY::DOES_ENTITY_EXIST(peds[offset])) {
                    Vector3 tPos = ENTITY::GET_ENTITY_COORDS(peds[offset], true);
                    float d = GAMEPLAY::GET_DISTANCE_BETWEEN_COORDS(JAIL_CELL_POS.x, JAIL_CELL_POS.y, JAIL_CELL_POS.z, tPos.x, tPos.y, tPos.z, true);
                    if (d < 6.0f) {
                        ENTITY::SET_ENTITY_COORDS(peds[offset], JAIL_RELEASE_POS.x, JAIL_RELEASE_POS.y, JAIL_RELEASE_POS.z, false, false, false, true);
                        AI::CLEAR_PED_TASKS_IMMEDIATELY(peds[offset]);
                    }
                }
            }
            ShowNotification("~g~Azad kra!~w~ Zindaniyakan azad kran.");
        }
    }
}

void ScriptMain() {
    srand(GetTickCount());
    main();
}
