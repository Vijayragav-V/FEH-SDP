/* Name: Fadumo Awil and Vijay Varadarajan */
/* Date: 11/29/2026 */
/* Assignment: SDP 4 */
/* Seat: XX Instructor: Osman Bulut Time: 10:20 */
#include <FEHLCD.h>
#include <FEHUtility.h>
#include <FEHKeyboard.h>
#include <FEHImages.h>
#include <FEHRandom.h>
#include <cstdlib>
#include <fstream>
#include <string>

struct Rect {
    int x, y, width, height;
};

bool Overlaps(Rect a, Rect b) {
    bool overlapX = a.x < b.x + b.width && b.x < a.x + a.width;
    bool overlapY = a.y < b.y + b.height && b.y < a.y + a.height;
    return overlapX && overlapY;
}

class Platform {
public:
    Rect bounds;
    bool Blocks(Rect body) const { return Overlaps(bounds, body); }
};

struct LevelLayout {
    Platform solids[6];  // Ground, three pickup ledges, two obstacles.
    Rect hazards[2], exits[2];
    int startX[2];       // All players start on the ground at y = 202.
};

class Player {
public:
    Rect body = {0, 202, 13, 16};
    int direction = 0, verticalSpeed = 0, trash = 0;
    bool jump = false, jumpHeld = false, grounded = true, fastFall = false;
    bool Step(const LevelLayout& level, int dx, int dy);
};

const LevelLayout levels[] = {
    {
        {{0, 218, 320, 22}, {30, 182, 55, 8}, {106, 155, 58, 8}, {178, 181, 55, 8},
         {78, 204, 16, 14}, {210, 203, 16, 15}},  // last two solids are obstacles
        {{113, 212, 29, 6}, {237, 212, 27, 6}},  // polluted water
        {{272, 194, 18, 24}, {296, 194, 18, 24}},  // goal bins
        {14, 39}  // player starts
    },
    {
        // Reed Marsh: three low docks cross a flooded basin.
        {{0, 218, 320, 22}, {55, 186, 58, 8}, {126, 185, 78, 8}, {217, 175, 57, 8},
         {8, 213, 4, 5}, {284, 210, 9, 8}},  // last two solids are obstacles
        {{73, 211, 114, 7}, {187, 211, 72, 7}},  // polluted water
        {{271, 194, 18, 24}, {297, 194, 18, 24}},  // goal bins
        {14, 39}  // player starts
    },
    {
        // High Ridge: start on the right and climb back left to the summit.
        {{0, 218, 320, 22}, {193, 177, 76, 8}, {112, 142, 76, 8}, {26, 106, 79, 8},
         {176, 205, 11, 13}, {72, 196, 13, 22}},  // last two solids are obstacles
        {{96, 211, 48, 7}, {199, 211, 38, 7}},  // polluted water
        {{28, 82, 18, 24}, {85, 82, 18, 24}},  // goal bins
        {302, 280}  // player starts
    }
};

const int levelCount = 3;
const int pickupsPerPlayer = 3;
const unsigned int playerColors[2] = {CYAN, ORANGE};

enum MenuChoice { NEXT_LEVEL, RETRY, REPLAY, MAIN_MENU };

int LoadFirstLevel() { return 0; }

bool HitsEitherPlayer(Rect area, const Player players[]) {
    return Overlaps(players[0].body, area) || Overlaps(players[1].body, area);
}

bool CheckHazardCollision(const LevelLayout& level, const Player players[]) {
    for (Rect spill : level.hazards)
        if (HitsEitherPlayer(spill, players)) return true;
    return false;
}

bool CheckPlayersAtExit(const LevelLayout& level, const Player players[]) {
    for (int i = 0; i < 2; ++i) {
        if (players[i].trash < pickupsPerPlayer) return false;
        if (!Overlaps(players[i].body, level.exits[i])) return false;
    }
    return true;
}

bool CheckNextLevel(int level) { return level + 1 < levelCount; }
int LoadNextLevel(int level) { return level + 1; }  // Offered only when a level remains.

const unsigned int ink = 0x102C37, panel = 0x245164, mint = 0x8AE4AF;
const std::string names[] = {"Creekside", "Reed Marsh", "High Ridge"};
const unsigned int skies[] = {0x274C60, 0x374A50, 0x403E60};
const int limits[] = {90, 75, 60};

// These totals last until the program closes.
int levelsCleared = 0;
int attempts = 0;
int lastClearTime = 0;

void LevelComplete(int seconds) {
    ++levelsCleared;
    lastClearTime = seconds;
}

void Fill(Rect r, unsigned int color) {
    LCD.SetFontColor(color);
    LCD.FillRectangle(r.x, r.y, r.width, r.height);
}

void Label(const std::string& text, int center, int y, float scale = 1) {
    LCD.SetFontScale(scale);
    LCD.SetFontColor(WHITE);
    int width = static_cast<int>(12 * scale) * static_cast<int>(text.size());
    LCD.WriteAt(text, center - width / 2, y);
}

int Choose(const char* labels[], int count) {
    const int top = 232 - count * 32;
    for (int i = 0; i < count; i++) {
        int y = top + i * 32;
        Fill({50, y, 220, 28}, panel);
        Label(labels[i], 160, y + 5);
    }
    LCD.Update();

    int x, y;
    while (true) {
        while (LCD.Touch(&x, &y)) Sleep(10);
        while (!LCD.Touch(&x, &y)) Sleep(10);
        Rect tap = {x, y, 1, 1};
        for (int i = 0; i < count; ++i)
            if (Overlaps(tap, {50, top + i * 32, 220, 28})) {
                while (LCD.Touch(&x, &y)) Sleep(10);
                return i;
            }
    }
}

void Page(const std::string& title) {
    LCD.Clear(ink);
    Label(title,160,18);
    Fill({108,43,104,2},mint);
}

MenuChoice DisplayResults(int levelNumber, int seconds) {
    bool more = CheckNextLevel(levelNumber);
    if (more) Page("Level complete");
    else Page("Valley restored!");
    Label(names[levelNumber],160,54);
    Label(std::to_string(seconds) + " sec   |   " + "6/6 items",160,82);
    const char* options[] = {"Play again", "Main menu", "Next level"};
    int buttonCount = 2;
    if (more) buttonCount = 3;
    int result = Choose(options, buttonCount);
    if (result == 0) return REPLAY;
    if (result == 2) return NEXT_LEVEL;
    return MAIN_MENU;
}

// Move one pixel at a time so thin ledges block even a fast fall.
bool Player::Step(const LevelLayout& layout, int dx, int dy) {
    Rect next = body;
    next.x += dx;
    next.y += dy;
    if (next.x < 0 || next.x + next.width > 320 || next.y < 52) return false;
    for (const Platform& solid : layout.solids)
        if (solid.Blocks(next)) return false;

    body = next;
    return true;
}

void LoadPlayers(Player players[], const LevelLayout& level) {
    for (int i = 0; i < 2; ++i) {
        players[i] = Player();
        players[i].body.x = level.startX[i];
    }
}

double StartTimer() { return TimeNow(); }
bool CheckTimeExpired(int remaining) { return remaining <= 0; }

void MovePlayers(Player players[], const LevelLayout& level) {
    for (int i = 0; i < 2; ++i) {
        Player& p = players[i];
        for (int n = 0; n < 3 && p.direction != 0; ++n)
            if (!p.Step(level, p.direction, 0)) break;
        if (p.jump && !p.jumpHeld && p.grounded) p.verticalSpeed = -12;
        p.jumpHeld = p.jump;
    }
}

void ApplyGravity(Player players[], const LevelLayout& level) {
    for (int i = 0; i < 2; ++i) {
        Player& p = players[i];
        if (p.fastFall && p.verticalSpeed >= 0) p.verticalSpeed += 3;
        else ++p.verticalSpeed;
        if (p.verticalSpeed > 10) p.verticalSpeed = 10;
        int dy = 1;
        if (p.verticalSpeed < 0) dy = -1;
        p.grounded = false;
        for (int n = 0; n < std::abs(p.verticalSpeed); ++n) {
            if (!p.Step(level, 0, dy)) {
                p.grounded = dy > 0;
                p.verticalSpeed = 0;
                break;
            }
        }
    }
}

struct Pickup {
    Rect box;
    int kind;
    bool collected = false;
};

void LoadTrash(Pickup items[][3], const LevelLayout& level) {
    for (int owner = 0; owner < 2; ++owner) {
        for (int k = 0; k < pickupsPerPlayer; ++k) {
            Rect ledge = level.solids[k + 1].bounds;
            int center = ledge.x + ledge.width / 4;
            if (owner == 1) center = ledge.x + 3 * ledge.width / 4;
            items[owner][k] = {{center - 8, ledge.y - 16, 16, 16}, Random.RandInt() % 4};
        }
    }
}

void CollectTrash(Pickup items[][3], Player players[]) {
    for (int i = 0; i < 2; ++i) {
        for (Pickup& item : items[i]) {
            if (!item.collected && Overlaps(players[i].body, item.box)) {
                item.collected = true;
                ++players[i].trash;
            }
        }
    }
}

struct OilDrum {
    Rect body;
    int left, right;       // Turn around at these x coordinates.
    int framesPerPixel;
    int direction = 1;
};

// Starting positions and patrol limits on each level's platforms.
const int drumCounts[] = {1, 1, 2};
const OilDrum startingDrums[3][2] = {
    {{{150,207,12,11}, 150,185,3}},
    {{{129,174,12,11}, 129,189,2}},
    {{{195,166,12,11}, 195,254,2}, {{115,131,12,11}, 115,174,1}}
};

void MoveDrums(OilDrum drums[], int count, int frame) {
    for (int i = 0; i < count; ++i) {
        OilDrum& drum = drums[i];
        if (frame % drum.framesPerPixel == 0) {
            drum.body.x += drum.direction;
            if (drum.body.x == drum.right) drum.direction = -1;
            if (drum.body.x == drum.left) drum.direction = 1;
        }
    }
}

Rect Control(int player, int key) {
    return {6 + player * 204 + key * 36, 28, 32, 22};
}

void ReadPlayerInput(Player players[]) {
    const Key left[] = {KEY_A, KEY_LEFT};
    const Key right[] = {KEY_D, KEY_RIGHT};
    const Key jump[] = {KEY_W, KEY_UP};
    const Key down[] = {KEY_S, KEY_DOWN};

    int x = 0, y = 0;
    bool touched = LCD.Touch(&x, &y, false);
    Rect finger = {x, y, 1, 1};

    for (int i = 0; i < 2; ++i) {
        bool goLeft = Keyboard.isPressed(left[i]);
        bool goRight = Keyboard.isPressed(right[i]);
        players[i].jump = Keyboard.isPressed(jump[i]);
        players[i].fastFall = Keyboard.isPressed(down[i]);
        if (touched) {
            if (Overlaps(finger, Control(i, 0))) goLeft = true;
            if (Overlaps(finger, Control(i, 1))) players[i].jump = true;
            if (Overlaps(finger, Control(i, 2))) goRight = true;
        }
        players[i].direction = 0;
        if (goLeft) --players[i].direction;
        if (goRight) ++players[i].direction;
    }
}

bool PlayAgain(MenuChoice choice) {
    return choice == REPLAY;
}

MenuChoice GameOver(bool hitOilDrum) {
    Page("Game over");
    if (hitOilDrum) Label("Hit an oil drum", 160, 60);
    else Label("Hit polluted water", 160, 60);
    const char* options[] = {"Retry level", "Replay from start", "Main menu"};
    int choice = Choose(options, 3);
    if (choice == 0) return RETRY;
    if (choice == 1) return REPLAY;
    return MAIN_MENU;
}

const int trashTypes = 4;
FEHImage trashImages[2][trashTypes];

FEHImage binImages[2];
FEHImage oilDrumImage;

void LoadSprites(const std::string& folder) {
    oilDrumImage.Open((folder + "sprites/oil_drum.png").c_str());
    const char* owner[] = {"cyan_", "amber_"};
    const char* files[] = {"bag.png", "can.png", "fish.png", "peel.png"};
    for (int i = 0; i < 2; ++i) {
        std::string prefix = folder + "sprites/" + owner[i];
        for (int k = 0; k < trashTypes; ++k)
            trashImages[i][k].Open((prefix + files[k]).c_str());
        binImages[i].Open((prefix + "bin.png").c_str());
    }
}

void DrawPlayer(int number, Rect p) {
    const char* arrows[] = {"<", "^", ">"};
    LCD.SetFontColor(playerColors[number]);
    LCD.FillCircle(p.x+6,p.y+4,4);
    Fill({p.x+2,p.y+7,9,7},playerColors[number]);
    Fill({p.x+6,p.y+3,3,2},ink);
    Fill({p.x+1,p.y+14,4,2},WHITE);
    Fill({p.x+8,p.y+14,4,2},WHITE);
    for (int k = 0; k < 3; ++k) {
        Rect r = Control(number,k);
        Fill(r,panel);
        Label(arrows[k],r.x+16,r.y+3);
    }
}

void DrawLevel(int levelNumber, const Player players[], const Pickup items[][3], int remaining, const OilDrum drums[]) {
    const LevelLayout& level = levels[levelNumber];
    LCD.Clear(skies[levelNumber]);
    for (const Platform& solid : level.solids) Fill(solid.bounds, mint);
    for (Rect spill : level.hazards) Fill(spill, 0xEE5966);
    for (int i = 0; i < 2; ++i) {
        for (const Pickup& item : items[i]) {
            if (!item.collected) trashImages[i][item.kind].Draw(item.box.x, item.box.y);
        }
    }

    for (int i = 0; i < drumCounts[levelNumber]; ++i)
        oilDrumImage.Draw(drums[i].body.x, drums[i].body.y);

    for (int i = 0; i < 2; i++) {
        Rect bin = level.exits[i];
        binImages[i].Draw(bin.x, bin.y);
        DrawPlayer(i, players[i].body);
    }
    Label("C " + std::to_string(players[0].trash) + "/3", 34, 4);
    Label("A " + std::to_string(players[1].trash) + "/3", 286, 4);
    Label(names[levelNumber] + " " + std::to_string(remaining) + "s", 160, 4);
    LCD.Update();
}

// Run one attempt. Each ending returns the player's next menu choice.
MenuChoice PlayLevel(int levelNumber) {
    const LevelLayout& level = levels[levelNumber];
    Player players[2];
    LoadPlayers(players, level);
    Pickup items[2][3];
    LoadTrash(items, level);
    OilDrum drums[2];
    int drumCount = drumCounts[levelNumber];
    for (int i = 0; i < drumCount; ++i) drums[i] = startingDrums[levelNumber][i];
    double start = StartTimer();
    ++attempts;

    int frame = 0;
    while (true) {
        int elapsed = static_cast<int>(TimeNow() - start);
        int remaining = limits[levelNumber] - elapsed;
        if (CheckTimeExpired(remaining)) return RETRY;

        DrawLevel(levelNumber, players, items, remaining, drums);
        ReadPlayerInput(players);
        MovePlayers(players, level);
        ApplyGravity(players, level);
        CollectTrash(items, players);

        for (int i = 0; i < drumCount; ++i) {
            if (HitsEitherPlayer(drums[i].body, players))
                return GameOver(true);
        }
        if (CheckHazardCollision(level, players)) return GameOver(false);
        if (CheckPlayersAtExit(level, players)) {
            LevelComplete(elapsed);
            return DisplayResults(levelNumber, elapsed);
        }
        ++frame;
        MoveDrums(drums, drumCount, frame);
        Sleep(16);
    }
}

void Play_Game() {
    int levelNumber = LoadFirstLevel();
    while (true) {
        MenuChoice choice = PlayLevel(levelNumber);
        if (choice == MAIN_MENU) return;
        if (choice == NEXT_LEVEL) levelNumber = LoadNextLevel(levelNumber);
        if (PlayAgain(choice)) levelNumber = LoadFirstLevel();
        // Retry starts another attempt with the same level number.
    }
}

int main() {
    // Support launching from the project or its parent workspace.
    std::string folder = "";
    std::ifstream titleFile("valley.png");
    if (!titleFile.good()) folder = "SDP_Simulator/";
    const char* menu[] = {"Play", "Statistics", "Controls", "Credits", "Quit"};
    const char* back[] = {"Main menu"};
    Random.Seed();
    FEHImage title((folder + "valley.png").c_str());
    LoadSprites(folder);
    while (true) {
        LCD.Clear(ink);
        title.Draw(0,0);
        Label("EcoQuest",160,26,1.5);
        int choice = Choose(menu, 5);
        if (choice == 4) return 0;
        if (choice == 0) { Play_Game(); continue; }
        if (choice == 1) {
            Page("Session statistics");
            Label("Level clears  " + std::to_string(levelsCleared),160,65);
            Label("Attempts  " + std::to_string(attempts),160,94);
            Label("Trash recovered  " + std::to_string(levelsCleared * 2 * pickupsPerPlayer),160,123);
            Label("Last clear  " + std::to_string(lastClearTime) + "s",160,152);
        } else if (choice == 2) {
            Page("How to play");
            Label("Cyan: A/D move, W jump",160,54);
            Label("Amber: arrows, Up jumps",160,77);
            Label("S / Down: fall faster",160,100);
            Label("Avoid spills and oil drums",160,123);
            Label("Match the outline color",160,146);
            Label("Both reach matching bins.",160,169);
        } else {
            Page("Credits");
            Label("Fadumo Awil",160,65);
            Label("Vijay Varadarajan",160,91);
            Label("Game inspirations",160,127);
            Label("Super Mario Run",160,150);
            Label("Fireboy and Watergirl",160,173);
        }
        Choose(back, 1);
    }
}
