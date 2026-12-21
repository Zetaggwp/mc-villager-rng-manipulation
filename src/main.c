#include <raylib.h>
#define RAYGUI_IMPLEMENTATION
#include "external/raygui_modified.h"
#undef RAYGUI_IMPLEMENTATION
#include <stdlib.h>

#if defined(PLATFORM_WEB)
    #include <emscripten/emscripten.h>
#endif

int selectedEnchant = 0;
int selectedPrice = 0;
int selectedLevel = 0;

#include "xoroshiro128++.c"
#include "trade.c"
#include "search.c"

#define GUI_FILTERED_LISTVIEW_IMPLEMENTATION
#include "gui_filtered_listview.h"
#undef GUI_FILTERED_LISTVIEW_IMPLEMENTATION
#include "filtered_listview_defs.h"


void calculatorUse();
void calculateSeeds();
void findExactSeeds();

int64_t inputtedSeedValue = 0;

int scrollIndex = 0;

struct SeedHolder mainSeedHolder = {0};
struct SeedHolder copySeedHolder = {0};
struct Trade trade = {0};
bool sequenceFileLoaded = false;
unsigned char *fileData = 0;
int readBytes = 0;

char logHolder[10*1024*1024] = {0};
int logHolderIndex = 0;

bool seedInputted = false;
bool invalidSeedInputted = false;
char seedText[32] = {0};
bool editText = false;

bool openFindingSeedHelp = false;
bool exactSeedFound = false;
bool failedToFindSeed = false;

int advancesToDesiredTrade = 0;
bool openCalculatorUseHelp = false;
bool anyPrice = false;
bool forceMaxLevel = false;

struct FilteredListViewState enchantmentsListViewState = {0};

struct SeedHolderMatches {
    struct SeedHolder seeds[1024];
    int matchesCount;
};

struct SeedHolderMatches matches = {0};

int main() {
    //!- Window Initialization
    SetTargetFPS(60);
    InitWindow(800, 600, "Villager RNG Manipulation");
    //SetWindowState(FLAG_FULLSCREEN_MODE);
    //-!
    SetExitKey(KEY_NULL);
    
    InitEnchantmentsListViewState(&enchantmentsListViewState);
    
    while (!WindowShouldClose()) {
        if (!sequenceFileLoaded && !seedInputted) {
            if (IsFileDropped()) {
                FilePathList droppedFiles = LoadDroppedFiles();
                
                if (droppedFiles.count == 1) // Only support one file dropped
                {
                    fileData = LoadFileData(droppedFiles.paths[0], &readBytes);
                    
                    int textAt = findByteSequence(fileData, readBytes, "librarian/level_1", TextLength("librarian/level_1"));
                    if (textAt != -1) {
                        textAt += 0x1E;
                        for (int i = 7; i>=0; --i) {   
                            mainSeedHolder.seedLo.data.seedArr[i] = fileData[textAt++];
                        }
                        
                        for (int i = 7; i>=0; --i) {   
                            mainSeedHolder.seedHi.data.seedArr[i] = fileData[textAt++];
                        }
                        sequenceFileLoaded = true;
                        UnloadFileData(fileData);
                    }
                    else {
                        sequenceFileLoaded = false;
                    }
                    
                }
                UnloadDroppedFiles(droppedFiles);    // Unload filepaths from memory
            }
            
        }
        
        if (!sequenceFileLoaded && !seedInputted && IsKeyDown(KEY_LEFT_CONTROL) && IsKeyPressed(KEY_V)) {
            #if defined(PLATFORM_WEB)
                char *str = emscripten_run_script_string(TextFormat("prompt('%s','%s')", "Workaround: Paste Seed Here", ""));
                if (TextLength(str) < 32) {
                    TextCopy(seedText, str);
                }
            #endif
        }
        
        BeginDrawing();
        ClearBackground(RAYWHITE);
        
        DrawText("Made by Zetaggwp", 10, 10, 10, BLACK);
        DrawText("A UI Update is in the works", 10, 30, 10, BLACK);
        
        DrawText("If You Notice Something Odd", 10, GetScreenHeight()-40, 10, RED);
        DrawText("Please Report Issues On Github", 10, GetScreenHeight()-20, 10, RED);
        
        if (invalidSeedInputted) {
            int boxX = 0, boxY = 0;
            boxX = GetScreenWidth()/2-320/2;
            boxY = GetScreenHeight()/2-160/2;
            int pressed = -1;
            GuiMessageBox((Rectangle){boxX, boxY, 320, 160}, "Warning", "Text Seeds Currently Not Supported", "Understood", &pressed);
            if (pressed != -1) invalidSeedInputted = false;
        }
        else if (openFindingSeedHelp) {
            int boxX = 0, boxY = 0;
            boxX = GetScreenWidth()/2-480/2;
            boxY = GetScreenHeight()/2-240/2;
            int pressed = -1;
            GuiMessageBox((Rectangle){boxX, boxY, 480, 240}, "Info", "First, roll some lecterns and\n input the observed trades.\nIf you don't get a book, hit No Book,\n else, input the enchantment, base price and level and hit Match Book.\n\nIf \"Seed Not Found pops up\", repeat, as you made a mistake,\nelse, continue doing it until the tool tells you to \"Input Desired Trade\".", "Understood", &pressed);
            if (pressed != -1) openFindingSeedHelp = false;
        }
        else if (openCalculatorUseHelp) {
            int boxX = 0, boxY = 0;
            boxX = GetScreenWidth()/2-480/2;
            boxY = GetScreenHeight()/2-240/2;
            int pressed = -1;
            GuiMessageBox((Rectangle){boxX, boxY, 480, 240}, "Info", "Select the enchantment, maximum\n price (or any), and desired level, then hit search.\nThe tool will tell you how many times to advance RNG.\nAfter you advance RNG in-game the desired amount, hit Done.\n\nTo know how to advance RNG, watch https://youtu.be/V3pIAZmhOhI", "Understood;Copy link", &pressed);
            if (pressed != -1) {
                openCalculatorUseHelp = false;
                if (pressed == 2) {
                    #if defined(PLATFORM_WEB)
                        emscripten_run_script(TextFormat("alert('%s')", "Workaround: Copy Link Here https://youtu.be/V3pIAZmhOhI"));
                    #endif
                }
            }
        }
        else if (!sequenceFileLoaded && !seedInputted) {
            int textX = GetScreenWidth()/2-MeasureText("Input your seed", 20);
            DrawText("Input your seed", textX, GetScreenHeight()/2-32, 20, BLACK);
            DrawText("Or You Can Use The random_sequences.dat file", GetScreenWidth()/2-MeasureText("Or You Can Use The random_sequences.dat file", 10)/2, GetScreenHeight()-32, 10, BLACK);
            
            GuiTextBox((Rectangle){textX, GetScreenHeight()/2, 256, 32}, seedText, 32, true);
            
            if (GuiButton((Rectangle){textX+256+32, GetScreenHeight()/2, 32, 32}, "Send")) {
                char *ptr = NULL;
                inputtedSeedValue = strtoll(seedText, &ptr, 10);
                if (seedText != ptr) {
                    calculateSeeds();
                    seedInputted = true;
                }
                else {
                    invalidSeedInputted = true;
                }
            }
        }
        else if (sequenceFileLoaded || exactSeedFound) {
            if (!openCalculatorUseHelp) {
                calculatorUse();
            }
        }
        else if (seedInputted && !exactSeedFound) {
            if (!openFindingSeedHelp) {
                findExactSeeds();
            }
        }
        
        EndDrawing();
    }
    CloseWindow();
}

void findExactSeeds() {
    
    if (GuiButton((Rectangle){GetScreenWidth()-32-10, 10, 32, 32}, "?")) {
        openFindingSeedHelp = true;
    }
    
    int textX = GetScreenWidth()/2-MeasureText("Insert Observed Trade", 20)/2;
    DrawText("Insert Observed Trade", textX, GetScreenHeight()/2-128, 20, BLACK);
    
    if (failedToFindSeed) {
        DrawText("Seed Not Found, Try Again", textX, GetScreenHeight()/2-96, 20, BLACK);
    }
    
    if (matches.matchesCount != 0) DrawText(TextFormat("Possible Seeds %d", matches.matchesCount), textX, GetScreenHeight()/2-96, 20, BLACK);
    
    DrawText("Enchantment", GetScreenWidth()/2-MeasureText("Insert Observed Trade", 20),GetScreenHeight()/2-48, 10, GRAY);
    GuiFilteredListView(&enchantmentsListViewState);
    
    int minPrice = (2 + 3 * selectedLevel);
    int maxPrice = (2 + (5 + selectedLevel * 10) + 3 * selectedLevel) - 1;
    if (enchantments[selectedEnchant].doublePrice) {
        minPrice *= 2;
        maxPrice *= 2;
    }
    
    DrawText("Price", textX+96,GetScreenHeight()/2-48, 10, GRAY);
    GuiSpinner((Rectangle){textX+96, GetScreenHeight()/2-32, 128, 32}, NULL, &selectedPrice, minPrice, maxPrice, true);
    
    DrawText("Level", textX+160+128,GetScreenHeight()/2-48, 10, GRAY);
    GuiSpinner((Rectangle){textX+160+128,GetScreenHeight()/2-32, 128, 32}, NULL, &selectedLevel, 1, enchantments[selectedEnchant].maxLvl, false);
    
    if (GuiButton((Rectangle){textX + 64, GetScreenHeight()/2+64, 64, 32}, "No Book")) {
        for (int i = 0; i<matches.matchesCount; ++i) {
            findNextTrade(&matches.seeds[i], &trade);
        }
    }
    
    if (GuiButton((Rectangle){textX + 192, GetScreenHeight()/2+64, 64, 32}, "Match Book")) {
        if (matches.matchesCount == 0) {
            failedToFindSeed = false;
            copySeedHolder = mainSeedHolder;
            for (int i = 0; i<100000; ++i) {
                if (findNextTrade(&copySeedHolder, &trade)) {
                    if (trade.rolledEnch == selectedEnchant && trade.rolledLevel == selectedLevel && trade.rolledPrice == selectedPrice) {
                        matches.seeds[matches.matchesCount].seedLo.data.seedVal = copySeedHolder.seedLo.data.seedVal;
                        matches.seeds[matches.matchesCount].seedHi.data.seedVal = copySeedHolder.seedHi.data.seedVal;
                        matches.matchesCount++;
                    }
                }
            }
            if (matches.matchesCount == 1) {
                mainSeedHolder.seedLo = matches.seeds[0].seedLo;
                mainSeedHolder.seedHi = matches.seeds[0].seedHi;
                exactSeedFound = true;
            }
            else if (matches.matchesCount == 0) {
                failedToFindSeed = true;
            }
        }
        else {
            // For some reason, deleting elements of matches was giving me trouble only when the matchesCount went down to 0
            struct SeedHolderMatches tempMatches = {0};
            for (int i = 0; i<matches.matchesCount; ++i) {
                if (findNextTrade(&matches.seeds[i], &trade)) {
                    if (trade.rolledEnch == selectedEnchant && trade.rolledLevel == selectedLevel && trade.rolledPrice == selectedPrice) {
                        tempMatches.seeds[tempMatches.matchesCount].seedLo.data.seedVal = matches.seeds[i].seedLo.data.seedVal;
                        tempMatches.seeds[tempMatches.matchesCount].seedHi.data.seedVal = matches.seeds[i].seedHi.data.seedVal;
                        tempMatches.matchesCount++;
                    }
                }
            }
            
            matches.matchesCount = 0;
            for (int i = 0; i<tempMatches.matchesCount; ++i) {
                
                matches.seeds[matches.matchesCount].seedLo.data.seedVal = tempMatches.seeds[i].seedLo.data.seedVal;
                matches.seeds[matches.matchesCount].seedHi.data.seedVal = tempMatches.seeds[i].seedHi.data.seedVal;
                matches.matchesCount++;
            }
            
            
            if (matches.matchesCount == 1) {
                mainSeedHolder.seedLo = matches.seeds[0].seedLo;
                mainSeedHolder.seedHi = matches.seeds[0].seedHi;
                exactSeedFound = true;
            }
            else if (matches.matchesCount == 0) {
                failedToFindSeed = true;
            }
        }
    }
}

void calculateSeeds() {
    int64_t tempSeed = inputtedSeedValue ^ 0LL;
    int64_t tempSeedLo = tempSeed ^ 0x6a09e667f3bcc909LL;
    int64_t tempSeedHi = tempSeedLo + 0x9e3779b97f4a7c15LL;
    
    // MD5 of minecraft:trade_set/librarian/level_1 is 177c58e542b3b32977089a3ae630bff4
    
    tempSeedLo ^= 0x177C58E542B3B329;
    tempSeedHi ^= 0x77089A3AE630BFF4;
    
    tempSeedLo = tempSeedLo ^ (((uint64_t)tempSeedLo) >> 30);
    
    tempSeedLo *= 0xbf58476d1ce4e5b9LL;
    
    tempSeedLo = tempSeedLo ^ (((uint64_t)tempSeedLo) >> 27);
    
    tempSeedLo *= 0x94d049bb133111ebLL;
    
    mainSeedHolder.seedLo.data.seedVal = tempSeedLo ^ (((uint64_t)tempSeedLo) >> 31);
    
    tempSeedHi = tempSeedHi ^ (((uint64_t)tempSeedHi) >> 30);
    
    tempSeedHi *= 0xbf58476d1ce4e5b9LL;
    
    tempSeedHi = tempSeedHi ^ (((uint64_t)tempSeedHi) >> 27);
    
    tempSeedHi *= 0x94d049bb133111ebLL;
    
    mainSeedHolder.seedHi.data.seedVal = tempSeedHi ^ (((uint64_t)tempSeedHi) >> 31);
    
    if ((mainSeedHolder.seedLo.data.seedVal | mainSeedHolder.seedHi.data.seedVal) == 0LL) {
        mainSeedHolder.seedLo.data.seedVal = 0x6a09e667f3bcc909LL;
        mainSeedHolder.seedHi.data.seedVal = 7640891576956012809LL;
    }
}

void calculatorUse() {
    int textX = GetScreenWidth()/2-MeasureText("Insert Desired Trade", 20)/2;
    DrawText("Insert Desired Trade", textX, GetScreenHeight()/2-128, 20, BLACK);
    
    if (GuiButton((Rectangle){GetScreenWidth()-32-10, 10, 32, 32}, "?")) {
        openCalculatorUseHelp = true;
    }
    
    DrawText("Enchantment", GetScreenWidth()/2-MeasureText("Insert Desired Trade", 20),GetScreenHeight()/2-48, 10, GRAY);
    GuiFilteredListView(&enchantmentsListViewState);
    
    int minPrice = (2 + 3 * selectedLevel);
    int maxPrice = (2 + (5 + selectedLevel * 10) + 3 * selectedLevel) - 1;
    if (enchantments[selectedEnchant].doublePrice) {
        minPrice *= 2;
        maxPrice *= 2;
    }
    
    DrawText("Max Price", textX+96,GetScreenHeight()/2-48, 10, GRAY);
    
    if (!anyPrice) {
        GuiSpinner((Rectangle){textX+96, GetScreenHeight()/2-32, 128, 32}, NULL, &selectedPrice, minPrice, maxPrice, true);
    }
    else {
        selectedPrice = 64;
    }
    
    GuiCheckBox((Rectangle){textX+96, GetScreenHeight()/2, 32, 32}, "Any Price", &anyPrice);
    
    DrawText("Level", textX+160+128,GetScreenHeight()/2-48, 10, GRAY);
    
    if (!forceMaxLevel) {
        GuiSpinner((Rectangle){textX+160+128,GetScreenHeight()/2-32, 128, 32}, NULL, &selectedLevel, 1, enchantments[selectedEnchant].maxLvl, false);
    }
    else {
        selectedLevel = enchantments[selectedEnchant].maxLvl;
    }
    
    GuiCheckBox((Rectangle){textX+160+128,GetScreenHeight()/2, 32, 32}, "Force Max Lvl", &forceMaxLevel);
    
    if (GuiButton((Rectangle){textX + 64, GetScreenHeight()/2+64, 64, 32}, "Search")) {
        copySeedHolder = mainSeedHolder;
        advancesToDesiredTrade = -1;
        
        logHolderIndex = 0;
        for (int i = 1; i<=50000; ++i) { 
            if (findNextTrade(&copySeedHolder, &trade)) {
                char *append = TextFormat("Iteration %d: Ench %s, Lvl %d, Price %d\n", i, enchantments[trade.rolledEnch].name, trade.rolledLevel, trade.rolledPrice);
                TextAppend(logHolder, append, &logHolderIndex);
                
                if (trade.rolledEnch == selectedEnchant && trade.rolledLevel == selectedLevel && trade.rolledPrice <= selectedPrice) {
                    TraceLog(LOG_INFO, TextFormat("Iteration %d: Ench %s, Lvl %d, Price %d", i, enchantments[trade.rolledEnch].name, trade.rolledLevel, trade.rolledPrice));
                    advancesToDesiredTrade = i;
                    break;
                }
            }
            else {
                char *append = TextFormat("Iteration %d: None\n", i);
                TextAppend(logHolder, append, &logHolderIndex);
            }
        }
        /*if (saveLog) {
            if (SaveFileText("log.txt", logHolder)) {
            #if defined(PLATFORM_WEB)
            emscripten_run_script(TextFormat("saveFileFromMEMFSToDisk('%s','%s')", "log.txt", GetFileName("log.txt")));
            #endif
            }
        }*/
    }
    
    if (advancesToDesiredTrade > 0) {
        if (GuiButton((Rectangle){textX + 192, GetScreenHeight()/2+64, 64, 32}, "Done")) {
            mainSeedHolder = copySeedHolder;
            advancesToDesiredTrade = 0;        
        }
    }
    
    if (advancesToDesiredTrade == -1) {
        DrawText("Trade Not Found In 50000 Advances",  textX, GetScreenHeight()/2-96, 20, BLACK);
    }
    else if (advancesToDesiredTrade > 0) {
        DrawText(TextFormat("Advances Required %d", advancesToDesiredTrade), textX, GetScreenHeight()/2-96, 20, BLACK);
    }
}