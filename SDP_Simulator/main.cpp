/* Name: Fadumo Awil and Vijay Varadarajan */
/* Date: 11/29/2026 */
/* Assignment: SDP 4 */
/* Seat: XX Instructor: Osman Bulut Time: 10:20 */
#include <FEHLCD.h>
#include <FEHUtility.h>
#include <FEHKeyboard.h>
#include <FEHImages.h>
#include <cstdlib>
#include <fstream>
#include <vector>
#include <string>

struct Rect
{
    int x, y, width, height;
};

bool Overlaps(const Rect& a, const Rect& b)
{
    return a.x < b.x + b.width && a.x + a.width > b.x
        && a.y < b.y + b.height && a.y + a.height > b.y;
}

class Platform {
public:
    Platform(int x, int y, int width, int height) : bounds{x, y, width, height} {}
    Rect Bounds() const { return bounds; }
    bool Blocks(Rect player) const { return Overlaps(bounds, player); }

private:
    Rect bounds;
};

struct SpawnPoint
{
    int x, y;
};

struct LevelLayout
{
    // Platforms and obstacles are solid terrain for movement and gravity.
    Platform platforms[4];
    Platform obstacles[2];
    Rect hazards[2];
    Rect exits[2];
    SpawnPoint starts[2];
};

struct PlayerInput {
    int direction;
    bool jump, fastFall;
};

class Player {
public:
    Player(int x = 0, int y = 0) : body{x, y, 13, 16} {}
    Rect Bounds() const { return body; }
    void Move(const LevelLayout& layout, const PlayerInput& input);
    void Fall(const LevelLayout& layout, bool fastFall);
    void CollectCan(int index, Rect can) {
        if (Overlaps(body, can)) cans[index] = true;
    }
    bool HasCan(int index) const { return cans[index]; }
    int CanCount() const;

private:
    Rect body;
    bool cans[3] = {};
    int verticalSpeed = 0;
    bool grounded = true, jumpHeld = false;
    bool Step(const LevelLayout& layout, int dx, int dy);
};

const LevelLayout levels[] = {
    {
        {{0, 218, 320, 22}, {30, 182, 55, 8}, {106, 155, 58, 8}, {178, 181, 55, 8}},
        {{78, 204, 16, 14}, {210, 203, 16, 15}},
        {{113, 212, 29, 6}, {237, 212, 27, 6}},
        {{272, 194, 18, 24}, {296, 194, 18, 24}},
        {{14, 202}, {39, 202}}
    },
    {
        // Reed Marsh: three low docks cross a flooded basin.
        {{0, 218, 320, 22}, {55, 186, 58, 8}, {126, 185, 78, 8}, {217, 175, 57, 8}},
        {{8, 213, 4, 5}, {284, 210, 9, 8}},
        {{73, 211, 114, 7}, {187, 211, 72, 7}},
        {{271, 194, 18, 24}, {297, 194, 18, 24}},
        {{14, 202}, {39, 202}}
    },
    {
        // High Ridge: start on the right and climb back left to the summit.
        {{0, 218, 320, 22}, {193, 177, 76, 8}, {112, 142, 76, 8}, {26, 106, 79, 8}},
        {{176, 205, 11, 13}, {72, 196, 13, 22}},
        {{96, 211, 48, 7}, {199, 211, 38, 7}},
        {{28, 82, 18, 24}, {85, 82, 18, 24}},
        {{302, 202}, {280, 202}}
    }
};

const int levelCount = 3;
const unsigned int playerColors[2] = {CYAN, ORANGE};

enum class LevelStatus { Playing, RestartRequested, Completed, Ended };
enum class ResultsChoice { NextLevel, RetryLevel, PlayAgain, Menu };

struct LevelState
{
    int levelIndex = 0;
    LevelStatus status = LevelStatus::Ended;

};

void LoadFirstLevel(LevelState& state)
{
    state.levelIndex = 0;
    state.status = LevelStatus::Playing;
}

// The gameplay loop handles restarting the attempt and resetting players and time.
bool CheckHazardCollision(LevelState& state, const Player players[])
{
    if (state.status != LevelStatus::Playing)
        return false;

    for (int i = 0; i < 2; ++i)
    {
        for (const Rect& hazard : levels[state.levelIndex].hazards)
        {
            if (Overlaps(players[i].Bounds(), hazard))
            {
                state.status = LevelStatus::RestartRequested;
                return true;
            }
        }
    }
    return false;
}

void LevelComplete(LevelState& state)
{
    if (state.status == LevelStatus::Playing)
        state.status = LevelStatus::Completed;
}

// One can per player on each of the three elevated platforms.
int Player::CanCount() const
{
    int total = 0;
    for (int i = 0; i < 3; ++i) {
        if (cans[i]) ++total;
    }
    return total;
}

bool CheckPlayersAtExit(LevelState& state, const Player players[])
{
    if (state.status != LevelStatus::Playing)
        return false;

    if (players[0].CanCount() != 3 || players[1].CanCount() != 3) return false;
    const LevelLayout& level = levels[state.levelIndex];
    if (!Overlaps(players[0].Bounds(), level.exits[0]) || !Overlaps(players[1].Bounds(), level.exits[1]))
        return false;

    LevelComplete(state);
    return true;
}

bool CheckNextLevel(const LevelState& state, ResultsChoice choice)
{
    return state.status == LevelStatus::Completed
        && choice == ResultsChoice::NextLevel && state.levelIndex + 1 < levelCount;
}

bool LoadNextLevel(LevelState& state)
{
    if (!CheckNextLevel(state, ResultsChoice::NextLevel))
        return false;

    ++state.levelIndex;
    state.status = LevelStatus::Playing;
    return true;
}

const unsigned int ink = 0x102C37, panel = 0x245164, mint = 0x8AE4AF;
const char* names[] = {"Creekside", "Reed Marsh", "High Ridge"};
const unsigned int skies[] = {0x274C60, 0x374A50, 0x403E60};
const int limits[] = {90, 75, 60};

struct Session {
    int clears = 0, attempts = 0, litter = 0, lastTime = 0;
} stats;

void Fill(Rect r, unsigned int color)
{
    LCD.SetFontColor(color);
    LCD.FillRectangle(r.x, r.y, r.width, r.height);
}

void Label(const std::string& text, int center, int y, float scale = 1)
{
    LCD.SetFontScale(scale);
    LCD.SetFontColor(WHITE);
    int width = static_cast<int>(12 * scale) * static_cast<int>(text.size());
    LCD.WriteAt(text, center - width / 2, y);
}

struct Button {
    Rect box;
    std::string text;
};

int Choose(const std::vector<Button>& buttons)
{
    for (const Button& b : buttons) {
        Fill(b.box, panel);
        Label(b.text, b.box.x + b.box.width / 2, b.box.y + (b.box.height - 17) / 2);
    }
    LCD.Update();
    int x, y;
    while (LCD.Touch(&x, &y)) Sleep(10);
    while (true) {
        while (!LCD.Touch(&x, &y)) Sleep(10);
        Rect tap{x,y,1,1};
        while (LCD.Touch(&x, &y)) Sleep(10);
        for (size_t i = 0; i < buttons.size(); ++i)
            if (Overlaps(tap, buttons[i].box)) return i;
    }
}

void Page(const std::string& title)
{
    LCD.Clear(ink);
    Label(title,160,18);
    Fill({108,43,104,2},mint);
}

ResultsChoice DisplayResults(const LevelState& state, int seconds, int litter)
{
    bool more = CheckNextLevel(state, ResultsChoice::NextLevel);
    Page(more ? "Level complete" : "Valley restored!");
    Label(names[state.levelIndex],160,54);
    Label(std::to_string(seconds) + " sec   |   " + std::to_string(litter) + "/6 cans",160,82);
    std::vector<Button> options = {{{52,159,216,30},"Play again"},{{52,196,216,30},"Main menu"}};
    if (more) options.push_back({{52,122,216,30},"Next level"});
    int result = Choose(options);
    if (result == 2) return ResultsChoice::NextLevel;
    return result == 0 ? ResultsChoice::PlayAgain : ResultsChoice::Menu;
}

// Move one pixel at a time so thin ledges block even a fast fall.
bool Player::Step(const LevelLayout& layout, int dx, int dy)
{
    Rect next = body;
    next.x += dx;
    next.y += dy;
    if (next.x < 0 || next.x + next.width > 320 || next.y < 52) return false;
    for (const Platform& solid : layout.platforms) if (solid.Blocks(next)) return false;
    for (const Platform& solid : layout.obstacles) if (solid.Blocks(next)) return false;
    body = next;
    return true;
}


void LoadPlayers(Player players[], const LevelLayout& layout)
{
    for (int i = 0; i < 2; ++i)
        players[i] = Player(layout.starts[i].x, layout.starts[i].y);
}

struct Countdown {
    double start;
    int duration;
};

Countdown StartTimer(const LevelState& state)
{
    return {TimeNow(), limits[state.levelIndex]};
}

bool CheckTimeExpired(LevelState& state, const Countdown& timer, int elapsed)
{
    if (elapsed < timer.duration) return false;
    state.status = LevelStatus::RestartRequested;
    return true;
}

void Player::Move(const LevelLayout& layout, const PlayerInput& input)
{
    for (int n = 0; n < 3 && input.direction; ++n)
        if (!Step(layout, input.direction, 0)) break;
    if (input.jump && !jumpHeld && grounded) verticalSpeed = -12;
    jumpHeld = input.jump;
}

void MovePlayers(Player players[], const LevelLayout& layout, const PlayerInput inputs[])
{
    for (int i = 0; i < 2; ++i)
        players[i].Move(layout, inputs[i]);
}

void Player::Fall(const LevelLayout& layout, bool fastFall)
{
    int acceleration = fastFall && verticalSpeed >= 0 ? 3 : 1;
    verticalSpeed += acceleration;
    if (verticalSpeed > 10) verticalSpeed = 10;
    grounded = false;
    for (int n = 0; n < std::abs(verticalSpeed); ++n) {
        if (!Step(layout, 0, verticalSpeed > 0 ? 1 : -1)) {
            grounded = verticalSpeed > 0;
            verticalSpeed = 0;
            break;
        }
    }
}

void ApplyGravity(Player players[], const LevelLayout& layout, const PlayerInput inputs[])
{
    for (int i = 0; i < 2; ++i)
        players[i].Fall(layout, inputs[i].fastFall);
}

Rect Can(const LevelLayout& layout, int index, int owner)
{
    Rect ledge = layout.platforms[index + 1].Bounds();
    return {ledge.x + ledge.width * (owner == 0 ? 1 : 3) / 4 - 3, ledge.y - 9, 7, 9};
}

void CollectCans(const LevelLayout& level, Player players[])
{
    for (int owner = 0; owner < 2; ++owner) {
        for (int k = 0; k < 3; ++k) {
            Rect can = Can(level, k, owner);
            players[owner].CollectCan(k, can);
        }
    }
}

// Each brush stays on its supporting platform, including at both turnarounds.
struct BrushRoute { int platform, leftInset, rightInset, framesPerPixel; };
const std::vector<BrushRoute> routes[] = {
    {{0, 150, 123, 3}},
    {{2, 3, 3, 2}},
    {{1, 2, 3, 2}, {2, 3, 2, 1}}
};

Rect BrushAt(const LevelLayout& layout, const BrushRoute& route, int frame)
{
    Rect deck = layout.platforms[route.platform].Bounds();
    int left = deck.x + route.leftInset;
    int right = deck.x + deck.width - 12 - route.rightInset;
    int span = right - left;
    // Travel to the right edge, then count back toward the left edge.
    int distance = (frame / route.framesPerPixel) % (2 * span);
    if (distance > span) distance = 2 * span - distance;
    return {left + distance, deck.y - 11, 12, 11};
}

void DrawBrush(Rect r, int frame)
{
    Fill({r.x+1,r.y+2,10,6},0xCA618A);
    Fill({r.x+3,r.y,6,2},0xF9ADD1);
    Fill({r.x+3,r.y+4,6,2},ink);
    int shift = (frame / 5) % 2;
    for (int x = 0; x < 10; x += 3)
        Fill({r.x+x+shift,r.y+8,2,3},WHITE);
}

Rect Control(int player, int key)
{
    return {6 + player * 204 + key * 36, 28, 32, 22};
}

void ReadPlayerInput(PlayerInput inputs[])
{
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
        inputs[i].jump = Keyboard.isPressed(jump[i]);
        inputs[i].fastFall = Keyboard.isPressed(down[i]);
        if (touched) {
            if (Overlaps(finger, Control(i, 0))) goLeft = true;
            if (Overlaps(finger, Control(i, 1))) inputs[i].jump = true;
            if (Overlaps(finger, Control(i, 2))) goRight = true;
        }
        inputs[i].direction = 0;
        if (goLeft) --inputs[i].direction;
        if (goRight) ++inputs[i].direction;
    }
}

bool PlayAgain(ResultsChoice choice)
{
    return choice == ResultsChoice::PlayAgain;
}

ResultsChoice GameOver(LevelState& state, bool hitBrush)
{
    state.status = LevelStatus::Ended;
    Page("Game over");
    Label(hitBrush ? "Caught by a scrubber" : "Hit polluted water", 160, 60);
    int choice = Choose({{{50,91,220,32},"Retry level"}, {{50,138,220,32},"Replay from start"},
                         {{50,185,220,32},"Main menu"}});
    if (choice == 0) {
        state.status = LevelStatus::RestartRequested;
        return ResultsChoice::RetryLevel;
    }
    return choice == 1 ? ResultsChoice::PlayAgain : ResultsChoice::Menu;
}

void DrawLevel(const LevelState& state, const Player players[], int remaining, int frame)
{
    const LevelLayout& level = levels[state.levelIndex];
    LCD.Clear(skies[state.levelIndex]);
    LCD.SetFontColor(0xEFDB98);
    LCD.FillCircle(265,77,12);
    for (int x = 0; x < 320; ++x) {
        int ridge = std::abs((x + 28 * state.levelIndex) % 100 - 50);
        LCD.SetFontColor(0x31565A);
        LCD.DrawVerticalLine(x, 148 + ridge, 218);
    }
    for (const Platform& platform : level.platforms) {
        Rect r = platform.Bounds();
        Fill(r,0x57473D);
        Fill({r.x,r.y,r.width,3},mint);
    }
    for (const Platform& obstacle : level.obstacles) Fill(obstacle.Bounds(),0x97775E);
    for (Rect r : level.hazards) Fill(r,0xEE5966);
    for (const BrushRoute& route : routes[state.levelIndex]) DrawBrush(BrushAt(level, route, frame), frame);
    for (int i = 0; i < 2; ++i) {
        for (int k = 0; k < 3; ++k) {
            if (players[i].HasCan(k)) continue;
            Rect can = Can(level, k, i);
            Fill(can, playerColors[i]);
            Fill({can.x,can.y+2,can.width,2},WHITE);
        }
        Rect door = level.exits[i], p = players[i].Bounds();
        LCD.SetFontColor(playerColors[i]);
        LCD.DrawRectangle(door.x,door.y,door.width,door.height);
        if (players[i].CanCount() < 3)
            LCD.DrawHorizontalLine(door.y+10,door.x,door.x+door.width-1);
        LCD.FillCircle(p.x+6,p.y+4,4);
        Fill({p.x+2,p.y+7,9,7},playerColors[i]);
        Fill({p.x+6,p.y+3,3,2},ink);
        Fill({p.x+1,p.y+14,4,2},WHITE);
        Fill({p.x+8,p.y+14,4,2},WHITE);
        for (int k = 0; k < 3; ++k) {
            Rect r = Control(i,k);
            Fill(r,panel);
            Label(k == 0 ? "<" : k == 1 ? "^" : ">",r.x+16,r.y+3);
        }
    }
    Fill({0,0,320,24},ink);
    for (int i = 0; i < 2; ++i) {
        int x = i == 0 ? 8 : 254;
        Fill({x,7,7,10},playerColors[i]);
        Label(std::to_string(players[i].CanCount()) + "/3",x+32,4);
    }
    Label(std::string(names[state.levelIndex]) + " " + std::to_string(remaining) + "s",160,4);
    LCD.Update();
}

void Play_Game()
{
    LevelState state;
    LoadFirstLevel(state);
    while (true) {
        const LevelLayout& level = levels[state.levelIndex];
        Player players[2] = {};
        LoadPlayers(players, level);
        int frame = 0;
        bool hitBrush = false;
        ++stats.attempts;
        state.status = LevelStatus::Playing;
        Countdown timer = StartTimer(state);
        int elapsed = 0;
        while (state.status == LevelStatus::Playing) {
            elapsed = static_cast<int>(TimeNow() - timer.start);
            if (CheckTimeExpired(state, timer, elapsed)) break;
            DrawLevel(state, players, timer.duration - elapsed, frame);
            PlayerInput inputs[2];
            ReadPlayerInput(inputs);
            MovePlayers(players, level, inputs);
            ApplyGravity(players, level, inputs);
            CollectCans(level, players);
            for (const BrushRoute& route : routes[state.levelIndex]) {
                Rect brush = BrushAt(level, route, frame);
                if (Overlaps(players[0].Bounds(),brush) || Overlaps(players[1].Bounds(),brush)) hitBrush = true;
            }
            if (hitBrush) state.status = LevelStatus::RestartRequested;
            else if (!CheckHazardCollision(state, players)) CheckPlayersAtExit(state, players);
            ++frame;
            Sleep(16);
        }
        if (state.status == LevelStatus::RestartRequested) {
            if (elapsed >= timer.duration) continue;
            ResultsChoice choice = GameOver(state, hitBrush);
            if (choice == ResultsChoice::Menu) return;
            if (PlayAgain(choice)) LoadFirstLevel(state);
            continue;
        }
        int litter = players[0].CanCount() + players[1].CanCount();
        ++stats.clears;
        stats.litter += litter;
        stats.lastTime = elapsed;
        ResultsChoice choice = DisplayResults(state,elapsed,litter);
        if (CheckNextLevel(state,choice)) LoadNextLevel(state);
        else if (PlayAgain(choice)) LoadFirstLevel(state);
        else return;
    }
}

int main()
{
    // Support launching from the project or its parent workspace.
    const char* path = std::ifstream("valley.png").good() ? "valley.png" : "SDP_Simulator/valley.png";
    FEHImage title(path);
    while (true) {
        LCD.Clear(ink);
        title.Draw(0,0);
        Label("Valley Cleanup",160,26,1.5);
        int choice = Choose({{{24,82,272,37},"Play"},{{24,128,130,35},"Statistics"},
                             {{166,128,130,35},"Controls"},{{24,173,130,35},"Credits"},
                             {{166,173,130,35},"Quit"}});
        if (choice == 4) return 0;
        if (choice == 0) { Play_Game(); continue; }
        if (choice == 1) {
            Page("Session statistics");
            Label("Level clears  " + std::to_string(stats.clears),160,65);
            Label("Attempts  " + std::to_string(stats.attempts),160,94);
            Label("Cans recovered  " + std::to_string(stats.litter),160,123);
            Label("Last clear  " + std::to_string(stats.lastTime) + "s",160,152);
        } else if (choice == 2) {
            Page("How to play");
            Label("Cyan: A/D move, W jump",160,54);
            Label("Amber: arrows, Up jumps",160,77);
            Label("S / Down: fall faster",160,100);
            Label("Avoid spills and scrubbers",160,123);
            Label("Get 3 cans of your color",160,146);
            Label("Both reach matching gates.",160,169);
        } else {
            Page("Credits");
            Label("Fadumo Awil",160,65);
            Label("Vijay Varadarajan",160,91);
            Label("Game inspirations",160,127);
            Label("Super Mario Run",160,150);
            Label("Fireboy and Watergirl",160,173);
        }
        Choose({{{56,200,208,32},"Main menu"}});
    }
}
