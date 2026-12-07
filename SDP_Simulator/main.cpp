
/* Name: Fadumo Awil and Vijay Varadarajan */
/* Date: 11/29/2026 */
/* Assignment: SDP 5 */
/* Seat: XX Instructor: Osman Bulut Time: 10:20 */

#include <FEHLCD.h>
#include <FEHUtility.h>
#include <FEHKeyboard.h>
#include <FEHImages.h>
#include <FEHRandom.h>
#include <cstdlib>
#include <fstream>
#include <string>

// Rectangle structure
struct Rect {
    int x, y, width, height;
};

// Check if two rectangles overlap
bool Overlaps(Rect a, Rect b) {
    bool overlapX = a.x < b.x + b.width && b.x < a.x + a.width;
    bool overlapY = a.y < b.y + b.height && b.y < a.y + a.height;

    return overlapX && overlapY;
}

// Level information
struct LevelLayout {
    Rect solids[6];
    Rect hazards[2];
    Rect exits[2];
    int startX[2];
};

// Player information
struct Player {
    Rect body = {0, 202, 13, 16};

    int direction = 0;
    int verticalSpeed = 0;
    int trash = 0;

    bool jump = false;
    bool jumpHeld = false;
    bool grounded = true;
    bool fastFall = false;

    bool Step(LevelLayout level, int dx, int dy);
};

// Level layouts
LevelLayout levels[] = {
    {
        {
            {0, 218, 320, 22},
            {30, 182, 55, 8},
            {106, 155, 58, 8},
            {178, 181, 55, 8},
            {78, 204, 16, 14},
            {210, 203, 16, 15}
        },
        {
            {113, 212, 29, 6},
            {237, 212, 27, 6}
        },
        {
            {272, 194, 18, 24},
            {296, 194, 18, 24}
        },
        {14, 39}
    },

    {
        {
            {0, 218, 320, 22},
            {55, 186, 58, 8},
            {126, 185, 78, 8},
            {217, 175, 57, 8},
            {8, 213, 4, 5},
            {284, 210, 9, 8}
        },
        {
            {73, 211, 114, 7},
            {187, 211, 72, 7}
        },
        {
            {271, 194, 18, 24},
            {297, 194, 18, 24}
        },
        {14, 39}
    },

    {
        {
            {0, 218, 320, 22},
            {193, 177, 76, 8},
            {112, 142, 76, 8},
            {26, 106, 79, 8},
            {176, 205, 11, 13},
            {72, 196, 13, 22}
        },
        {
            {96, 211, 48, 7},
            {199, 211, 38, 7}
        },
        {
            {28, 82, 18, 24},
            {85, 82, 18, 24}
        },
        {302, 280}
    }
};

int levelCount = 3;
int pickupsPerPlayer = 3;

unsigned int playerColors[2] = {CYAN, ORANGE};

// Menu choices
int NEXT_LEVEL = 0;
int RETRY = 1;
int REPLAY = 2;
int MAIN_MENU = 3;

// Game statistics
int levelsCleared = 0;
int attempts = 0;
int lastClearTime = 0;

// Colors
unsigned int ink = 0x102C37;
unsigned int panel = 0x245164;
unsigned int mint = 0x8AE4AF;

std::string names[3] = {
    "Creekside",
    "Reed Marsh",
    "High Ridge"
};

unsigned int skies[3] = {
    0x274C60,
    0x374A50,
    0x403E60
};

int limits[3] = {90, 75, 60};

// Record a completed level
void LevelComplete(int seconds) {
    levelsCleared++;
    lastClearTime = seconds;
}

// Draw a filled rectangle
void Fill(Rect r, unsigned int color) {
    LCD.SetFontColor(color);
    LCD.FillRectangle(r.x, r.y, r.width, r.height);
}

// Display centered text
void Label(std::string text, int center, int y, float scale = 1) {
    LCD.SetFontScale(scale);
    LCD.SetFontColor(WHITE);

    int width = 12 * scale * text.size();

    LCD.WriteAt(text, center - width / 2, y);
}

// Display menu options and return the selected option
int Choose(std::string labels[], int count) {
    int top = 232 - count * 32;

    for (int i = 0; i < count; i++) {
        int y = top + i * 32;

        Fill({50, y, 220, 28}, panel);
        Label(labels[i], 160, y + 5);
    }

    LCD.Update();

    int x, y;

    while (true) {

        while (LCD.Touch(&x, &y)) {
            Sleep(10);
        }

        while (!LCD.Touch(&x, &y)) {
            Sleep(10);
        }

        Rect tap = {x, y, 1, 1};

        for (int i = 0; i < count; i++) {
            Rect button = {50, top + i * 32, 220, 28};

            if (Overlaps(tap, button)) {

                while (LCD.Touch(&x, &y)) {
                    Sleep(10);
                }

                return i;
            }
        }
    }
}

// Display a page title
void Page(std::string title) {
    LCD.Clear(ink);

    Label(title, 160, 18);

    Fill({108, 43, 104, 2}, mint);
}

// Check whether another level exists
bool CheckNextLevel(int level) {
    return level + 1 < levelCount;
}

// Get the next level
int LoadNextLevel(int level) {
    return level + 1;
}

// Display the results after completing a level
int DisplayResults(int levelNumber, int seconds) {

    bool more = CheckNextLevel(levelNumber);

    if (more) {
        Page("Level complete");
    }
    else {
        Page("Valley restored!");
    }

    Label(names[levelNumber], 160, 54);

    Label(
        std::to_string(seconds) + " sec   |   6/6 items",
        160,
        82
    );

    std::string options[3] = {
        "Play again",
        "Main menu",
        "Next level"
    };

    int buttonCount = 2;

    if (more) {
        buttonCount = 3;
    }

    int result = Choose(options, buttonCount);

    if (result == 0) {
        return REPLAY;
    }

    if (result == 2) {
        return NEXT_LEVEL;
    }

    return MAIN_MENU;
}

// Move the player and check for collisions
bool Player::Step(LevelLayout level, int dx, int dy) {

    Rect next = body;

    next.x += dx;
    next.y += dy;

    if (next.x < 0 ||
        next.x + next.width > 320 ||
        next.y < 52) {
        return false;
    }

    for (int i = 0; i < 6; i++) {

        if (Overlaps(level.solids[i], next)) {
            return false;
        }
    }

    body = next;

    return true;
}

// Reset both players at the beginning of a level
void LoadPlayers(Player players[], LevelLayout level) {

    for (int i = 0; i < 2; i++) {

        players[i] = Player();

        players[i].body.x = level.startX[i];
    }
}

// Start the game timer
double StartTimer() {
    return TimeNow();
}

// Check whether time has run out
bool CheckTimeExpired(int remaining) {
    return remaining <= 0;
}

// Move players horizontally and handle jumping
void MovePlayers(Player players[], LevelLayout level) {

    for (int i = 0; i < 2; i++) {

        for (int n = 0; n < 3 && players[i].direction != 0; n++) {

            if (!players[i].Step(level, players[i].direction, 0)) {
                break;
            }
        }

        if (players[i].jump &&
            !players[i].jumpHeld &&
            players[i].grounded) {

            players[i].verticalSpeed = -12;
        }

        players[i].jumpHeld = players[i].jump;
    }
}

// Apply gravity and handle falling
void ApplyGravity(Player players[], LevelLayout level) {

    for (int i = 0; i < 2; i++) {

        if (players[i].fastFall &&
            players[i].verticalSpeed >= 0) {

            players[i].verticalSpeed += 3;
        }
        else {
            players[i].verticalSpeed++;
        }

        if (players[i].verticalSpeed > 10) {
            players[i].verticalSpeed = 10;
        }

        int dy = 1;

        if (players[i].verticalSpeed < 0) {
            dy = -1;
        }

        players[i].grounded = false;

        for (int n = 0;
             n < abs(players[i].verticalSpeed);
             n++) {

            if (!players[i].Step(level, 0, dy)) {

                if (dy > 0) {
                    players[i].grounded = true;
                }

                players[i].verticalSpeed = 0;

                break;
            }
        }
    }
}

// Pickup information
struct Pickup {
    Rect box;
    int kind;
    bool collected = false;
};

// Create the trash pickups for both players
void LoadTrash(Pickup items[][3], LevelLayout level) {

    for (int owner = 0; owner < 2; owner++) {

        for (int k = 0; k < pickupsPerPlayer; k++) {

            Rect ledge = level.solids[k + 1];

            int center = ledge.x + ledge.width / 4;

            if (owner == 1) {
                center = ledge.x + 3 * ledge.width / 4;
            }

            items[owner][k].box = {
                center - 8,
                ledge.y - 16,
                16,
                16
            };

            items[owner][k].kind = Random.RandInt() % 4;

            items[owner][k].collected = false;
        }
    }
}

// Collect trash when a player touches it
void CollectTrash(Pickup items[][3], Player players[]) {

    for (int i = 0; i < 2; i++) {

        for (int k = 0; k < 3; k++) {

            if (!items[i][k].collected &&
                Overlaps(players[i].body, items[i][k].box)) {

                items[i][k].collected = true;

                players[i].trash++;
            }
        }
    }
}

// Oil drum information
struct OilDrum {
    Rect body;

    int left;
    int right;

    int framesPerPixel;

    int direction = 1;
};

// Oil drum starting positions for each level
int drumCounts[3] = {1, 1, 2};

OilDrum startingDrums[3][2] = {

    {
        {{150, 207, 12, 11}, 150, 185, 3}
    },

    {
        {{129, 174, 12, 11}, 129, 189, 2}
    },

    {
        {{195, 166, 12, 11}, 195, 254, 2},
        {{115, 131, 12, 11}, 115, 174, 1}
    }
};

// Move the oil drums back and forth
void MoveDrums(OilDrum drums[], int count, int frame) {

    for (int i = 0; i < count; i++) {

        if (frame % drums[i].framesPerPixel == 0) {

            drums[i].body.x += drums[i].direction;

            if (drums[i].body.x == drums[i].right) {
                drums[i].direction = -1;
            }

            if (drums[i].body.x == drums[i].left) {
                drums[i].direction = 1;
            }
        }
    }
}

// Check whether either player touches a rectangle
bool HitsEitherPlayer(Rect area, Player players[]) {

    if (Overlaps(players[0].body, area)) {
        return true;
    }

    if (Overlaps(players[1].body, area)) {
        return true;
    }

    return false;
}

// Check for polluted water collisions
bool CheckHazardCollision(LevelLayout level, Player players[]) {

    for (int i = 0; i < 2; i++) {

        if (HitsEitherPlayer(level.hazards[i], players)) {
            return true;
        }
    }

    return false;
}

// Check whether both players have reached their bins
bool CheckPlayersAtExit(LevelLayout level, Player players[]) {

    for (int i = 0; i < 2; i++) {

        if (players[i].trash < pickupsPerPlayer) {
            return false;
        }

        if (!Overlaps(players[i].body, level.exits[i])) {
            return false;
        }
    }

    return true;
}

// Set the touchscreen control positions
Rect Control(int player, int key) {

    return {
        6 + player * 204 + key * 36,
        28,
        32,
        22
    };
}

// Read keyboard and touchscreen input
void ReadPlayerInput(Player players[]) {

    Key left[2] = {KEY_A, KEY_LEFT};
    Key right[2] = {KEY_D, KEY_RIGHT};
    Key jump[2] = {KEY_W, KEY_UP};
    Key down[2] = {KEY_S, KEY_DOWN};

    int x = 0;
    int y = 0;

    bool touched = LCD.Touch(&x, &y, false);

    Rect finger = {x, y, 1, 1};

    for (int i = 0; i < 2; i++) {

        bool goLeft = Keyboard.isPressed(left[i]);

        bool goRight = Keyboard.isPressed(right[i]);

        players[i].jump = Keyboard.isPressed(jump[i]);

        players[i].fastFall = Keyboard.isPressed(down[i]);

        if (touched) {

            if (Overlaps(finger, Control(i, 0))) {
                goLeft = true;
            }

            if (Overlaps(finger, Control(i, 1))) {
                players[i].jump = true;
            }

            if (Overlaps(finger, Control(i, 2))) {
                goRight = true;
            }
        }

        players[i].direction = 0;

        if (goLeft) {
            players[i].direction--;
        }

        if (goRight) {
            players[i].direction++;
        }
    }
}

// Check whether the player selected replay
bool PlayAgain(int choice) {

    return choice == REPLAY;
}

// Display the game-over screen
int GameOver(bool hitOilDrum) {

    Page("Game over");

    if (hitOilDrum) {
        Label("Hit an oil drum", 160, 60);
    }
    else {
        Label("Hit polluted water", 160, 60);
    }

    std::string options[3] = {
        "Retry level",
        "Replay from start",
        "Main menu"
    };

    int choice = Choose(options, 3);

    if (choice == 0) {
        return RETRY;
    }

    if (choice == 1) {
        return REPLAY;
    }

    return MAIN_MENU;
}

// Load game images
int trashTypes = 4;

FEHImage trashImages[2][4];

FEHImage binImages[2];

FEHImage oilDrumImage;

// Load all sprites from the sprites folder
void LoadSprites(std::string folder) {

    oilDrumImage.Open(
        (folder + "sprites/oil_drum.png").c_str()
    );

    std::string owner[2] = {
        "cyan_",
        "amber_"
    };

    std::string files[4] = {
        "bag.png",
        "can.png",
        "fish.png",
        "peel.png"
    };

    for (int i = 0; i < 2; i++) {

        std::string prefix = folder + "sprites/" + owner[i];

        for (int k = 0; k < trashTypes; k++) {

            trashImages[i][k].Open(
                (prefix + files[k]).c_str()
            );
        }

        binImages[i].Open(
            (prefix + "bin.png").c_str()
        );
    }
}

// Draw a player and their touchscreen controls
void DrawPlayer(int number, Rect p) {

    std::string arrows[3] = {
        "<",
        "^",
        ">"
    };

    LCD.SetFontColor(playerColors[number]);

    LCD.FillCircle(p.x + 6, p.y + 4, 4);

    Fill(
        {p.x + 2, p.y + 7, 9, 7},
        playerColors[number]
    );

    Fill(
        {p.x + 6, p.y + 3, 3, 2},
        ink
    );

    Fill(
        {p.x + 1, p.y + 14, 4, 2},
        WHITE
    );

    Fill(
        {p.x + 8, p.y + 14, 4, 2},
        WHITE
    );

    for (int k = 0; k < 3; k++) {

        Rect r = Control(number, k);

        Fill(r, panel);

        Label(arrows[k], r.x + 16, r.y + 3);
    }
}

// Draw the entire level
void DrawLevel(
    int levelNumber,
    Player players[],
    Pickup items[][3],
    int remaining,
    OilDrum drums[]
) {

    LevelLayout level = levels[levelNumber];

    LCD.Clear(skies[levelNumber]);

    // Draw platforms
    for (int i = 0; i < 6; i++) {
        Fill(level.solids[i], mint);
    }

    // Draw polluted water
    for (int i = 0; i < 2; i++) {
        Fill(level.hazards[i], 0xEE5966);
    }

    // Draw trash pickups
    for (int i = 0; i < 2; i++) {

        for (int k = 0; k < 3; k++) {

            if (!items[i][k].collected) {

                trashImages[i][items[i][k].kind].Draw(
                    items[i][k].box.x,
                    items[i][k].box.y
                );
            }
        }
    }

    // Draw oil drums
    for (int i = 0; i < drumCounts[levelNumber]; i++) {

        oilDrumImage.Draw(
            drums[i].body.x,
            drums[i].body.y
        );
    }

    // Draw bins and players
    for (int i = 0; i < 2; i++) {

        Rect bin = level.exits[i];

        binImages[i].Draw(bin.x, bin.y);

        DrawPlayer(i, players[i].body);
    }

    // Display player scores and timer
    Label(
        "C " + std::to_string(players[0].trash) + "/3",
        34,
        4
    );

    Label(
        "A " + std::to_string(players[1].trash) + "/3",
        286,
        4
    );

    Label(
        names[levelNumber] + " " +
        std::to_string(remaining) + "s",
        160,
        4
    );

    LCD.Update();
}

// Run one attempt at a level
int PlayLevel(int levelNumber) {

    LevelLayout level = levels[levelNumber];

    Player players[2];

    LoadPlayers(players, level);

    Pickup items[2][3];

    LoadTrash(items, level);

    OilDrum drums[2];

    int drumCount = drumCounts[levelNumber];

    for (int i = 0; i < drumCount; i++) {

        drums[i] = startingDrums[levelNumber][i];
    }

    double start = StartTimer();

    attempts++;

    int frame = 0;

    while (true) {

        int elapsed = TimeNow() - start;

        int remaining = limits[levelNumber] - elapsed;

        // Check the timer
        if (CheckTimeExpired(remaining)) {
            return RETRY;
        }

        // Draw the level
        DrawLevel(
            levelNumber,
            players,
            items,
            remaining,
            drums
        );

        // Read player input
        ReadPlayerInput(players);

        // Move players
        MovePlayers(players, level);

        // Apply gravity
        ApplyGravity(players, level);

        // Collect trash
        CollectTrash(items, players);

        // Check oil drum collisions
        for (int i = 0; i < drumCount; i++) {

            if (HitsEitherPlayer(drums[i].body, players)) {

                return GameOver(true);
            }
        }

        // Check polluted water collisions
        if (CheckHazardCollision(level, players)) {

            return GameOver(false);
        }

        // Check whether both players completed the level
        if (CheckPlayersAtExit(level, players)) {

            LevelComplete(elapsed);

            return DisplayResults(levelNumber, elapsed);
        }

        // Move oil drums
        frame++;

        MoveDrums(drums, drumCount, frame);

        Sleep(16);
    }
}

// Start and manage the game
void Play_Game() {

    int levelNumber = 0;

    while (true) {

        int choice = PlayLevel(levelNumber);

        if (choice == MAIN_MENU) {
            return;
        }

        if (choice == NEXT_LEVEL) {

            levelNumber = LoadNextLevel(levelNumber);
        }

        if (PlayAgain(choice)) {

            levelNumber = 0;
        }

        // RETRY keeps the same level number.
    }
}

// Main program
int main() {

    // Check whether the program is running from the project folder
    std::string folder = "";

    std::ifstream titleFile("valley.png");

    if (!titleFile.good()) {

        folder = "SDP_Simulator/";
    }

    std::string menu[5] = {
        "Play",
        "Statistics",
        "Controls",
        "Credits",
        "Quit"
    };

    std::string back[1] = {
        "Main menu"
    };

    // Initialize random numbers
    Random.Seed();

    // Load images
    FEHImage title((folder + "valley.png").c_str());

    LoadSprites(folder);

    while (true) {

        LCD.Clear(ink);

        title.Draw(0, 0);

        Label("EcoQuest", 160, 26, 1.5);

        int choice = Choose(menu, 5);

        // Quit the program
        if (choice == 4) {

            return 0;
        }

        // Start the game
        if (choice == 0) {

            Play_Game();

            continue;
        }

        // Statistics page
        if (choice == 1) {

            Page("Session statistics");

            Label(
                "Level clears  " +
                std::to_string(levelsCleared),
                160,
                65
            );

            Label(
                "Attempts  " +
                std::to_string(attempts),
                160,
                94
            );

            Label(
                "Trash recovered  " +
                std::to_string(
                    levelsCleared * 2 * pickupsPerPlayer
                ),
                160,
                123
            );

            Label(
                "Last clear  " +
                std::to_string(lastClearTime) + "s",
                160,
                152
            );
        }

        // Controls page
        else if (choice == 2) {

            Page("How to play");

            Label("Cyan: A/D move, W jump", 160, 54);

            Label("Amber: arrows, Up jumps", 160, 77);

            Label("S / Down: fall faster", 160, 100);

            Label("Avoid spills and oil drums", 160, 123);

            Label("Match the outline color", 160, 146);

            Label("Both reach matching bins.", 160, 169);
        }

        // Credits page
        else if (choice == 3) {

            Page("Credits");

            Label("Fadumo Awil lalalaYUHHH", 160, 65);

            Label("Vijay Varadarajan", 160, 91);

            Label("Game inspirations", 160, 127);

            Label("Super Mario Run", 160, 150);

            Label("Fireboy and Watergirl", 160, 173);
        }

        // Return to the main menu
        Choose(back, 1);
    }
}
