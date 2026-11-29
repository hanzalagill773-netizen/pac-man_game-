#define _CRT_SECURE_NO_WARNINGS
// Simple Pac-Man game using raylib
// Controls: arrows/WASD move, P or Esc pause, +/- speed

#include "raylib.h"
#include <fstream>
#include <cstdlib>
#include <ctime>
#include <cstring>
#include <cstdio>
using namespace std;

// ---------- constants ----------
const int ROWS = 31;
const int COLS = 28;
const int TILE = 20;                          // ek khana 20 pixels ka
const int OFFY = 50;                          // maze ke upar score ke liye jagah
const int SCREEN_W = COLS * TILE;             // 560
const int SCREEN_H = OFFY + ROWS * TILE + 50; // 720
const int TOTAL_DOTS = 240;

// directions
const int DIR_UP = 0;
const int DIR_LEFT = 1;
const int DIR_DOWN = 2;
const int DIR_RIGHT = 3;
const int DIR_NONE = 4;

// direction ke hisaab se row/col kitni badalti hai
const int rowStep[5] = { -1, 0, 1, 0, 0 };
const int colStep[5] = { 0, -1, 0, 1, 0 };
// pacman ka mooh kis angle pe kholna hai
const float faceAngle[5] = { 270.0f, 180.0f, 90.0f, 0.0f, 0.0f };

// ghost states
const int GH_HOUSE = 0;     // ghar ke andar intezar
const int GH_ACTIVE = 1;    // maze mein ghoom raha hai

// game states
const int ST_MENU = 0;
const int ST_INSTR = 1;
const int ST_READY = 2;
const int ST_PLAY = 3;
const int ST_PAUSE = 4;
const int ST_DYING = 5;
const int ST_LEVELDONE = 6;
const int ST_NAME = 7;
const int ST_OVER = 8;

const char SAVE_FILE[] = "pacman_save.txt";
const char SCORE_FILE[] = "pacman_scores.txt";

const float PAC_SPEED = 8.0f;     // tiles per second

// colours
Color COL_WALL = { 33, 33, 255, 255 };
Color COL_WALLBG = { 4, 4, 40, 255 };
Color COL_DOT = { 255, 184, 174, 255 };
Color COL_YELLOW = { 255, 255, 0, 255 };
Color COL_RED = { 255, 0, 0, 255 };
Color COL_PINK = { 255, 184, 255, 255 };
Color COL_CYAN = { 0, 255, 255, 255 };
Color COL_ORANGE = { 255, 184, 82, 255 };
Color COL_SCARED = { 33, 33, 255, 255 };
Color COL_GREY = { 130, 130, 130, 255 };
Color COL_GREEN = { 0, 180, 0, 255 };
Color COL_MSG = { 255, 90, 90, 255 };
Color fruitCol[5] = { { 220, 0, 0, 255 },{ 230, 20, 60, 255 },{ 255, 140, 0, 255 },
                      { 200, 0, 0, 255 },{ 80, 200, 80, 255 } };

// maze: # wall, . dot, o big pellet, - ghost door
const char LAYOUT[ROWS][COLS + 1] = {
    "############################",
    "#............##............#",
    "#.####.#####.##.#####.####.#",
    "#o####.#####.##.#####.####o#",
    "#.####.#####.##.#####.####.#",
    "#..........................#",
    "#.####.##.########.##.####.#",
    "#.####.##.########.##.####.#",
    "#......##....##....##......#",
    "######.##### ## #####.######",
    "######.##### ## #####.######",
    "######.##          ##.######",
    "######.## ###--### ##.######",
    "######.## #      # ##.######",
    "      .   #      #   .      ",
    "######.## #      # ##.######",
    "######.## ######## ##.######",
    "######.##          ##.######",
    "######.## ######## ##.######",
    "######.## ######## ##.######",
    "#............##............#",
    "#.####.#####.##.#####.####.#",
    "#.####.#####.##.#####.####.#",
    "#o..##.......  .......##..o#",
    "###.##.##.########.##.##.###",
    "###.##.##.########.##.##.###",
    "#......##....##....##......#",
    "#.##########.##.##########.#",
    "#.##########.##.##########.#",
    "#..........................#",
    "############################"
};

// ---------- structs ----------
struct Player {
    int r, c;        // kis tile pe hai
    int dir;         // kis taraf ja raha hai
    float prog;      // agle tile ki taraf kitna chala (0 se 1)
    int want;        // keyboard se kaunsi direction maangi
    int face;        // mooh kis taraf hai
};

struct Ghost {
    int r, c;
    int dir;
    float prog;
    int type;        // 0 Blinky, 1 Pinky, 2 Inky, 3 Clyde
    int state;       // GH_HOUSE ya GH_ACTIVE
    bool scared;     // neela hai ya nahi
    float waitTime;  // ghar se nikalne mein kitne seconds baqi
};

// ---------- global variables ----------
char grid[ROWS][COLS + 1];      // maze ki kaam wali copy

Player pacman;
Ghost ghosts[4];

int gameState = ST_MENU;
int score = 0;
int hiScore = 0;
int lives = 3;
int level = 1;
int dotsLeft = 0;
int diff = 1;                   // 0 easy, 1 medium, 2 hard
bool gotExtra = false;          // 10000 pe extra life mil chuki?

float scaredTimer = 0;
float fruitTimer = 0;
float waitTimer = 0;
float modeTimer = 7.0f;
bool scatterMode = true;
int ghostChain = 0;
bool fruitA = false;
bool fruitB = false;
float speedMul = 1.0f;
float clockT = 0;

// level shuru hone par score/lives yaad rakhne ke liye (restart level ke liye)
int lvScore = 0;
int lvLives = 3;
bool lvExtra = false;

// chhota "200" wala popup
int popValue = 0;
float popX = 0;
float popY = 0;
float popTimer = 0;

int menuSel = 0;
int pauseSel = 0;
bool hasSave = false;
bool quitNow = false;
char menuMsg[80] = "";
float menuMsgTimer = 0;
char msgText[40] = "";
float msgTimer = 0;

int bestScore[5];
char bestName[5][4];
char initials[4] = "";
int initLen = 0;

Sound sounds[7];
bool soundLoaded[7];

// ghost ke ghar ki positions, aur kab nikalte hain
const int houseR[4] = { 11, 14, 14, 14 };
const int houseC[4] = { 13, 13, 11, 15 };
const float releaseTime[4] = { 0, 1, 4, 7 };
// scatter mode mein har ghost ka corner
const int cornerR[4] = { -3, -3, 31, 31 };
const int cornerC[4] = { 25, 2, 27, 0 };

const int fruitPts[5] = { 100, 300, 500, 700, 1000 };
const int startLives[3] = { 4, 3, 2 };

// target jo ghost ne dhoondna hai (findTarget isme likhta hai)
int targetR = 0;
int targetC = 0;

// ---------- small helper functions ----------
int wrapX(int c) {
    if (c < 0) {
        return COLS - 1;
    }
    if (c >= COLS) {
        return 0;
    }
    return c;
}

int reverseDir(int d) {
    if (d == DIR_NONE) {
        return DIR_NONE;
    }
    return (d + 2) % 4;
}

// kya (r,c) se direction d mein ek qadam ja sakte hain?
bool canGo(int r, int c, int d) {
    if (d == DIR_NONE) {
        return false;
    }
    int nr = r + rowStep[d];
    int nc = wrapX(c + colStep[d]);
    if (nr < 0 || nr >= ROWS) {
        return false;
    }
    if (grid[nr][nc] == '#') {
        return false;
    }
    if (grid[nr][nc] == '-') {
        return false;
    }
    return true;
}

// asli position tiles mein (beech raaste mein bhi)
float posX(int c, int dir, float prog) {
    return c + colStep[dir] * prog + 0.5f;
}

float posY(int r, int dir, float prog) {
    return r + rowStep[dir] * prog + 0.5f;
}

void centerText(const char t[], int y, int size, Color col) {
    DrawText(t, (SCREEN_W - MeasureText(t, size)) / 2, y, size, col);
}

void showMsg(const char t[], float secs) {
    strcpy(msgText, t);
    msgTimer = secs;
}

// ---------- sound ----------
void loadAllSounds() {
    const char names[7][16] = { "chomp.wav", "eatghost.wav", "death.wav",
                                "level.wav", "fruit.wav", "extralife.wav", "start.wav" };
    const char folders[3][16] = { "assets/", "../assets/", "../../assets/" };
    for (int i = 0; i < 7; i++) {
        soundLoaded[i] = false;
        for (int p = 0; p < 3 && !soundLoaded[i]; p++) {
            char path[64];
            strcpy(path, folders[p]);
            strcat(path, names[i]);
            if (FileExists(path)) {
                sounds[i] = LoadSound(path);
                soundLoaded[i] = true;
            }
        }
    }
}

void sfx(int id) {
    if (soundLoaded[id]) {
        PlaySound(sounds[id]);
    }
}

// ---------- maze ----------
void resetMaze() {
    dotsLeft = 0;
    for (int r = 0; r < ROWS; r++) {
        strcpy(grid[r], LAYOUT[r]);
        for (int c = 0; c < COLS; c++) {
            if (grid[r][c] == '.') {
                dotsLeft++;
            }
        }
    }
}

// ---------- difficulty ----------
float ghostSpeed() {
    float s = 7.0f + 0.3f * (level - 1);
    if (diff == 0) {
        s -= 1.0f;
    }
    if (diff == 2) {
        s += 1.0f;
    }
    if (s > 10.0f) {
        s = 10.0f;
    }
    return s;
}

float scaredTime() {
    float d = 7.0f - 0.8f * (level - 1);
    if (diff == 0) {
        d += 2.0f;
    }
    if (diff == 2) {
        d -= 1.5f;
    }
    if (d < 1.5f) {
        d = 1.5f;
    }
    return d;
}

int fruitKind() {
    if (level == 1) {
        return 0;
    }
    if (level == 2) {
        return 1;
    }
    if (level <= 4) {
        return 2;
    }
    if (level <= 6) {
        return 3;
    }
    return 4;
}

// ---------- starting / resetting ----------
void resetPlayers() {
    pacman.r = 23;
    pacman.c = 13;
    pacman.dir = DIR_NONE;
    pacman.prog = 0;
    pacman.want = DIR_LEFT;
    pacman.face = DIR_LEFT;

    for (int i = 0; i < 4; i++) {
        ghosts[i].type = i;
        ghosts[i].r = houseR[i];
        ghosts[i].c = houseC[i];
        ghosts[i].dir = DIR_NONE;
        ghosts[i].prog = 0;
        ghosts[i].scared = false;
        if (i == 0) {
            ghosts[i].state = GH_ACTIVE;     // Blinky shuru se bahar
            ghosts[i].dir = DIR_LEFT;
        }
        else {
            ghosts[i].state = GH_HOUSE;
            ghosts[i].waitTime = releaseTime[i] / (1.0f + 0.1f * (level - 1));
        }
    }
    scaredTimer = 0;
    fruitTimer = 0;
    scatterMode = true;
    modeTimer = 7.0f;
    ghostChain = 0;
    popTimer = 0;
}

void setupLevel() {
    resetMaze();
    resetPlayers();
    fruitA = false;
    fruitB = false;
    lvScore = score;
    lvLives = lives;
    lvExtra = gotExtra;
    gameState = ST_READY;
    waitTimer = 3.0f;
}

void startNewGame() {
    level = 1;
    score = 0;
    lives = startLives[diff];
    gotExtra = false;
    setupLevel();
}

void goNextLevel() {
    level++;
    setupLevel();
}

void redoLevel() {
    score = lvScore;
    lives = lvLives;
    gotExtra = lvExtra;
    resetMaze();
    resetPlayers();
    fruitA = false;
    fruitB = false;
    gameState = ST_READY;
    waitTimer = 3.0f;
}

// ---------- high scores (file handling) ----------
void readScores() {
    for (int i = 0; i < 5; i++) {
        bestScore[i] = 0;
        strcpy(bestName[i], "---");
    }
    ifstream f(SCORE_FILE);
    if (f) {
        for (int i = 0; i < 5; i++) {
            char nm[64];
            int s;
            if (!(f >> nm >> s)) {
                break;
            }
            nm[3] = '\0';
            strcpy(bestName[i], nm);
            bestScore[i] = s;
        }
    }
    hiScore = bestScore[0];
}

void writeScores() {
    ofstream f(SCORE_FILE);
    if (!f) {
        return;
    }
    for (int i = 0; i < 5; i++) {
        f << bestName[i] << " " << bestScore[i] << "\n";
    }
}

void addToTable(const char name[], int s) {
    int pos = 5;
    for (int i = 0; i < 5; i++) {
        if (s > bestScore[i]) {
            pos = i;
            break;
        }
    }
    if (pos == 5) {
        return;
    }
    for (int i = 4; i > pos; i--) {
        bestScore[i] = bestScore[i - 1];
        strcpy(bestName[i], bestName[i - 1]);
    }
    bestScore[pos] = s;
    strcpy(bestName[pos], name);
}

// ---------- save / load game (file handling) ----------
bool writeSave() {
    ofstream f(SAVE_FILE);
    if (!f) {
        return false;
    }
    f << "PACSAVE1\n";
    f << level << " " << score << " " << lives << " " << diff << " ";
    if (gotExtra) {
        f << 1;
    }
    else {
        f << 0;
    }
    f << "\n";
    for (int r = 0; r < ROWS; r++) {
        f << grid[r] << "\n";
    }
    return f.good();
}

bool saveFileThere() {
    ifstream f(SAVE_FILE);
    if (f) {
        return true;
    }
    return false;
}

bool readSave(char err[]) {
    ifstream f(SAVE_FILE);
    if (!f) {
        strcpy(err, "No saved game found.");
        return false;
    }
    char magic[32] = "";
    f >> magic;
    if (strcmp(magic, "PACSAVE1") != 0) {
        strcpy(err, "Save file is not valid.");
        return false;
    }
    int lv, sc, li, df, ex;
    f >> lv >> sc >> li >> df >> ex;
    if (!f || lv < 1 || lv > 99 || sc < 0 || li < 1 || li > 9 || df < 0 || df > 2) {
        strcpy(err, "Save file is damaged.");
        return false;
    }
    char line[128];
    f.getline(line, 128);              // header line ka baqi hissa chhor do
    char tmp[ROWS][COLS + 1];
    int dots = 0;
    for (int r = 0; r < ROWS; r++) {
        f.getline(line, 128);
        if (!f || (int)strlen(line) < COLS) {
            strcpy(err, "Save file is damaged (maze).");
            return false;
        }
        for (int c = 0; c < COLS; c++) {
            tmp[r][c] = line[c];
            if (line[c] == '.') {
                dots++;
            }
        }
        tmp[r][COLS] = '\0';
    }
    if (dots == 0) {
        strcpy(err, "Save file has no dots left.");
        return false;
    }
    // sab theek hai, ab asal game mein daal do
    for (int r = 0; r < ROWS; r++) {
        strcpy(grid[r], tmp[r]);
    }
    dotsLeft = dots;
    level = lv;
    score = sc;
    lives = li;
    diff = df;
    gotExtra = (ex == 1);
    if (score > hiScore) {
        hiScore = score;
    }
    int eaten = TOTAL_DOTS - dotsLeft;
    fruitA = (eaten >= 70);
    fruitB = (eaten >= 170);
    resetPlayers();
    lvScore = score;
    lvLives = lives;
    lvExtra = gotExtra;
    gameState = ST_READY;
    waitTimer = 3.0f;
    return true;
}

// ---------- score and events ----------
void giveScore(int p) {
    score += p;
    if (score > hiScore) {
        hiScore = score;
    }
    if (!gotExtra && score >= 10000) {
        gotExtra = true;
        lives++;
        showMsg("EXTRA LIFE!", 2.0f);
        sfx(5);
    }
}

void makeScared() {
    scaredTimer = scaredTime();
    ghostChain = 0;
    for (int i = 0; i < 4; i++) {
        ghosts[i].scared = true;
    }
}

void eatTile(int r, int c) {
    if (grid[r][c] == '.') {
        grid[r][c] = ' ';
        giveScore(10);
        dotsLeft--;
        if (soundLoaded[0] && !IsSoundPlaying(sounds[0])) {
            PlaySound(sounds[0]);
        }
        int eaten = TOTAL_DOTS - dotsLeft;
        if (!fruitA && eaten >= 70) {
            fruitA = true;
            fruitTimer = 10.0f;
        }
        if (!fruitB && eaten >= 170) {
            fruitB = true;
            fruitTimer = 10.0f;
        }
    }
    else if (grid[r][c] == 'o') {
        grid[r][c] = ' ';
        giveScore(50);
        makeScared();
    }
}

// ---------- ghost brain ----------
// ghost i ka target (targetR, targetC) mein rakhta hai
void findTarget(int i) {
    if (scatterMode) {
        // apne corner ki taraf
        targetR = cornerR[ghosts[i].type];
        targetC = cornerC[ghosts[i].type];
        return;
    }
    // pacman kis tile pe hai
    int pr = pacman.r;
    int pc = pacman.c;
    if (pacman.dir != DIR_NONE && pacman.prog > 0.5f) {
        pr = pr + rowStep[pacman.dir];
        pc = wrapX(pc + colStep[pacman.dir]);
    }
    int f = pacman.face;
    int t = ghosts[i].type;
    if (t == 0) {
        // Blinky: seedha pacman ki taraf
        targetR = pr;
        targetC = pc;
    }
    else if (t == 1) {
        // Pinky: pacman se 4 tile aage
        targetR = pr + 4 * rowStep[f];
        targetC = pc + 4 * colStep[f];
    }
    else if (t == 2) {
        // Inky: pacman se 2 tile aage
        targetR = pr + 2 * rowStep[f];
        targetC = pc + 2 * colStep[f];
    }
    else {
        // Clyde: door ho to peecha kare, qareeb aaye to apne corner mein bhaage
        int dr = ghosts[i].r - pr;
        int dc = ghosts[i].c - pc;
        if (dr * dr + dc * dc > 64) {
            targetR = pr;
            targetC = pc;
        }
        else {
            targetR = cornerR[3];
            targetC = cornerC[3];
        }
    }
}

// ghost i agle tile pe pohonch kar kaunsi direction chune
int pickDir(int i) {
    int r = ghosts[i].r;
    int c = ghosts[i].c;
    int back = reverseDir(ghosts[i].dir);

    // jin directions mein ja sakta hai (peeche nahi)
    int options[4];
    int n = 0;
    for (int d = 0; d < 4; d++) {
        if (d == back) {
            continue;
        }
        if (canGo(r, c, d)) {
            options[n] = d;
            n++;
        }
    }
    if (n == 0) {
        // dead end, wapis mur jao
        if (canGo(r, c, back)) {
            return back;
        }
        return DIR_NONE;
    }

    // darra hua ghost: koi bhi random direction
    if (ghosts[i].scared) {
        return options[rand() % n];
    }

    // warna target ke sab se qareeb wali direction
    findTarget(i);
    int best = options[0];
    int bestDist = 1000000;
    for (int k = 0; k < n; k++) {
        int d = options[k];
        int nr = r + rowStep[d];
        int nc = c + colStep[d];
        int dist = (nr - targetR) * (nr - targetR) + (nc - targetC) * (nc - targetC);
        if (dist < bestDist) {
            bestDist = dist;
            best = d;
        }
    }
    return best;
}

void moveGhost(int i, float dt) {
    if (ghosts[i].state == GH_HOUSE) {
        return;
    }

    if (ghosts[i].dir == DIR_NONE) {
        ghosts[i].dir = pickDir(i);
        ghosts[i].prog = 0;
        if (ghosts[i].dir == DIR_NONE) {
            return;
        }
    }

    float speed = ghostSpeed();
    if (ghosts[i].scared) {
        speed = 4.2f;
    }

    ghosts[i].prog += speed * dt;
    if (ghosts[i].prog >= 1.0f) {
        // agle tile pe pohonch gaya
        ghosts[i].r += rowStep[ghosts[i].dir];
        ghosts[i].c = wrapX(ghosts[i].c + colStep[ghosts[i].dir]);
        ghosts[i].prog = 0;
        ghosts[i].dir = pickDir(i);
    }
}

// ---------- pacman movement ----------
void checkArrows() {
    if (IsKeyPressed(KEY_UP) || IsKeyPressed(KEY_W)) {
        pacman.want = DIR_UP;
    }
    if (IsKeyPressed(KEY_LEFT) || IsKeyPressed(KEY_A)) {
        pacman.want = DIR_LEFT;
    }
    if (IsKeyPressed(KEY_DOWN) || IsKeyPressed(KEY_S)) {
        pacman.want = DIR_DOWN;
    }
    if (IsKeyPressed(KEY_RIGHT) || IsKeyPressed(KEY_D)) {
        pacman.want = DIR_RIGHT;
    }
}

void movePacman(float dt) {
    // khara hai to dekho ke chal sakta hai
    if (pacman.dir == DIR_NONE) {
        if (canGo(pacman.r, pacman.c, pacman.want)) {
            pacman.dir = pacman.want;
            pacman.prog = 0;
            pacman.face = pacman.dir;
        }
        else {
            return;
        }
    }

    pacman.prog += PAC_SPEED * dt;
    if (pacman.prog >= 1.0f) {
        // agle tile pe pohonch gaya
        pacman.r += rowStep[pacman.dir];
        pacman.c = wrapX(pacman.c + colStep[pacman.dir]);
        pacman.prog = 0;
        eatTile(pacman.r, pacman.c);

        // ab agla qadam: jo direction maangi wo ya wohi jari rakho
        if (canGo(pacman.r, pacman.c, pacman.want)) {
            pacman.dir = pacman.want;
            pacman.face = pacman.dir;
        }
        else if (!canGo(pacman.r, pacman.c, pacman.dir)) {
            pacman.dir = DIR_NONE;
        }
    }
}

// ---------- one frame of play ----------
void pacmanDies() {
    gameState = ST_DYING;
    waitTimer = 2.0f;
    lives--;
    scaredTimer = 0;
    fruitTimer = 0;
    for (int i = 0; i < 4; i++) {
        ghosts[i].scared = false;
    }
    sfx(2);
}

void gameFinished() {
    remove(SAVE_FILE);          // khatam game ki save file hata do
    if (score > 0 && score > bestScore[4]) {
        initLen = 0;
        initials[0] = '\0';
        gameState = ST_NAME;
    }
    else {
        gameState = ST_OVER;
    }
}

void playFrame(float dt) {
    checkArrows();
    if (IsKeyPressed(KEY_P) || IsKeyPressed(KEY_ESCAPE)) {
        gameState = ST_PAUSE;
        pauseSel = 0;
        return;
    }
    dt = dt * speedMul;

    movePacman(dt);

    // level khatam?
    if (dotsLeft <= 0) {
        gameState = ST_LEVELDONE;
        waitTimer = 3.0f;
        sfx(3);
        return;
    }

    // ghosts ko ghar se nikalo
    for (int i = 0; i < 4; i++) {
        if (ghosts[i].state == GH_HOUSE) {
            ghosts[i].waitTime -= dt;
            if (ghosts[i].waitTime <= 0) {
                ghosts[i].state = GH_ACTIVE;
                ghosts[i].r = 11;           // ghar ke darwaze ke bahar
                ghosts[i].c = 13;
                ghosts[i].dir = DIR_LEFT;
                ghosts[i].prog = 0;
            }
        }
    }
    for (int i = 0; i < 4; i++) {
        moveGhost(i, dt);
    }

    // darr ka timer
    if (scaredTimer > 0) {
        scaredTimer -= dt;
        if (scaredTimer <= 0) {
            for (int i = 0; i < 4; i++) {
                ghosts[i].scared = false;
            }
        }
    }
    else {
        // scatter / chase badalna
        modeTimer -= dt;
        if (modeTimer <= 0) {
            scatterMode = !scatterMode;
            if (scatterMode) {
                modeTimer = 7.0f;
            }
            else {
                modeTimer = 20.0f;
            }
        }
    }

    // fruit
    if (fruitTimer > 0) {
        fruitTimer -= dt;
        float px = posX(pacman.c, pacman.dir, pacman.prog);
        float py = posY(pacman.r, pacman.dir, pacman.prog);
        float dx = px - 14.0f;
        float dy = py - 17.5f;
        if (dx * dx + dy * dy < 0.64f) {
            int pts = fruitPts[fruitKind()];
            giveScore(pts);
            popValue = pts;
            popX = 14.0f * TILE;
            popY = OFFY + 17.5f * TILE;
            popTimer = 1.0f;
            fruitTimer = 0;
            sfx(4);
        }
    }

    if (popTimer > 0) {
        popTimer -= dt;
    }
    if (msgTimer > 0) {
        msgTimer -= dt;
    }

    // pacman aur ghosts ka takrao
    float px = posX(pacman.c, pacman.dir, pacman.prog);
    float py = posY(pacman.r, pacman.dir, pacman.prog);
    for (int i = 0; i < 4; i++) {
        if (ghosts[i].state == GH_HOUSE) {
            continue;
        }
        float gx = posX(ghosts[i].c, ghosts[i].dir, ghosts[i].prog);
        float gy = posY(ghosts[i].r, ghosts[i].dir, ghosts[i].prog);
        float dx = px - gx;
        float dy = py - gy;
        if (dx * dx + dy * dy < 0.36f) {
            if (ghosts[i].scared) {
                // ghost kha liya: 200, 400, 800, 1600
                int pts = 200;
                for (int k = 0; k < ghostChain; k++) {
                    pts = pts * 2;
                }
                if (ghostChain < 3) {
                    ghostChain++;
                }
                giveScore(pts);
                popValue = pts;
                popX = gx * TILE;
                popY = OFFY + gy * TILE;
                popTimer = 1.0f;
                // ghost wapis ghar bhej do
                ghosts[i].state = GH_HOUSE;
                ghosts[i].scared = false;
                ghosts[i].r = houseR[i];
                ghosts[i].c = houseC[i];
                ghosts[i].dir = DIR_NONE;
                ghosts[i].prog = 0;
                ghosts[i].waitTime = 3.0f;
                sfx(1);
            }
            else {
                pacmanDies();
                return;
            }
        }
    }
}

void checkSpeedKeys() {
    if (IsKeyPressed(KEY_EQUAL) || IsKeyPressed(KEY_KP_ADD)) {
        if (speedMul < 0.9f) {
            speedMul = 1.0f;
        }
        else if (speedMul < 1.1f) {
            speedMul = 1.25f;
        }
        else {
            speedMul = 1.5f;
        }
    }
    if (IsKeyPressed(KEY_MINUS) || IsKeyPressed(KEY_KP_SUBTRACT)) {
        if (speedMul > 1.4f) {
            speedMul = 1.25f;
        }
        else if (speedMul > 1.1f) {
            speedMul = 1.0f;
        }
        else {
            speedMul = 0.75f;
        }
    }
}

// ---------- update: har state ke liye ----------
void updateGame(float dt) {
    if (menuMsgTimer > 0) {
        menuMsgTimer -= dt;
    }

    switch (gameState) {

    case ST_MENU:
        if (IsKeyPressed(KEY_UP) || IsKeyPressed(KEY_W)) {
            menuSel = (menuSel + 4) % 5;
        }
        if (IsKeyPressed(KEY_DOWN) || IsKeyPressed(KEY_S)) {
            menuSel = (menuSel + 1) % 5;
        }
        if (menuSel == 2) {
            if (IsKeyPressed(KEY_LEFT) || IsKeyPressed(KEY_A)) {
                diff = (diff + 2) % 3;
            }
            if (IsKeyPressed(KEY_RIGHT) || IsKeyPressed(KEY_D)) {
                diff = (diff + 1) % 3;
            }
        }
        if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_SPACE)) {
            if (menuSel == 0) {
                startNewGame();
            }
            else if (menuSel == 1) {
                char err[80];
                if (!readSave(err)) {
                    strcpy(menuMsg, err);
                    menuMsgTimer = 4.0f;
                }
            }
            else if (menuSel == 2) {
                diff = (diff + 1) % 3;
            }
            else if (menuSel == 3) {
                gameState = ST_INSTR;
            }
            else {
                quitNow = true;
            }
        }
        break;

    case ST_INSTR:
        if (GetKeyPressed() != 0) {
            gameState = ST_MENU;
        }
        break;

    case ST_READY:
        checkArrows();
        checkSpeedKeys();
        waitTimer -= dt;
        if (waitTimer <= 0 || IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_SPACE)) {
            gameState = ST_PLAY;
        }
        break;

    case ST_PLAY:
        checkSpeedKeys();
        playFrame(dt);
        break;

    case ST_PAUSE:
        checkSpeedKeys();
        if (msgTimer > 0) {
            msgTimer -= dt;
        }
        if (IsKeyPressed(KEY_UP) || IsKeyPressed(KEY_W)) {
            pauseSel = (pauseSel + 3) % 4;
        }
        if (IsKeyPressed(KEY_DOWN) || IsKeyPressed(KEY_S)) {
            pauseSel = (pauseSel + 1) % 4;
        }
        if (IsKeyPressed(KEY_P) || IsKeyPressed(KEY_ESCAPE)) {
            gameState = ST_PLAY;
            msgTimer = 0;
        }
        else if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_SPACE)) {
            if (pauseSel == 0) {
                gameState = ST_PLAY;
                msgTimer = 0;
            }
            else if (pauseSel == 1) {
                redoLevel();
            }
            else if (pauseSel == 2) {
                if (writeSave()) {
                    showMsg("Game saved!", 2.0f);
                }
                else {
                    showMsg("Could not save!", 2.0f);
                }
            }
            else {
                hasSave = saveFileThere();
                gameState = ST_MENU;
            }
        }
        break;

    case ST_DYING:
        waitTimer -= dt;
        if (waitTimer <= 0) {
            if (lives <= 0) {
                gameFinished();
            }
            else {
                resetPlayers();
                gameState = ST_READY;
                waitTimer = 2.0f;
            }
        }
        break;

    case ST_LEVELDONE:
        waitTimer -= dt;
        if (waitTimer <= 0) {
            goNextLevel();
        }
        break;

    case ST_NAME:
    {
        int key = GetKeyPressed();
        if (key >= KEY_A && key <= KEY_Z && initLen < 3) {
            initials[initLen] = (char)key;      // KEY_A se KEY_Z ke numbers capital letters ke hain
            initLen++;
            initials[initLen] = '\0';
        }
        if (key == KEY_BACKSPACE && initLen > 0) {
            initLen--;
            initials[initLen] = '\0';
        }
        if (key == KEY_ENTER && initLen > 0) {
            addToTable(initials, score);
            writeScores();
            hiScore = bestScore[0];
            gameState = ST_OVER;
        }
        break;
    }

    case ST_OVER:
        if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_SPACE)) {
            startNewGame();
        }
        if (IsKeyPressed(KEY_M)) {
            hasSave = saveFileThere();
            gameState = ST_MENU;
        }
        break;
    }
}

// =====================================================
//  DRAWING
// =====================================================
void paintPacman(float x, float y, float r, float face, float mouth) {
    Vector2 centre;
    centre.x = x;
    centre.y = y;
    DrawCircleSector(centre, r, face + mouth, face + 360.0f - mouth, 24, COL_YELLOW);
}

void paintGhost(float x, float y, Color col, int dir, bool scared, bool flash) {
    float r = 9.0f;
    Color body = col;
    if (scared) {
        if (flash) {
            body = WHITE;
        }
        else {
            body = COL_SCARED;
        }
    }
    // sar aur jism
    DrawCircle((int)x, (int)(y - 1), r, body);
    DrawRectangle((int)(x - r), (int)(y - 1), (int)(2 * r), (int)r - 3, body);
    // neeche ke teen "paon"
    DrawRectangle((int)(x - r), (int)(y + r - 4), 6, 4, body);
    DrawRectangle((int)(x - 3), (int)(y + r - 4), 6, 4, body);
    DrawRectangle((int)(x + 3), (int)(y + r - 4), 6, 4, body);

    if (scared) {
        // darra hua chehra
        Color face = COL_DOT;
        if (flash) {
            face = COL_RED;
        }
        DrawCircle((int)(x - 3), (int)(y - 3), 1.5f, face);
        DrawCircle((int)(x + 3), (int)(y - 3), 1.5f, face);
        DrawLine((int)(x - 5), (int)(y + 4), (int)(x + 5), (int)(y + 4), face);
    }
    else {
        // aankhein, pupil direction ki taraf
        DrawCircle((int)(x - 4), (int)(y - 3), 3.0f, WHITE);
        DrawCircle((int)(x + 4), (int)(y - 3), 3.0f, WHITE);
        int ex = colStep[dir] * 2;
        int ey = rowStep[dir] * 2;
        DrawCircle((int)(x - 4) + ex, (int)(y - 3) + ey, 1.5f, COL_SCARED);
        DrawCircle((int)(x + 4) + ex, (int)(y - 3) + ey, 1.5f, COL_SCARED);
    }
}

void paintFruit(int type, float x, float y) {
    int ix = (int)x;
    int iy = (int)y;
    if (type == 0) {
        // cherries: do circle
        DrawCircle(ix - 4, iy + 3, 4, fruitCol[0]);
        DrawCircle(ix + 4, iy + 4, 4, fruitCol[0]);
        DrawLine(ix - 4, iy - 1, ix + 1, iy - 8, COL_GREEN);
        DrawLine(ix + 4, iy, ix + 1, iy - 8, COL_GREEN);
    }
    else {
        // baqi fruits: ek bara circle aur upar patta
        DrawCircle(ix, iy + 1, 7, fruitCol[type]);
        DrawRectangle(ix - 1, iy - 8, 3, 3, COL_GREEN);
    }
}

Color ghostCol(int type) {
    if (type == 0) {
        return COL_RED;
    }
    if (type == 1) {
        return COL_PINK;
    }
    if (type == 2) {
        return COL_CYAN;
    }
    return COL_ORANGE;
}

void paintMaze(bool flashWhite) {
    Color wc = COL_WALL;
    if (flashWhite) {
        wc = WHITE;
    }
    bool pelletOn = ((int)(clockT * 4) % 2 == 0);
    for (int r = 0; r < ROWS; r++) {
        for (int c = 0; c < COLS; c++) {
            int x = c * TILE;
            int y = OFFY + r * TILE;
            char t = grid[r][c];
            if (t == '#') {
                DrawRectangle(x, y, TILE, TILE, COL_WALLBG);
                // sirf wahan kinara banao jahan paas mein deewar nahi
                bool up = (r == 0) || grid[r - 1][c] != '#';
                bool down = (r == ROWS - 1) || grid[r + 1][c] != '#';
                bool left = (c == 0) || grid[r][c - 1] != '#';
                bool right = (c == COLS - 1) || grid[r][c + 1] != '#';
                if (up) {
                    DrawRectangle(x, y, TILE, 2, wc);
                }
                if (down) {
                    DrawRectangle(x, y + TILE - 2, TILE, 2, wc);
                }
                if (left) {
                    DrawRectangle(x, y, 2, TILE, wc);
                }
                if (right) {
                    DrawRectangle(x + TILE - 2, y, 2, TILE, wc);
                }
            }
            else if (t == '-') {
                DrawRectangle(x, y + TILE / 2 - 2, TILE, 4, COL_PINK);
            }
            else if (t == '.') {
                DrawCircle(x + TILE / 2, y + TILE / 2, 2.0f, COL_DOT);
            }
            else if (t == 'o') {
                if (pelletOn) {
                    DrawCircle(x + TILE / 2, y + TILE / 2, 6.0f, COL_DOT);
                }
            }
        }
    }
}

void paintBottom() {
    int y = OFFY + ROWS * TILE + 25;
    for (int i = 0; i < lives - 1; i++) {
        paintPacman(25.0f + i * 30.0f, (float)y, 10.0f, 180.0f, 30.0f);
    }
    DrawText(TextFormat("SPEED %.2fx  (+/-)", speedMul), SCREEN_W / 2 - 60, y - 6, 14, COL_GREY);
    paintFruit(fruitKind(), SCREEN_W - 30.0f, (float)y);
}

void paintTop() {
    DrawText("SCORE", 20, 6, 16, WHITE);
    DrawText(TextFormat("%d", score), 20, 26, 20, WHITE);
    DrawText("HIGH SCORE", SCREEN_W / 2 - 50, 6, 16, WHITE);
    DrawText(TextFormat("%d", hiScore), SCREEN_W / 2 - 30, 26, 20, WHITE);
    DrawText("LEVEL", SCREEN_W - 80, 6, 16, WHITE);
    DrawText(TextFormat("%d", level), SCREEN_W - 80, 26, 20, WHITE);
}

void paintMsg(const char t[]) {
    int w = MeasureText(t, 24);
    int y = OFFY + 17 * TILE;
    DrawRectangle((SCREEN_W - w) / 2 - 10, y - 4, w + 20, 34, BLACK);
    DrawRectangle((SCREEN_W - w) / 2 - 10, y - 4, w + 20, 2, COL_WALL);
    DrawRectangle((SCREEN_W - w) / 2 - 10, y + 28, w + 20, 2, COL_WALL);
    centerText(t, y + 2, 24, COL_YELLOW);
}

void paintChars(bool showGhosts) {
    // fruit
    if (fruitTimer > 0) {
        paintFruit(fruitKind(), 14.0f * TILE, OFFY + 17.5f * TILE);
    }

    // pacman
    float px = posX(pacman.c, pacman.dir, pacman.prog) * TILE;
    float py = OFFY + posY(pacman.r, pacman.dir, pacman.prog) * TILE;
    float mouth = 25.0f;
    if (pacman.dir != DIR_NONE) {
        // mooh khulta band hota hai
        if ((int)(clockT * 10) % 2 == 0) {
            mouth = 40.0f;
        }
        else {
            mouth = 5.0f;
        }
    }
    if (gameState == ST_DYING) {
        float t = 1.0f - waitTimer / 2.0f;
        float m = 5.0f + 175.0f * t;
        if (t < 0.95f) {
            paintPacman(px, py, 9.5f, 270.0f, m);
        }
    }
    else {
        paintPacman(px, py, 9.5f, faceAngle[pacman.face], mouth);
    }

    // ghosts
    if (showGhosts) {
        bool flash = (scaredTimer > 0 && scaredTimer < 2.0f && ((int)(scaredTimer * 5) % 2 == 0));
        for (int i = 0; i < 4; i++) {
            float gx = posX(ghosts[i].c, ghosts[i].dir, ghosts[i].prog) * TILE;
            float gy = OFFY + posY(ghosts[i].r, ghosts[i].dir, ghosts[i].prog) * TILE;
            int d = ghosts[i].dir;
            if (d == DIR_NONE) {
                d = DIR_UP;
            }
            paintGhost(gx, gy, ghostCol(i), d, ghosts[i].scared, flash);
        }
    }

    // "200" wala popup
    if (popTimer > 0) {
        DrawText(TextFormat("%d", popValue), (int)popX - 10, (int)popY - 7, 14, COL_CYAN);
    }
}

void paintMenu() {
    centerText("PAC-MAN", 70, 72, COL_YELLOW);

    // pacman ghosts ke aage bhaag raha hai
    int x = (int)(clockT * 120) % (SCREEN_W + 260) - 40;
    paintPacman((float)x, 190.0f, 14.0f, 0.0f, 25.0f);
    for (int i = 0; i < 4; i++) {
        paintGhost((float)(x - 50 - i * 34), 190.0f, ghostCol(i), DIR_RIGHT, false, false);
    }

    const char diffName[3][8] = { "EASY", "MEDIUM", "HARD" };
    char items[5][40];
    strcpy(items[0], "NEW GAME");
    strcpy(items[1], "CONTINUE SAVED GAME");
    strcpy(items[2], "DIFFICULTY: < ");
    strcat(items[2], diffName[diff]);
    strcat(items[2], " >");
    strcpy(items[3], "INSTRUCTIONS");
    strcpy(items[4], "EXIT");

    for (int i = 0; i < 5; i++) {
        Color col = WHITE;
        if (i == 1 && !hasSave) {
            col = COL_GREY;
        }
        if (i == menuSel) {
            col = COL_YELLOW;
        }
        int y = 260 + i * 44;
        centerText(items[i], y, 26, col);
        if (i == menuSel) {
            int w = MeasureText(items[i], 26);
            paintPacman((SCREEN_W - w) / 2 - 24.0f, y + 13.0f, 10.0f, 0.0f, 25.0f);
        }
    }
    if (menuMsgTimer > 0) {
        centerText(menuMsg, 490, 16, COL_MSG);
    }

    centerText("HIGH SCORES", 530, 20, COL_CYAN);
    for (int i = 0; i < 5; i++) {
        centerText(TextFormat("%d.  %s   %d", i + 1, bestName[i], bestScore[i]), 558 + i * 22, 18, WHITE);
    }
    centerText("Up/Down: choose    Enter: select", SCREEN_H - 24, 14, COL_GREY);
}

void paintHelp() {
    centerText("HOW TO PLAY", 30, 40, COL_YELLOW);
    int y = 100;
    DrawText("GOAL", 40, y, 22, COL_CYAN);
    y += 28;
    DrawText("Eat all 240 dots and avoid the four ghosts.", 40, y, 18, WHITE);
    y += 36;
    DrawText("CONTROLS", 40, y, 22, COL_CYAN);
    y += 28;
    DrawText("Arrow keys / WASD ... move Pac-Man", 40, y, 18, WHITE);
    y += 24;
    DrawText("P or Esc ........... pause / resume", 40, y, 18, WHITE);
    y += 24;
    DrawText("+ / - .............. game speed", 40, y, 18, WHITE);
    y += 24;
    DrawText("Enter / Space ...... select / skip READY", 40, y, 18, WHITE);
    y += 36;
    DrawText("SCORING", 40, y, 22, COL_CYAN);
    y += 28;
    DrawText("Dot 10    Power pellet 50", 40, y, 18, WHITE);
    y += 24;
    DrawText("Blue ghosts 200, 400, 800, 1600", 40, y, 18, WHITE);
    y += 24;
    DrawText("Fruit 100 (cherry) to 1000 (melon)", 40, y, 18, WHITE);
    y += 24;
    DrawText("Extra life at 10,000 points", 40, y, 18, WHITE);
    y += 36;
    DrawText("GHOSTS", 40, y, 22, COL_CYAN);
    y += 30;
    const char gname[4][40] = { "Blinky - chases you directly", "Pinky - ambushes ahead of you",
                                "Inky - also goes ahead of you", "Clyde - chases, then runs away" };
    for (int i = 0; i < 4; i++) {
        paintGhost(55.0f, (float)(y + 9), ghostCol(i), DIR_RIGHT, false, false);
        DrawText(gname[i], 80, y, 18, WHITE);
        y += 26;
    }
    y += 10;
    DrawText("Power pellets turn the ghosts blue - eat them!", 40, y, 18, WHITE);
    y += 24;
    DrawText("Use the side tunnels to escape.", 40, y, 18, WHITE);
    centerText("Press any key to go back", SCREEN_H - 40, 18, COL_YELLOW);
}

void paintNameScreen() {
    centerText("NEW HIGH SCORE!", 200, 44, COL_YELLOW);
    centerText(TextFormat("Your score: %d", score), 270, 28, WHITE);
    centerText("Type your initials (3 letters):", 340, 20, COL_CYAN);
    char shown[8];
    strcpy(shown, initials);
    if ((int)(clockT * 2) % 2 == 0 && initLen < 3) {
        strcat(shown, "_");
    }
    centerText(shown, 380, 48, WHITE);
    centerText("Press Enter to confirm", 460, 18, COL_GREY);
}

void paintGameOver() {
    centerText("GAME OVER", 100, 60, COL_MSG);
    centerText(TextFormat("Final score: %d", score), 190, 28, WHITE);
    centerText(TextFormat("High score: %d", hiScore), 228, 28, COL_YELLOW);
    centerText("TOP 5", 300, 24, COL_CYAN);
    for (int i = 0; i < 5; i++) {
        centerText(TextFormat("%d.  %s   %d", i + 1, bestName[i], bestScore[i]), 336 + i * 30, 22, WHITE);
    }
    centerText("Enter: play again from Level 1", 540, 20, COL_YELLOW);
    centerText("M: main menu", 574, 20, COL_YELLOW);
}

void paintPause() {
    DrawRectangle(0, OFFY, SCREEN_W, ROWS * TILE, Fade(BLACK, 0.8f));
    centerText("PAUSED", 220, 56, COL_YELLOW);
    const char items[4][20] = { "RESUME", "RESTART LEVEL", "SAVE GAME", "MAIN MENU" };
    for (int i = 0; i < 4; i++) {
        Color col = WHITE;
        if (i == pauseSel) {
            col = COL_YELLOW;
        }
        int y = 320 + i * 44;
        centerText(items[i], y, 26, col);
        if (i == pauseSel) {
            int w = MeasureText(items[i], 26);
            paintPacman((SCREEN_W - w) / 2 - 24.0f, y + 13.0f, 10.0f, 0.0f, 25.0f);
        }
    }
    if (msgTimer > 0) {
        centerText(msgText, 520, 20, COL_CYAN);
    }
}

void drawScreen() {
    switch (gameState) {
    case ST_MENU:
        paintMenu();
        return;
    case ST_INSTR:
        paintHelp();
        return;
    case ST_NAME:
        paintNameScreen();
        return;
    case ST_OVER:
        paintGameOver();
        return;
    }

    // baqi sab states mein maze dikhta hai
    bool flash = false;
    if (gameState == ST_LEVELDONE) {
        flash = ((int)(waitTimer * 4) % 2 == 0);
    }
    paintMaze(flash);
    paintTop();
    paintBottom();

    if (gameState == ST_LEVELDONE) {
        paintChars(false);
        paintMsg("LEVEL COMPLETE!");
    }
    else if (gameState == ST_DYING) {
        paintChars(waitTimer > 1.6f);
    }
    else {
        paintChars(true);
    }

    if (gameState == ST_READY) {
        paintMsg("READY!");
    }
    if (gameState == ST_PLAY && msgTimer > 0) {
        paintMsg(msgText);
    }
    if (gameState == ST_PAUSE) {
        paintPause();
    }
}

// =====================================================
//  main
// =====================================================
int main() {
    srand((unsigned int)time(0));
    InitWindow(SCREEN_W, SCREEN_H, "Pac-Man");
    SetExitKey(KEY_NULL);           // Esc se window band na ho, pause ho
    SetTargetFPS(60);

    InitAudioDevice();
    loadAllSounds();
    sfx(6);

    readScores();
    resetMaze();
    resetPlayers();
    hasSave = saveFileThere();

    while (!WindowShouldClose() && !quitNow) {
        float dt = GetFrameTime();
        if (dt > 0.033f) {
            dt = 0.033f;
        }
        clockT += dt;

        updateGame(dt);

        BeginDrawing();
        ClearBackground(BLACK);
        drawScreen();
        EndDrawing();
    }

    for (int i = 0; i < 7; i++) {
        if (soundLoaded[i]) {
            UnloadSound(sounds[i]);
        }
    }
    CloseAudioDevice();
    CloseWindow();
    return 0;
}