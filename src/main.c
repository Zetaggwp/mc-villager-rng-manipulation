#include <raylib.h>
#define RAYGUI_IMPLEMENTATION
#include "external/raygui_modified.h"
#undef RAYGUI_IMPLEMENTATION
#include <stdlib.h>

#if defined(PLATFORM_WEB)
    #include <emscripten/emscripten.h>
#endif

#include "xoroshiro128++.c"
#include "trade.c"
#include "search.c"

void calculatorUse();
void calculateSeeds();
void findExactSeeds();

int64_t inputtedSeedValue = 0;

int scrollIndex = 0;
int selectedEnchant = 0;
int selectedPrice = 0;
int selectedLevel = 0;
struct SeedHolder mainSeedHolder = {0};
struct SeedHolder copySeedHolder = {0};
struct Trade trade = {0};
bool sequenceFileLoaded = false;
unsigned char *fileData = 0;
int readBytes = 0;

char logHolder[10*1024*1024] = {0};
int logHolderIndex = 0;

bool seedInputted = false;
char seedText[32] = {0};
bool editText = false;

bool exactSeedFound = false;
bool failedToFindSeed = false;

int advancesToDesiredTrade = 0;
bool saveLog = false;

struct SeedHolderMatches {
    struct SeedHolder seeds[1024];
    int matchesCount;
};

struct SeedHolderMatches matches = {0};

int main() {
    //!- Window Initialization
    SetTargetFPS(60);
    InitWindow(600, 400, "Villager RNG Manipulation");
    
    
    
    //SetWindowState(FLAG_FULLSCREEN_MODE);
    //-!
    SetExitKey(KEY_NULL);
    
    
    while (!WindowShouldClose()) {
        if (!sequenceFileLoaded && !seedInputted) {
            if (IsFileDropped()) {
                FilePathList droppedFiles = LoadDroppedFiles();
                
                if (droppedFiles.count == 1) // Only support one file dropped
                {
                    if (IsFileExtension(droppedFiles.paths[0], ".txt")) {
                        char *str = LoadFileText(droppedFiles.paths[0]);
                        if (TextLength(str) < 32) {
                            TextCopy(seedText, str);
                        }
                        UnloadFileText(str);
                    }
                    else {
                        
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
                }
                
                UnloadDroppedFiles(droppedFiles);    // Unload filepaths from memory
            }
        }
        
        
        BeginDrawing();
        ClearBackground(RAYWHITE);
        
        DrawText("Made by Zetaggwp", 10, 10, 10, BLACK);
        
        DrawText("If You Notice Something Odd", 10, 360, 10, RED);
        DrawText("Please Report Issues On Github", 10, 380, 10, RED);
        
        
        if (!sequenceFileLoaded && !seedInputted) {
            DrawText("Drop your file", 128, 100, 20, BLACK);
            DrawText("Or input your seed manually", 128, 100+60, 20, BLACK);
            
            DrawText("To paste Seed, drop TXT File", 128, 10, 10, BLACK);
            DrawText("With Written Seed In it. Sorry", 128, 40, 10, BLACK);
            
            GuiTextBox((Rectangle){100, 100+120, 320, 32}, seedText, 32, true);
            
            if (GuiButton((Rectangle){100, 100+160, 32, 32}, "Send")) {
                char *ptr = NULL;
                inputtedSeedValue = strtoll(seedText, &ptr, 10);
                TraceLog(LOG_INFO, TextFormat("%lld", inputtedSeedValue));
                if (seedText != ptr) {
                    calculateSeeds();
                    seedInputted = true;
                }
            }
        }
        else if (sequenceFileLoaded) {
            calculatorUse();
        }
        else if (seedInputted && !exactSeedFound) {
            findExactSeeds();
        }
        else if (exactSeedFound) {
            calculatorUse();
        }
        
        EndDrawing();
    }
    CloseWindow();
}

void findExactSeeds() {
    
    const char *enchantNameArray = "Protection;Fire_Protection;Feather_Falling;Blast_Protection;Projectile_Protection;Respiration;Aqua_Affinity;Thorns;Depth_Strider;Sharpness;Smite;Bane_of_Arthropods;Knockback;Fire_Aspect;Looting;Sweeping_Edge;Efficiency;Silk_Touch;Unbreaking;Fortune;Power;Punch;Flame;Infinity;Luck_of_the_Sea;Lure;Loyalty;Impaling;Riptide;Channeling;Multishot;Quick_Charge;Piercing;Density;Breach;Lunge;Curse_of_Binding;Curse_of_Vanishing;Frost_Walker;Mending";
    
    DrawText("Insert Observed Trade", 100, 50, 20, BLACK);
    
    if (failedToFindSeed) {
        DrawText("Seed Not Found, Try Again", 100, 70, 20, BLACK);
    }
    
    if (matches.matchesCount != 0) DrawText(TextFormat("Possible Seeds %d", matches.matchesCount), 100, 70, 20, BLACK);
    
    if (GuiButton((Rectangle){20, 200-64, 240, 32}, "Up")) {
        --scrollIndex;
        if (scrollIndex < 0) scrollIndex = 0;
    }
    if (GuiButton((Rectangle){20, 200+64, 240, 32}, "Down")) {
        ++scrollIndex;
        if (scrollIndex > Mending-2) scrollIndex = Mending-2;
    }
    
    GuiListView((Rectangle){20, 200-32, 240, 32*3}, enchantNameArray, &scrollIndex, &selectedEnchant);
    
    GuiSpinner((Rectangle){300, 200, 128, 32}, "Price", &selectedPrice, 5, 64, true);
    
    GuiSpinner((Rectangle){460, 200, 128, 32}, "Level", &selectedLevel, 1, 5, false);
    
    if (matches.matchesCount != 0) {
        if (GuiButton((Rectangle){600/2 - 128, 200+120, 64, 32}, "None")) {
            for (int i = 0; i<matches.matchesCount; ++i) {
                findNextTrade(&matches.seeds[i], &trade);
            }
        }
    }
    
    if (GuiButton((Rectangle){600/2, 200+120, 64, 32}, "Match")) {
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
    
    const char *enchantNameArray = "Protection;Fire_Protection;Feather_Falling;Blast_Protection;Projectile_Protection;Respiration;Aqua_Affinity;Thorns;Depth_Strider;Sharpness;Smite;Bane_of_Arthropods;Knockback;Fire_Aspect;Looting;Sweeping_Edge;Efficiency;Silk_Touch;Unbreaking;Fortune;Power;Punch;Flame;Infinity;Luck_of_the_Sea;Lure;Loyalty;Impaling;Riptide;Channeling;Multishot;Quick_Charge;Piercing;Density;Breach;Lunge;Curse_of_Binding;Curse_of_Vanishing;Frost_Walker;Mending";
    
    DrawText("Insert Desired Trade", 100, 50, 20, BLACK);
    
    if (GuiButton((Rectangle){20, 200-64, 240, 32}, "Up")) {
        --scrollIndex;
        if (scrollIndex < 0) scrollIndex = 0;
    }
    if (GuiButton((Rectangle){20, 200+64, 240, 32}, "Down")) {
        ++scrollIndex;
        if (scrollIndex > Mending-2) scrollIndex = Mending-2;
    }
    
    GuiListView((Rectangle){20, 200-32, 240, 32*3}, enchantNameArray, &scrollIndex, &selectedEnchant);
    
    GuiSpinner((Rectangle){300, 200, 128, 32}, "Max Price", &selectedPrice, 5, 64, true);
    
    GuiSpinner((Rectangle){460, 200, 128, 32}, "Level", &selectedLevel, 1, 5, false);
    
    GuiCheckBox((Rectangle){600/2-240, 200+120, 32, 32}, "Save Log", &saveLog);
    
    if (GuiButton((Rectangle){600/2, 200+120, 64, 32}, "Search")) {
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
        if (saveLog) {
            if (SaveFileText("log.txt", logHolder)) {
                #if defined(PLATFORM_WEB)
                    emscripten_run_script(TextFormat("saveFileFromMEMFSToDisk('%s','%s')", "log.txt", GetFileName("log.txt")));
                #endif
            }
        }
    }
    
    if (advancesToDesiredTrade > 0) {
        if (GuiButton((Rectangle){600/2 + 128, 200+120, 64, 32}, "Done")) {
            mainSeedHolder = copySeedHolder;
            advancesToDesiredTrade = 0;
        }
    }
    
    if (advancesToDesiredTrade == -1) {
        DrawText("Trade Not Found In 50000 Advances", 100, 70, 20, BLACK);
    }
    else if (advancesToDesiredTrade > 0) {
        DrawText(TextFormat("Advances Required %d", advancesToDesiredTrade), 100, 70, 20, BLACK);
    }
}                                