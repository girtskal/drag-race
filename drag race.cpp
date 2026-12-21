#include <algorithm>
#include <chrono>
#include <cmath>
#include <csignal>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <random>
#include <string>
#include <thread>
#include <vector>

#ifdef _WIN32
  #include <conio.h>
  #include <windows.h>
#else
  #include <termios.h>
  #include <unistd.h>
#endif

using namespace std;

enum Key {
    K_NONE = 0, K_LEFT, K_RIGHT, K_UP, K_DOWN, K_TURBO, K_ENTER, K_QUIT, K_BACK, K_RETRY,
    K_NUM1 = 101, K_NUM2, K_NUM3, K_NUM4, K_NUM5, K_NUM6, K_NUM7, K_NUM8, K_NUM9, K_NUM0
};

#ifndef _WIN32
static termios g_orig;
static bool g_rawOn = false;
#endif

static void restoreTerminal() {
    fputs("\033[0m\033[?25h", stdout);
    fflush(stdout);
#ifndef _WIN32
    if (g_rawOn) { tcsetattr(STDIN_FILENO, TCSANOW, &g_orig); g_rawOn = false; }
#endif
}

static void onSignal(int) { restoreTerminal(); fputs("\n", stdout); _Exit(0); }

static void initTerminal() {
#ifdef _WIN32
    HANDLE h = GetStdHandle(STD_OUTPUT_HANDLE);
    DWORD mode = 0;
    if (GetConsoleMode(h, &mode)) SetConsoleMode(h, mode | 0x0004);
#else
    tcgetattr(STDIN_FILENO, &g_orig);
    termios raw = g_orig;
    raw.c_lflag &= ~(ICANON | ECHO);
    raw.c_cc[VMIN] = 0;
    raw.c_cc[VTIME] = 0;
    tcsetattr(STDIN_FILENO, TCSANOW, &raw);
    g_rawOn = true;
#endif
    atexit(restoreTerminal);
    signal(SIGINT, onSignal);
    fputs("\033[?25l\033[2J", stdout);
    fflush(stdout);
}

static Key mapChar(int c) {
    switch (c) {
        case 'a': case 'A': return K_LEFT;
        case 'd': case 'D': return K_RIGHT;
        case 'w': case 'W': return K_UP;
        case 's': case 'S': return K_DOWN;
        case 't': case 'T': return K_TURBO;
        case '\n': case '\r': case ' ': return K_ENTER;
        case 'q': case 'Q': return K_QUIT;
        case 'b': case 'B': return K_BACK;
        case 'r': case 'R': return K_RETRY;
        case '1': return K_NUM1;
        case '2': return K_NUM2;
        case '3': return K_NUM3;
        case '4': return K_NUM4;
        case '5': return K_NUM5;
        case '6': return K_NUM6;
        case '7': return K_NUM7;
        case '8': return K_NUM8;
        case '9': return K_NUM9;
        case '0': return K_NUM0;
    }
    return K_NONE;
}

static int numIndex(Key k) {
    if (k >= K_NUM1 && k <= K_NUM9) return k - K_NUM1;
    if (k == K_NUM0) return 9;
    return -1;
}

static Key readKey() {
#ifdef _WIN32
    if (!_kbhit()) return K_NONE;
    int c = _getch();
    if (c == 0 || c == 224) {
        int c2 = _getch();
        if (c2 == 75) return K_LEFT;
        if (c2 == 77) return K_RIGHT;
        if (c2 == 72) return K_UP;
        if (c2 == 80) return K_DOWN;
        return K_NONE;
    }
    if (c == 27) return K_QUIT;
    return mapChar(c);
#else
    unsigned char c;
    if (read(STDIN_FILENO, &c, 1) <= 0) return K_NONE;
    if (c == 27) {
        unsigned char s0, s1;
        if (read(STDIN_FILENO, &s0, 1) <= 0) return K_QUIT;
        if (s0 == '[' && read(STDIN_FILENO, &s1, 1) > 0) {
            if (s1 == 'C') return K_RIGHT;
            if (s1 == 'D') return K_LEFT;
            if (s1 == 'A') return K_UP;
            if (s1 == 'B') return K_DOWN;
        }
        return K_NONE;
    }
    return mapChar(c);
#endif
}

static void flushInput() { while (readKey() != K_NONE) {} }

static void sleepMs(int ms) { this_thread::sleep_for(chrono::milliseconds(ms)); }

static const int W = 50;
static const char* RESET = "\033[0m";
static const char* GRAY  = "\033[90m";

enum Kind { CAR = 0, BIKE = 1, TRUCK = 2 };
static const char* KIND_SINGULAR[3] = {"Car", "Motorcycle", "Truck"};
static const char* KIND_TAB[3]      = {"CARS", "MOTORCYCLES", "TRUCKS"};
static const char* KIND_TAG[3]      = {"CAR  ", "BIKE ", "TRUCK"};
static const char* KIND_COLOR[3]    = {"\033[96m", "\033[93m", "\033[91m"};
static const char* KIND_SPRITE[3]   = {"[##>", "(o)>", "[==]>"};
static const double KIND_HAZARD[3]  = {0.60, 0.50, 0.80};

struct Model {
    const char* name;
    int    kind;
    double topSpeed;
    double impulse;
    int    turbos;
    const char* color;
    const char* desc;
};

static const int NUM_MODELS = 18;

static const Model MODELS[NUM_MODELS] = {

    {"Thunder GT",    CAR,   6.0, 0.75, 0, "\033[96m", "Balanced all-rounder. No turbo."},
    {"Nitro Viper",   CAR,   5.3, 0.70, 2, "\033[91m", "Lower top speed, but TWO turbos!"},
    {"Brick Mule",    CAR,   5.6, 0.98, 0, "\033[93m", "Heavy, but gets up to speed fast."},
    {"Blaze Rocket",  CAR,   6.5, 0.62, 1, "\033[95m", "Highest car top speed, slow to build. ONE turbo."},
    {"Drift King",    CAR,   5.8, 0.82, 1, "\033[92m", "Nimble and quick off the line. ONE turbo."},
    {"Iron Bull",     CAR,   6.2, 0.68, 0, "\033[97m", "Big engine, steady power. No turbo."},

    {"Street Fox",    BIKE,  5.7, 1.00, 0, "\033[93m", "Revs up super quick. No turbo."},
    {"Night Bolt",    BIKE,  5.2, 0.88, 2, "\033[94m", "Light and twitchy with TWO turbos."},
    {"Road Hawk",     BIKE,  6.2, 0.75, 1, "\033[96m", "Great all-rounder. ONE turbo."},
    {"Dust Devil",    BIKE,  5.4, 1.10, 0, "\033[91m", "Explosive acceleration, modest top speed."},
    {"Silver Ghost",  BIKE,  6.7, 0.60, 1, "\033[97m", "Fastest top speed of all, slow to build. ONE turbo."},
    {"Mad Dog",       BIKE,  4.8, 0.90, 3, "\033[95m", "Slow cruiser, but THREE turbos!"},

    {"Road Titan",    TRUCK, 5.2, 0.78, 1, "\033[91m", "Big rig with a punchy engine. ONE turbo."},
    {"Haul Master",   TRUCK, 5.0, 0.95, 0, "\033[93m", "Hauls fast off the line. No turbo."},
    {"Rusty Pickup",  TRUCK, 5.8, 0.85, 1, "\033[33m", "Light pickup, the quickest truck. ONE turbo."},
    {"Monster Crush", TRUCK, 5.4, 0.60, 3, "\033[92m", "Monster truck: slow start, THREE turbos!"},
    {"Diesel Duke",   TRUCK, 5.5, 0.70, 2, "\033[96m", "Twin diesel boosters. TWO turbos."},
    {"Mega Hauler",   TRUCK, 6.0, 0.55, 2, "\033[95m", "Best truck top speed, very slow to build. TWO turbos."}
};

struct Mode {
    const char* name;
    int n[3];
    bool random;
};

static const int NUM_MODES = 10;
static const int FIRST_MIXED = 3, LAST_MIXED = 8;
static const Mode MODES[NUM_MODES] = {
    {"4 Car Race",                         {4, 0, 0}, false},
    {"4 Motorcycle Race",                  {0, 4, 0}, false},
    {"4 Truck Race",                       {0, 0, 4}, false},
    {"Mixed: 3 Cars + 1 Motorcycle",       {3, 1, 0}, false},
    {"Mixed: 2 Cars + 2 Motorcycles",      {2, 2, 0}, false},
    {"Mixed: 1 Car + 3 Motorcycles",       {1, 3, 0}, false},
    {"Mixed: 2 Cars + 2 Trucks",           {2, 0, 2}, false},
    {"Mixed: 2 Motorcycles + 2 Trucks",    {0, 2, 2}, false},
    {"All Classes: 2 Cars, 1 Bike, 1 Truck", {2, 1, 1}, false},
    {"Surprise Mix (random line-up)",      {0, 0, 0}, true}
};

struct Track {
    const char* name;
    int    len;
    double drag;
    double grip;
    const char* color;
    int    pads[4];
    int    hazards[4];
    const char* desc;
};

static const int NUM_TRACKS = 7;
static const Track TRACKS[NUM_TRACKS] = {
    {"Sunset Strip",       100, 1.00, 1.00, "\033[90m", {50, 0, 0, 0},   {0, 0, 0, 0},    "Classic flat asphalt. One boost pad, no tricks."},
    {"Desert Run",         130, 1.10, 0.95, "\033[93m", {45, 100, 0, 0}, {70, 0, 0, 0},   "Long and sandy. A dune at 70 will slow you down."},
    {"Frozen Lake",        100, 0.55, 0.65, "\033[96m", {0, 0, 0, 0},    {55, 0, 0, 0},   "Slippery! Hard to speed up, but speed carries."},
    {"Mud Bog",             90, 1.35, 0.90, "\033[33m", {0, 0, 0, 0},    {25, 50, 72, 0}, "Three puddles and heavy drag. Trucks shrug them off."},
    {"Neon City",          110, 1.00, 1.05, "\033[95m", {30, 60, 90, 0}, {0, 0, 0, 0},    "Sticky tarmac and THREE boost pads."},
    {"Mountain Pass",      150, 1.05, 1.00, "\033[92m", {60, 120, 0, 0}, {40, 95, 0, 0},  "Long climb: two boost pads, two rockfalls."},
    {"Salt Flats Marathon",180, 0.80, 1.00, "\033[97m", {0, 0, 0, 0},    {0, 0, 0, 0},    "Endless straight. Pure top speed wins."}
};

static const double TURBO_TIME = 2.5;
static const double TURBO_MULT = 1.5;
static const double PAD_TIME   = 0.8;
static const double PAD_MULT   = 1.25;

static const int    OBS_MIN = 3, OBS_MAX = 6;
static const double SURGE_MULT = 1.4;
static const double SLOW_MULT  = 0.6;

enum ObsType { OB_OIL = 0, OB_CONE, OB_NITRO, OB_RING, OB_MYSTERY };
static const char  OBS_CHAR[5]     = {'%', 'A', '+', 'O', '?'};
static const char* OBS_COLOR[5]    = {"\033[95m", "\033[93m", "\033[92m", "\033[96m", "\033[1m\033[97m"};

struct Obstacle {
    double pos = 0;
    int type = OB_OIL;
    bool mysteryGood = false;
    bool hit = false;
};

static int countNZ(const int* a) { int c = 0; for (int i = 0; i < 4; i++) if (a[i] > 0) c++; return c; }

struct Car {
    int model = 0;
    bool player = false;
    double pos = 0, speed = 0;
    double holdTime = 0;
    int turbosLeft = 0;
    double turboTime = 0;
    double boostTime = 0;
    double surgeTime = 0;
    double slowTime = 0;
    vector<Obstacle> obs;
    const char* evName = "";
    bool evGood = false;
    bool padHit[4] = {false, false, false, false};
    bool hazHit[4] = {false, false, false, false};
    bool finished = false;
    double finishTime = 0;
    int place = 0;

    double tapAcc = 0, rate = 4.5, wobble = 0;

    const Model& m() const { return MODELS[model]; }
    bool turboActive() const { return turboTime > 0; }

    void tap(const Track& t) { speed += m().impulse * t.grip; }

    void press() {
        if (holdTime <= 0) holdTime = 0.5;
        else holdTime = 0.2;
    }
    void useTurbo() {
        if (turbosLeft > 0 && !turboActive() && !finished) {
            turbosLeft--;
            turboTime = TURBO_TIME;
            speed += 1.5;
        }
    }

    int update(double dt, const Track& t) {
        if (finished) {
            speed *= (1.0 - min(1.0, 0.8 * dt));
            return 0;
        }
        double mult = turboActive() ? TURBO_MULT : (boostTime > 0 ? PAD_MULT : 1.0);
        if (surgeTime > 0) mult = max(mult, SURGE_MULT);
        if (slowTime > 0) mult *= SLOW_MULT;
        double cap = m().topSpeed * mult;
        if (holdTime > 0) {
            speed += m().impulse * 6.0 * t.grip * dt;
            holdTime -= dt;
        }
        if (turboActive()) {
            speed += 10.0 * dt;
            turboTime -= dt;
        } else {
            speed -= speed * 0.6 * t.drag * dt;
        }
        if (boostTime > 0) { speed += 8.0 * dt; boostTime -= dt; }
        if (surgeTime > 0) { speed += 9.0 * dt; surgeTime -= dt; }
        if (slowTime > 0) slowTime -= dt;
        speed = max(0.0, min(speed, cap));

        double old = pos;
        pos += speed * dt;

        int ev = 0;
        for (int i = 0; i < 4; i++) {
            if (t.pads[i] > 0 && !padHit[i] && old < t.pads[i] && pos >= t.pads[i]) {
                padHit[i] = true; boostTime = PAD_TIME; ev |= 1;
            }
            if (t.hazards[i] > 0 && !hazHit[i] && old < t.hazards[i] && pos >= t.hazards[i]) {
                hazHit[i] = true; speed *= KIND_HAZARD[m().kind]; ev |= 2;
            }
        }

        double hz = KIND_HAZARD[m().kind];
        for (Obstacle& o : obs) {
            if (o.hit || !(old < o.pos && pos >= o.pos)) continue;
            o.hit = true;
            auto slow = [&](double factor, double dur) {
                speed *= hz * factor;
                slowTime = max(slowTime, dur * (1.0 - hz) / 0.4);
                evGood = false; ev |= 8;
            };
            auto fast = [&](double add, double dur) {
                speed += add;
                surgeTime = max(surgeTime, dur);
                evGood = true; ev |= 4;
            };
            switch (o.type) {
                case OB_OIL:   slow(1.00, 1.2); evName = "slid on an OIL SLICK!"; break;
                case OB_CONE:  slow(0.75, 0.8); evName = "CRASHED into a cone!"; break;
                case OB_NITRO: fast(0.5, 1.5);  evName = "grabbed a NITRO CAN!"; break;
                case OB_RING:  fast(2.0, 0.7);  evName = "flew through a SPEED RING!"; break;
                default:
                    if (o.mysteryGood) { fast(2.5, 2.0); evName = "opened a MYSTERY BOX: LUCKY BOOST!"; }
                    else               { slow(0.80, 1.5); evName = "opened a MYSTERY BOX: BAD LUCK!"; }
            }
        }
        return ev;
    }
};

static void genObstacles(Car& c, const Track& tr, mt19937& rng) {
    uniform_real_distribution<double> U(0.0, 1.0);
    int n = OBS_MIN + (int)(rng() % (unsigned)(OBS_MAX - OBS_MIN + 1));
    vector<double> placed;
    for (int tries = 0; tries < 300 && (int)placed.size() < n; tries++) {
        double p = 12 + U(rng) * (tr.len - 12 - 10);
        bool ok = true;
        for (double q : placed) if (fabs(q - p) < 7) ok = false;
        for (int i = 0; i < 4; i++) {
            if (tr.pads[i] > 0 && fabs(tr.pads[i] - p) < 3) ok = false;
            if (tr.hazards[i] > 0 && fabs(tr.hazards[i] - p) < 3) ok = false;
        }
        if (ok) placed.push_back(p);
    }
    sort(placed.begin(), placed.end());
    for (double p : placed) {
        Obstacle o;
        o.pos = p;
        double r = U(rng);
        o.type = r < 0.30 ? OB_OIL : r < 0.50 ? OB_CONE : r < 0.72 ? OB_NITRO : r < 0.85 ? OB_RING : OB_MYSTERY;
        o.mysteryGood = U(rng) < 0.5;
        c.obs.push_back(o);
    }
}

static string pad(const string& s, size_t n) {
    return s.size() >= n ? s.substr(0, n) : s + string(n - s.size(), ' ');
}

static string bar(double v, double mx, int len, const char* col) {
    int f = (int)round(max(0.0, min(1.0, v / mx)) * len);
    return string(col) + string(f, '#') + GRAY + string(len - f, '.') + RESET;
}

static string fmt(const char* f, double v) {
    char buf[64];
    snprintf(buf, sizeof buf, f, v);
    return buf;
}

static void present(const string& s) {
    fwrite(s.data(), 1, s.size(), stdout);
    fflush(stdout);
}

static string renderRace(const vector<Car>& cars, double elapsed, const string& title,
                         const Track& tr, const string& message, const string& feed) {
    string out = "\033[H";
    auto line = [&](const string& s) { out += s; out += "\033[K\n"; };
    const int PREFIX = 28;

    line("");
    line("  \033[1m=== T U R B O   D R A G ===\033[0m      Time: " + fmt("%.1f", elapsed) + "s");
    line("  " + string(GRAY) + title + RESET);
    line(string(PREFIX, ' ') + GRAY + "START" + string(W - 5 + 1, ' ') + "FINISH" + RESET);

    for (size_t i = 0; i < cars.size(); i++) {
        const Car& c = cars[i];
        string row = " ";
        row += c.player ? "\033[1m>>YOU " : "  CPU ";
        row += string(RESET) + c.m().color + pad(c.m().name, 13) + RESET + " ";
        row += string(GRAY) + KIND_TAG[c.m().kind] + RESET + " |";

        char ch[W];
        const char* co[W];
        for (int k = 0; k < W; k++) { ch[k] = (k % 4 == 0) ? '-' : ' '; co[k] = tr.color; }
        for (int p = 0; p < 4; p++) {
            if (tr.pads[p] > 0) {
                int pc = max(0, min(W - 1, (int)round((double)tr.pads[p] / tr.len * (W - 1))));
                ch[pc] = '^'; co[pc] = "\033[92m";
            }
            if (tr.hazards[p] > 0) {
                int hc = max(0, min(W - 1, (int)round((double)tr.hazards[p] / tr.len * (W - 1))));
                ch[hc] = 'x'; co[hc] = "\033[91m";
            }
        }
        for (const Obstacle& o : c.obs) {
            if (o.hit) continue;
            int oc = max(0, min(W - 1, (int)round(o.pos / tr.len * (W - 1))));
            ch[oc] = OBS_CHAR[o.type]; co[oc] = OBS_COLOR[o.type];
        }
        const char* sprite = KIND_SPRITE[c.m().kind];
        int sl = (int)strlen(sprite);
        int col = (int)round(min(c.pos, (double)tr.len) / tr.len * (W - sl));
        int fl = c.turboActive() ? min(3, col) : 0;
        for (int k = 0; k < fl; k++) { ch[col - fl + k] = '~'; co[col - fl + k] = "\033[93m"; }
        for (int k = 0; k < sl; k++) { ch[col + k] = sprite[k]; co[col + k] = c.m().color; }

        const char* cur = "";
        for (int k = 0; k < W; k++) {
            if (co[k] != cur) { row += RESET; row += co[k]; cur = co[k]; }
            row += ch[k];
        }
        row += RESET;
        row += "\033[97m|#|\033[0m";
        if (c.finished) row += " P" + to_string(c.place) + " " + fmt("%.2f", c.finishTime) + "s";
        line(row);
        line(string(PREFIX - 1, ' ') + GRAY + string(W + 2, '_') + RESET);
    }

    line("");
    for (const Car& c : cars) {
        if (!c.player) continue;
        double cap = c.m().topSpeed * TURBO_MULT;
        string t;
        if (c.m().turbos == 0) t = string(GRAY) + "no turbo on this ride" + RESET;
        else if (c.turboActive()) t = "\033[93m\033[1mTURBO ACTIVE! " + fmt("%.1f", c.turboTime) + "s" + RESET;
        else if (c.turbosLeft > 0) t = "\033[92mTURBO READY - press T  (" + to_string(c.turbosLeft) + " left)" + RESET;
        else t = string("\033[91m") + "turbo used up" + RESET;
        line("  SPEED [" + bar(c.speed, cap, 24, c.m().color) + "]   " + t);
    }
    line("");
    line("  " + message);
    line("  " + feed);
    line(string(GRAY) + "  HOLD A or D (or LEFT/RIGHT) to speed up.   T = turbo.   Q = quit." + RESET);
    line(string(GRAY) + "  Road: ^ boost  x hazard   Obstacles (random per lane): " + RESET +
         OBS_COLOR[OB_OIL] + "% oil  " + OBS_COLOR[OB_CONE] + "A cone  " + OBS_COLOR[OB_NITRO] + "+ nitro  " +
         OBS_COLOR[OB_RING] + "O ring  " + OBS_COLOR[OB_MYSTERY] + "? mystery" + RESET);
    out += "\033[J";
    return out;
}

static string lineupText(const int n[3]) {
    string s;
    for (int k = 0; k < 3; k++) {
        if (n[k] <= 0) continue;
        if (!s.empty()) s += " + ";
        s += to_string(n[k]) + " " + KIND_SINGULAR[k] + (n[k] == 1 ? "" : "s");
    }
    return s;
}

static int selectMode() {
    int sel = 0;
    flushInput();
    while (true) {
        string out = "\033[H";
        auto line = [&](const string& s) { out += s; out += "\033[K\n"; };
        line("");
        line("  \033[1m=== T U R B O   D R A G ===\033[0m");
        line("  Choose your RACE TYPE!   (arrows / W,S to browse, ENTER or 1-9,0 to pick, Q = quit)");
        line("");
        for (int i = 0; i < NUM_MODES; i++) {
            const Mode& md = MODES[i];
            string lineup;
            if (md.random) lineup = "?? ?? ?? ??";
            else {
                for (int k = 0; k < 3; k++)
                    for (int j = 0; j < md.n[k]; j++) lineup += string(KIND_COLOR[k]) + (k == CAR ? "CAR " : k == BIKE ? "BIKE " : "TRUCK ") + RESET;
            }
            string marker = (i == sel) ? "\033[1m > " : "   ";
            string num = (i == 9) ? "0" : to_string(i + 1);
            line(marker + num + ". " + pad(md.name, 38) + RESET + " " + lineup);
        }
        line("");
        line("  CPU opponents are picked at random from 6 cars, 6 motorcycles and 6 trucks.");
        out += "\033[J";
        present(out);

        Key k;
        while ((k = readKey()) != K_NONE) {
            int ni = numIndex(k);
            if (k == K_LEFT || k == K_UP) sel = (sel + NUM_MODES - 1) % NUM_MODES;
            else if (k == K_RIGHT || k == K_DOWN) sel = (sel + 1) % NUM_MODES;
            else if (ni >= 0 && ni < NUM_MODES) return ni;
            else if (k == K_ENTER) return sel;
            else if (k == K_QUIT) return -1;
        }
        sleepMs(30);
    }
}

static int selectTrack() {
    int sel = 0;
    const int N = NUM_TRACKS + 1;
    flushInput();
    while (true) {
        string out = "\033[H";
        auto line = [&](const string& s) { out += s; out += "\033[K\n"; };
        line("");
        line("  \033[1m=== T U R B O   D R A G ===\033[0m");
        line("  Choose your TRACK!   (arrows / W,S to browse, ENTER or 1-8 to pick, B = back, Q = quit)");
        line("");
        for (int i = 0; i < N; i++) {
            string marker = (i == sel) ? "\033[1m > " : "   ";
            if (i == NUM_TRACKS) {
                line(marker + to_string(i + 1) + ". " + pad("Random Track", 21) + RESET + GRAY + "  a surprise every race!" + RESET);
                continue;
            }
            const Track& t = TRACKS[i];
            string row = marker + to_string(i + 1) + ". " + t.color + pad(t.name, 21) + RESET;
            row += " LENGTH [" + bar(t.len, 180, 8, t.color) + "] GRIP [" + bar(t.grip, 1.1, 6, t.color) + "] ";
            row += string("\033[92m") + string(countNZ(t.pads), '^') + string(4 - countNZ(t.pads), ' ') + RESET;
            row += string("\033[91m") + string(countNZ(t.hazards), 'x') + RESET;
            line(row);
        }
        line("");
        if (sel == NUM_TRACKS) line("  Random Track: the game picks any of the 7 tracks for you.");
        else line("  " + string(TRACKS[sel].name) + ": " + TRACKS[sel].desc);
        line(string(GRAY) + "  ^ = boost pad   x = hazard (trucks lose less speed, motorcycles lose more)" + RESET);
        out += "\033[J";
        present(out);

        Key k;
        while ((k = readKey()) != K_NONE) {
            int ni = numIndex(k);
            if (k == K_LEFT || k == K_UP) sel = (sel + N - 1) % N;
            else if (k == K_RIGHT || k == K_DOWN) sel = (sel + 1) % N;
            else if (ni >= 0 && ni < N) return ni;
            else if (k == K_ENTER) return sel;
            else if (k == K_BACK) return -2;
            else if (k == K_QUIT) return -1;
        }
        sleepMs(30);
    }
}

static int selectVehicle(const Mode& md) {
    vector<int> classes;
    for (int k = 0; k < 3; k++) if (md.random || md.n[k] > 0) classes.push_back(k);
    int ci = 0, sel = 0;
    flushInput();
    while (true) {
        int kind = classes[ci];
        vector<int> opts;
        for (int i = 0; i < NUM_MODELS; i++) if (MODELS[i].kind == kind) opts.push_back(i);
        int n = (int)opts.size();

        string out = "\033[H";
        auto line = [&](const string& s) { out += s; out += "\033[K\n"; };
        line("");
        line("  \033[1m=== T U R B O   D R A G ===\033[0m   " + string(GRAY) + md.name + RESET);
        if (classes.size() > 1)
            line("  Choose your ride!   (LEFT/RIGHT = switch class, UP/DOWN = browse, ENTER = pick, B = back)");
        else
            line("  Choose your ride!   (arrows / A,D,W,S = browse, ENTER = pick, B = back, Q = quit)");
        string tabs = "  ";
        for (size_t c = 0; c < classes.size(); c++) {
            if ((int)c == ci) tabs += string("\033[7m\033[1m [ ") + KIND_TAB[classes[c]] + " ] " + RESET + " ";
            else tabs += string(GRAY) + "   " + KIND_TAB[classes[c]] + "   " + RESET + " ";
        }
        line(tabs);
        line("");
        for (int i = 0; i < n; i++) {
            const Model& m = MODELS[opts[i]];
            string row = (i == sel) ? "\033[1m > " : "   ";
            row += string(RESET) + m.color + pad(m.name, 14) + RESET;
            row += "TOP [" + bar(m.topSpeed, 7.0, 10, m.color) + "] ";
            row += "ACC [" + bar(m.impulse, 1.2, 10, m.color) + "] ";
            row += "TURBO: " + (m.turbos ? string("\033[93m") + string(m.turbos, '*') + RESET : string(GRAY) + "-" + RESET);
            line(row);
        }
        line("");
        line("  \033[1m" + string(MODELS[opts[sel]].name) + ":\033[0m " + MODELS[opts[sel]].desc);
        out += "\033[J";
        present(out);

        Key k;
        while ((k = readKey()) != K_NONE) {
            bool multi = classes.size() > 1;
            if (k == K_UP) sel = (sel + n - 1) % n;
            else if (k == K_DOWN) sel = (sel + 1) % n;
            else if (k == K_LEFT) {
                if (multi) { ci = (ci + (int)classes.size() - 1) % (int)classes.size(); sel = 0; }
                else sel = (sel + n - 1) % n;
            }
            else if (k == K_RIGHT) {
                if (multi) { ci = (ci + 1) % (int)classes.size(); sel = 0; }
                else sel = (sel + 1) % n;
            }
            else if (k == K_ENTER) return opts[sel];
            else if (k == K_BACK) return -2;
            else if (k == K_QUIT) return -1;
        }
        sleepMs(30);
    }
}

static vector<int> buildField(const Mode& md, int playerModel, mt19937& rng, string& label) {
    int n[3] = {md.n[0], md.n[1], md.n[2]};
    label = md.name;
    int pk = MODELS[playerModel].kind;
    if (md.random) {
        vector<int> cand;
        for (int i = FIRST_MIXED; i <= LAST_MIXED; i++) if (MODES[i].n[pk] > 0) cand.push_back(i);
        const Mode& pick = MODES[cand[rng() % cand.size()]];
        for (int k = 0; k < 3; k++) n[k] = pick.n[k];
        label = "Surprise Mix: " + lineupText(n);
    }
    n[pk] = max(0, n[pk] - 1);

    vector<int> pool[3];
    for (int i = 0; i < NUM_MODELS; i++) if (i != playerModel) pool[MODELS[i].kind].push_back(i);
    for (int k = 0; k < 3; k++) shuffle(pool[k].begin(), pool[k].end(), rng);

    vector<int> field;
    field.push_back(playerModel);
    for (int k = 0; k < 3; k++)
        for (int i = 0; i < n[k] && i < (int)pool[k].size(); i++) field.push_back(pool[k][i]);
    shuffle(field.begin(), field.end(), rng);
    return field;
}

struct RaceResult { bool quit; vector<Car> cars; };

static RaceResult runRace(const vector<int>& field, int playerModel, mt19937& rng,
                          const string& title, const Track& tr) {
    uniform_real_distribution<double> U(0.0, 1.0);

    vector<Car> cars(field.size());
    for (size_t i = 0; i < field.size(); i++) {
        cars[i].model = field[i];
        cars[i].player = (field[i] == playerModel);
        cars[i].turbosLeft = MODELS[field[i]].turbos;
        cars[i].rate = 4.0 + U(rng);
        genObstacles(cars[i], tr, rng);
    }

    flushInput();
    const char* cd[4] = {"\033[91m3...", "\033[93m2...", "\033[92m1...", "\033[1m\033[92mGO!!!"};
    for (int i = 0; i < 4; i++) {
        present(renderRace(cars, 0.0, title, tr, string("  ") + cd[i] + RESET, ""));
        sleepMs(i == 3 ? 300 : 800);
        flushInput();
    }

    int finishedCount = 0;
    int total = (int)cars.size();
    double elapsed = 0, msgTimer = 0, feedTimer = 0;
    string msg = "", feed = "";
    auto last = chrono::steady_clock::now();

    while (finishedCount < total && elapsed < 150.0) {
        auto now = chrono::steady_clock::now();
        double dt = chrono::duration<double>(now - last).count();
        last = now;
        if (dt > 0.1) dt = 0.1;
        elapsed += dt;
        if (msgTimer > 0 && (msgTimer -= dt) <= 0) msg = "";
        if (feedTimer > 0 && (feedTimer -= dt) <= 0) feed = "";

        Key k;
        while ((k = readKey()) != K_NONE) {
            for (Car& c : cars) {
                if (!c.player || c.finished) continue;
                if (k == K_LEFT || k == K_RIGHT) c.press();
                else if (k == K_TURBO) {
                    if (c.m().turbos == 0) { msg = "\033[91mThis ride has no turbo!\033[0m"; msgTimer = 1.5; }
                    else if (c.turbosLeft == 0 && !c.turboActive()) { msg = "\033[91mNo turbo charges left!\033[0m"; msgTimer = 1.5; }
                    else c.useTurbo();
                }
            }
            if (k == K_QUIT) return {true, cars};
        }

        for (Car& c : cars) {
            if (c.player || c.finished) continue;
            c.wobble -= dt;
            if (c.wobble <= 0) { c.rate = 3.4 + U(rng) * 2.6; c.wobble = 0.5 + U(rng) * 0.8; }
            c.tapAcc += c.rate * dt;
            while (c.tapAcc >= 1.0) { c.tapAcc -= 1.0; c.tap(tr); }
            double frac = c.pos / tr.len;
            if (c.turbosLeft > 0 && !c.turboActive() && frac > 0.12 && frac < 0.80 && U(rng) < 0.45 * dt)
                c.useTurbo();
        }

        for (Car& c : cars) {
            int ev = c.update(dt, tr);
            if (c.player) {
                if (ev & 2) { msg = "\033[1m\033[91mHAZARD! You lost speed!\033[0m"; msgTimer = 1.5; }
                else if (ev & 1) { msg = "\033[1m\033[92mBOOST PAD!\033[0m"; msgTimer = 1.2; }
            }
            if (ev & 12) {
                string who = c.player ? "YOU" : string(c.m().name);
                string text = string(c.evGood ? "\033[92m" : "\033[91m") + who + " " + c.evName + RESET;
                if (c.player) { msg = "\033[1m" + text; msgTimer = 1.8; }
                else { feed = text; feedTimer = 1.8; }
            }
            if (!c.finished && c.pos >= tr.len) {
                c.finished = true;
                c.finishTime = elapsed;
                c.place = ++finishedCount;
                c.pos = tr.len;
                if (c.player) { msg = "\033[1m\033[92mYOU CROSSED THE LINE! Place: " + to_string(c.place) + "\033[0m"; msgTimer = 0; }
            }
        }

        present(renderRace(cars, elapsed, title, tr, msg, feed));
        sleepMs(25);
    }

    for (Car& c : cars) if (!c.finished) c.place = ++finishedCount;
    return {false, cars};
}

static int showResults(const vector<Car>& cars, const string& title) {
    vector<const Car*> order;
    for (const Car& c : cars) order.push_back(&c);
    sort(order.begin(), order.end(), [](const Car* a, const Car* b) { return a->place < b->place; });

    string out = "\033[2J\033[H";
    out += "\n  \033[1m=== R A C E   R E S U L T S ===\033[0m\n  " + string(GRAY) + title + RESET + "\n\n";
    const char* medal[4] = {"\033[93m1st", "\033[97m2nd", "\033[33m3rd", "\033[90m4th"};
    for (size_t i = 0; i < order.size(); i++) {
        const Car* c = order[i];
        out += string("   ") + medal[min<size_t>(i, 3)] + RESET + "  " + c->m().color + pad(c->m().name, 14) + RESET;
        out += string(GRAY) + KIND_TAG[c->m().kind] + RESET;
        out += c->player ? " <- YOU" : "       ";
        out += "   " + fmt("%.2f", c->finishTime) + "s\n";
    }
    out += "\n   ";
    for (const Car* c : order)
        if (c->player) {
            if (c->place == 1) out += "\033[1m\033[92mYOU WIN! Pure speed!\033[0m";
            else if (c->place == 2) out += "\033[93mSo close - second place!\033[0m";
            else if (c->place == 3) out += "Podium finish. Try the turbo timing next time!";
            else out += "\033[91mLast place... hold that key down and use your turbo!\033[0m";
        }
    out += "\n\n   R = rematch (new random opponents)     ENTER = menus     Q = quit\n";
    present(out);

    flushInput();
    while (true) {
        Key k = readKey();
        if (k == K_RETRY) return 1;
        if (k == K_ENTER) return 0;
        if (k == K_QUIT) return -1;
        sleepMs(30);
    }
}

int main() {
    initTerminal();
    mt19937 rng((unsigned)chrono::steady_clock::now().time_since_epoch().count());

    bool quit = false;
    int stage = 0, mi = 0, ti = 0;
    while (!quit) {
        present("\033[2J");
        if (stage == 0) {
            mi = selectMode();
            if (mi < 0) break;
            stage = 1;
        } else if (stage == 1) {
            ti = selectTrack();
            if (ti == -1) break;
            stage = (ti == -2) ? 0 : 2;
        } else {
            int pm = selectVehicle(MODES[mi]);
            if (pm == -1) break;
            if (pm == -2) { stage = 1; continue; }

            bool again = true;
            while (again) {
                present("\033[2J");
                string label;
                vector<int> field = buildField(MODES[mi], pm, rng, label);
                int tIdx = (ti == NUM_TRACKS) ? (int)(rng() % NUM_TRACKS) : ti;
                const Track& tr = TRACKS[tIdx];
                string title = label + "   |   Track: " + tr.name + " (" + to_string(tr.len) + " units)";

                RaceResult r = runRace(field, pm, rng, title, tr);
                if (r.quit) { quit = true; break; }
                int a = showResults(r.cars, title);
                if (a == 1) continue;
                again = false;
                if (a < 0) quit = true; else stage = 0;
            }
        }
    }

    present("\033[2J\033[H");
    restoreTerminal();
    puts("Thanks for racing!");
    return 0;
}
