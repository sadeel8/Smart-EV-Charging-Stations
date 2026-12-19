#include <graphics.h>
#include <conio.h>
#include <cstdlib>
#include <cstring>
#include <cmath>
#include <cstdio>

int W, H;
struct Col { int r, g, b; };
bool nightMode = false;
Col mk(int r, int g, int b) { Col c; c.r = r; c.g = g; c.b = b; return c; }

int clampi(int v) { return v < 0 ? 0 : (v > 255 ? 255 : v); }

// [NIGHT] تغميق + tint ازرق بالليل
int C(Col c, float f = 1.0f)
{
    float r = c.r * f, g = c.g * f, b = c.b * f;
    if (nightMode) { r *= 0.30f; g *= 0.38f; b *= 0.62f; }
    return COLOR(clampi((int)r), clampi((int)g), clampi((int)b));
}

// [NIGHT] الابيض كمان بيتغمّق بالليل
#undef WHITE
#define WHITE (C(mk(255, 255, 255)))

bool sameColor(int a, int b)
{
    return RED_VALUE(a) == RED_VALUE(b) && GREEN_VALUE(a) == GREEN_VALUE(b) &&
           BLUE_VALUE(a) == BLUE_VALUE(b);
}

/* palette */
Col C_GRASS     = mk(112, 168, 70);
Col C_ASPHALT   = mk(72, 75, 82);
Col C_SIDEWALK  = mk(200, 200, 194);
Col C_LOT       = mk(158, 160, 163);
Col C_CONCRETE  = mk(198, 198, 192);
Col C_YELLOW    = mk(246, 190, 22);
Col C_TEAL      = mk(16, 122, 108);
Col C_SOLAR     = mk(28, 56, 128);
Col C_NAVY      = mk(38, 48, 60);
Col C_EVGREEN   = mk(64, 190, 80);


/*  Basic drawing helpers (all built on the lecture functions)         */

void normalLine() { setlinestyle(SOLID_LINE, 0, NORM_WIDTH); }

void setFill(int c)
{
    setcolor(c);
    setfillstyle(SOLID_FILL, c);
}

/* filled rectangle : bar */
void rectF(int x1, int y1, int x2, int y2, int c)
{
    setFill(c);
    bar(x1, y1, x2, y2);
}

/* filled circle / ellipse : fillellipse */
void circleF(int x, int y, int r, int c)
{
    setFill(c);
    fillellipse(x, y, r, r);
}

void ellipseF(int x, int y, int rx, int ry, int c)
{
    setFill(c);
    fillellipse(x, y, rx, ry);
}

/* rounded rectangle : two bars + four fillellipse corners */
void roundRectF(int x1, int y1, int x2, int y2, int r, int c)
{
    setFill(c);
    bar(x1 + r, y1, x2 - r, y2);
    bar(x1, y1 + r, x2, y2 - r);
    fillellipse(x1 + r, y1 + r, r, r);
    fillellipse(x2 - r, y1 + r, r, r);
    fillellipse(x1 + r, y2 - r, r, r);
    fillellipse(x2 - r, y2 - r, r, r);
}

/* filled polygon : outline with moveto / lineto, then floodfill inside it. */
void polygonFill(int n, int *p, int c, int sx = -1, int sy = -1)
{
    setcolor(c);
    normalLine();
    moveto(p[0], p[1]);
    for (int i = 1; i < n; i++) lineto(p[2 * i], p[2 * i + 1]);
    lineto(p[0], p[1]);

    if (sx < 0) {
        long ax = 0, ay = 0;
        for (int i = 0; i < n; i++) { ax += p[2 * i]; ay += p[2 * i + 1]; }
        sx = (int)(ax / n);
        sy = (int)(ay / n);
    }
    setfillstyle(SOLID_FILL, c);
    floodfill(sx, sy, c);
}

/* solid line with a chosen thickness */
void lineC(int x1, int y1, int x2, int y2, int c, int thick = NORM_WIDTH)
{
    setcolor(c);
    setlinestyle(SOLID_LINE, 0, thick);
    line(x1, y1, x2, y2);
    normalLine();
}

/* dashed line : setlinestyle with a user bit pattern */
void dashLine(int x1, int y1, int x2, int y2, int c, unsigned pattern, int thick)
{
    setcolor(c);
    setlinestyle(USERBIT_LINE, pattern, thick);
    line(x1, y1, x2, y2);
    normalLine();
}

const unsigned ROUTE_DASH  = 0xFFC0;   /* 10 on, 6 off */
const unsigned CENTER_DASH = 0xFFF0;   /* 12 on, 4 off */
const unsigned LANE_DASH   = 0xFF00;   /*  8 on, 8 off */

void textAt(int x, int y, const char *s, int font, int size, int col, int bk,
            int hj = CENTER_TEXT, int vj = CENTER_TEXT)
{
    setbkcolor(bk);
    setcolor(col);
    settextstyle(font, HORIZ_DIR, size);
    settextjustify(hj, vj);
    outtextxy(x, y, (char *)s);
}

/* [NIGHT] توهّج حوالين مصدر ضوء (بالليل بس) */
void glow(int cx, int cy, int r, Col tint)
{
    if (!nightMode) return;
    for (int y = cy - r; y <= cy + r; y++)
        for (int x = cx - r; x <= cx + r; x++) {
            if (x < 0 || y < 0 || x >= W || y >= H) continue;
            int dx = x - cx, dy = y - cy;
            float d = sqrt((float)(dx * dx + dy * dy));
            if (d >= r) continue;
            float k = 1.0f - d / r;
            k = k * k * 0.9f;
            int p = getpixel(x, y);
            putpixel(x, y, COLOR(clampi(RED_VALUE(p)   + (int)(tint.r * k)),
                                 clampi(GREEN_VALUE(p) + (int)(tint.g * k)),
                                 clampi(BLUE_VALUE(p)  + (int)(tint.b * k))));
        }
}


/*  [TRAFFIC] Traffic Light class (زميلك) + دعم الليل                  */

class TrafficLight {
private:
    int x, y;
    const char *state;

    int boxColor;
    int borderColor;

    int redOff, yellowOff, greenOff;
    int redOn, yellowOn, greenOn;

public:
    TrafficLight(int posX, int posY, const char *initialState = "GREEN")
        : x(posX), y(posY), state(initialState)
    {
        boxColor    = C(mk(31, 41, 55));
        borderColor = WHITE;

        redOff    = C(mk(69, 10, 10));
        yellowOff = C(mk(66, 32, 6));
        greenOff  = C(mk(5, 46, 22));

        // [NIGHT] اللمبات المضيئة بتضل ساطعة بالليل
        redOn     = nightMode ? COLOR(255, 70, 70)  : C(mk(239, 68, 68));
        yellowOn  = nightMode ? COLOR(255, 225, 40) : C(mk(250, 204, 21));
        greenOn   = nightMode ? COLOR(50, 240, 120) : C(mk(34, 197, 94));
    }

    void setState(const char *newState)
    {
        state = newState;
        draw();
    }

    void draw()
    {
        int redColor    = redOff;
        int yellowColor = yellowOff;
        int greenColor  = greenOff;

        if (strcmp(state, "RED") == 0) {
            redColor = redOn;
        } else if (strcmp(state, "YELLOW") == 0) {
            yellowColor = yellowOn;
        } else if (strcmp(state, "GREEN") == 0) {
            greenColor = greenOn;
        }

        /* Traffic light housing rectangle */
        rectF(x - 8, y - 22, x + 8, y + 22, boxColor);
        setcolor(borderColor);
        normalLine();
        rectangle(x - 8, y - 22, x + 8, y + 22);

        /* Red, yellow, and green lamps */
        circleF(x, y - 14, 5, redColor);
        circleF(x, y,      5, yellowColor);
        circleF(x, y + 14, 5, greenColor);
    }
};


/*  Areas where trees must not be planted                              */

struct Box { int x1, y1, x2, y2; };
Box blocked[200];
int nBlocked = 0;

void block(int x1, int y1, int x2, int y2)
{
    if (nBlocked < 200) {
        blocked[nBlocked].x1 = x1; blocked[nBlocked].y1 = y1;
        blocked[nBlocked].x2 = x2; blocked[nBlocked].y2 = y2;
        nBlocked++;
    }
}

bool isFree(int x, int y, int r)
{
    if (x - r < 0 || x + r > W || y - r < 0 || y + r > H) return false;
    for (int i = 0; i < nBlocked; i++) {
        Box &b = blocked[i];
        if (x + r > b.x1 && x - r < b.x2 && y + r > b.y1 && y - r < b.y2) return false;
    }
    return true;
}


/*  Nature: grass, trees, bushes, flowers                              */

void drawGrass()
{
    setbkcolor(C(C_GRASS));
    cleardevice();

    for (int i = 0; i < 1800; i++) {
        int x = rand() % W, y = rand() % H;
        float f = 0.86f + (rand() % 26) / 100.0f;
        ellipseF(x, y, 3 + rand() % 7, 2 + rand() % 4, C(C_GRASS, f));
    }
    for (int i = 0; i < 9000; i++) {
        float f = (rand() % 2) ? 0.8f : 1.15f;
        putpixel(rand() % W, rand() % H, C(C_GRASS, f));
    }
}

void drawTree(int x, int y, int r)
{
    float t = 0.9f + (rand() % 20) / 100.0f;
    ellipseF(x + r / 3, y + r - 2, r, r / 3 + 1, C(mk(70, 112, 45)));
    rectF(x - 2, y + r / 2, x + 2, y + r + 2, C(mk(105, 72, 40)));
    circleF(x, y, r, C(mk(38, 98, 34), t));
    circleF(x - r / 3, y - r / 5, r * 7 / 10, C(mk(56, 128, 42), t));
    circleF(x + r / 3, y - r / 6, r * 65 / 100, C(mk(52, 120, 40), t));
    circleF(x - r / 5, y - r / 2, r / 2, C(mk(88, 158, 58), t));
    circleF(x + r / 6, y - r / 2, r / 3, C(mk(122, 186, 74), t));
}

void drawBush(int x, int y, int r)
{
    circleF(x, y, r, C(mk(40, 105, 38)));
    circleF(x - 1, y - 1, r - 2, C(mk(70, 140, 52)));
    int flowers[4][3] = { {235, 120, 170}, {190, 120, 220}, {250, 215, 60}, {250, 250, 250} };
    int k = rand() % 4;
    // [NIGHT] الازهار كمان بتمر على C()
    if (rand() % 2) circleF(x + rand() % 5 - 2, y - rand() % 3, 1,
                            C(mk(flowers[k][0], flowers[k][1], flowers[k][2])));
}

void hedgeRow(int x1, int x2, int y)
{
    for (int x = x1; x <= x2; x += 9) drawBush(x, y + rand() % 3, 5 + rand() % 2);
}


/*  Roads                                                              */

const int MAIN_Y1 = 320, MAIN_Y2 = 390;     /* main horizontal road  */
const int BOT_Y1 = 612, BOT_Y2 = 642;       /* bottom road           */
const int RA_X1 = 365, RA_X2 = 425;         /* left vertical road    */
const int RB_X1 = 775, RB_X2 = 835;         /* right vertical road   */
const int RBT_X = 600, RBT_Y = 355;         /* roundabout centre     */

void crosswalkV(int x1, int x2, int y1, int y2)
{
    for (int x = x1 + 3; x + 4 < x2; x += 8) rectF(x, y1, x + 4, y2, WHITE);
}

void crosswalkH(int y1, int y2, int x1, int x2)
{
    for (int y = y1 + 3; y + 4 < y2; y += 8) rectF(x1, y, x2, y + 4, WHITE);
}

void drawRoads()
{
    int sw = 8;

    setbkcolor(C(C_SIDEWALK));
    setcolor(C(C_SIDEWALK));
    setfillstyle(HATCH_FILL, C(C_SIDEWALK, 0.9f));
    bar(0, MAIN_Y1 - sw, W, MAIN_Y2 + sw);
    bar(0, BOT_Y1 - sw, W, BOT_Y2 + sw);
    bar(RA_X1 - sw, 0, RA_X2 + sw, BOT_Y2);
    bar(RB_X1 - sw, 0, RB_X2 + sw, BOT_Y2);
    fillellipse(RBT_X, RBT_Y, 66, 66);

    rectF(0, MAIN_Y1, W, MAIN_Y2, C(C_ASPHALT));
    rectF(0, BOT_Y1, W, BOT_Y2, C(C_ASPHALT));
    rectF(RA_X1, 0, RA_X2, BOT_Y2, C(C_ASPHALT));
    rectF(RB_X1, 0, RB_X2, BOT_Y2, C(C_ASPHALT));
    circleF(RBT_X, RBT_Y, 58, C(C_ASPHALT));

    setcolor(C(C_SIDEWALK, 0.8f));
    circle(RBT_X, RBT_Y, 59);

    int segs[4][2] = { {0, RA_X1}, {RA_X2, 538}, {662, RB_X1}, {RB_X2, W} };
    for (int i = 0; i < 4; i++) {
        lineC(segs[i][0], MAIN_Y1 + 4, segs[i][1], MAIN_Y1 + 4, C(mk(220, 220, 220)), THICK_WIDTH);
        lineC(segs[i][0], MAIN_Y2 - 4, segs[i][1], MAIN_Y2 - 4, C(mk(220, 220, 220)), THICK_WIDTH);
        dashLine(segs[i][0] + 6, RBT_Y, segs[i][1] - 6, RBT_Y, C(C_YELLOW), CENTER_DASH, THICK_WIDTH);
    }

    int ax = (RA_X1 + RA_X2) / 2, bx = (RB_X1 + RB_X2) / 2;
    dashLine(ax, 0, ax, MAIN_Y1 - 24, WHITE, LANE_DASH, THICK_WIDTH);
    dashLine(ax, MAIN_Y2 + 26, ax, BOT_Y1 - 4, WHITE, LANE_DASH, THICK_WIDTH);
    dashLine(bx, 0, bx, MAIN_Y1 - 24, WHITE, LANE_DASH, THICK_WIDTH);
    dashLine(bx, MAIN_Y2 + 26, bx, BOT_Y1 - 4, WHITE, LANE_DASH, THICK_WIDTH);
    dashLine(0, (BOT_Y1 + BOT_Y2) / 2, W, (BOT_Y1 + BOT_Y2) / 2, WHITE, LANE_DASH, THICK_WIDTH);

    crosswalkV(RA_X1, RA_X2, MAIN_Y1 - 20, MAIN_Y1 - 6);
    crosswalkV(RA_X1, RA_X2, MAIN_Y2 + 6, MAIN_Y2 + 20);
    crosswalkV(RB_X1, RB_X2, MAIN_Y1 - 20, MAIN_Y1 - 6);
    crosswalkV(RB_X1, RB_X2, MAIN_Y2 + 6, MAIN_Y2 + 20);
    crosswalkH(MAIN_Y1, MAIN_Y2, 500, 516);
    crosswalkH(MAIN_Y1, MAIN_Y2, 684, 700);

    int asphalt = C(C_ASPHALT);
    for (int i = 0; i < 25000; i++) {
        int x = rand() % W, y = rand() % H;
        if (sameColor(getpixel(x, y), asphalt))
            putpixel(x, y, C(C_ASPHALT, (rand() % 2) ? 0.88f : 1.12f));
    }

    circleF(RBT_X, RBT_Y, 35, C(mk(96, 158, 62)));
    setcolor(C(mk(235, 235, 232)));
    setlinestyle(SOLID_LINE, 0, THICK_WIDTH);
    circle(RBT_X, RBT_Y, 35);
    normalLine();
    for (int a = 0; a < 360; a += 30) {
        float rad = a * 3.14159f / 180.0f;
        drawBush(RBT_X + (int)(26 * cos(rad)), RBT_Y + (int)(26 * sin(rad)), 5);
    }
    drawTree(RBT_X, RBT_Y - 4, 20);

    block(0, MAIN_Y1 - sw - 2, W, MAIN_Y2 + sw + 2);
    block(0, BOT_Y1 - sw - 2, W, BOT_Y2 + sw + 2);
    block(RA_X1 - sw - 2, 0, RA_X2 + sw + 2, BOT_Y2);
    block(RB_X1 - sw - 2, 0, RB_X2 + sw + 2, BOT_Y2);
    block(RBT_X - 68, RBT_Y - 68, RBT_X + 68, RBT_Y + 68);
}


/*  Vehicles    */

void drawParkedCar(int cx, int top, Col col)
{
    ellipseF(cx, top + 44, 19, 4, C(mk(90, 92, 96)));
    rectF(cx - 17, top + 39, cx - 12, top + 46, BLACK);
    rectF(cx + 12, top + 39, cx + 17, top + 46, BLACK);
    roundRectF(cx - 17, top + 16, cx + 17, top + 42, 5, C(col));
    int cab[8] = { cx - 11, top + 1, cx + 11, top + 1, cx + 15, top + 20, cx - 15, top + 20 };
    polygonFill(4, cab, C(col, 0.85f));
    roundRectF(cx - 10, top, cx + 10, top + 8, 3, C(col, 1.15f));
    int ws[8] = { cx - 10, top + 9, cx + 10, top + 9, cx + 14, top + 20, cx - 14, top + 20 };
    polygonFill(4, ws, C(mk(42, 52, 68)));
    lineC(cx - 6, top + 11, cx - 9, top + 18, C(mk(140, 160, 185)));
    rectF(cx - 19, top + 18, cx - 16, top + 21, C(col, 0.7f));
    rectF(cx + 16, top + 18, cx + 19, top + 21, C(col, 0.7f));
    lineC(cx - 14, top + 30, cx + 14, top + 30, C(col, 0.75f));
    rectF(cx - 15, top + 32, cx - 8, top + 35, C(mk(250, 250, 235)));
    rectF(cx + 8, top + 32, cx + 15, top + 35, C(mk(250, 250, 235)));
    rectF(cx - 6, top + 33, cx + 6, top + 37, C(mk(35, 35, 40)));
    setcolor(C(mk(90, 90, 95)));
    rectangle(cx - 6, top + 33, cx + 6, top + 37);
    rectF(cx - 16, top + 39, cx + 16, top + 42, C(col, 0.6f));
}

void drawRoadCar(int x, int y, Col col)
{
    ellipseF(x, y + 9, 21, 4, C(mk(45, 47, 52)));
    int cab[8] = { x - 11, y - 3, x - 6, y - 11, x + 8, y - 11, x + 13, y - 3 };
    polygonFill(4, cab, C(col, 0.85f));
    int win[8] = { x - 8, y - 3, x - 4, y - 9, x + 6, y - 9, x + 10, y - 3 };
    polygonFill(4, win, C(mk(170, 195, 215)));
    lineC(x + 1, y - 9, x + 1, y - 3, C(col, 0.85f));
    roundRectF(x - 20, y - 4, x + 20, y + 7, 4, C(col));
    // [NIGHT] ضو امامي مضيء + توهّج
    rectF(x + 17, y - 2, x + 20, y + 1, nightMode ? COLOR(255, 255, 210) : C(mk(255, 245, 200)));
    rectF(x - 20, y - 2, x - 18, y + 1, C(mk(200, 30, 30)));
    circleF(x - 11, y + 7, 4, BLACK);
    circleF(x + 11, y + 7, 4, BLACK);
    setcolor(C(mk(160, 160, 160)));
    circle(x - 11, y + 7, 1);
    circle(x + 11, y + 7, 1);
    glow(x + 26, y - 1, 22, mk(255, 240, 180));
}

void drawCarIcon(int cx, int cy, int s, int col, int bg)
{
    int cab[8] = { cx - s * 6 / 10, cy - s / 10, cx - s * 4 / 10, cy - s * 6 / 10,
                   cx + s * 4 / 10, cy - s * 6 / 10, cx + s * 6 / 10, cy - s / 10 };
    polygonFill(4, cab, col);
    int win[8] = { cx - s * 45 / 100, cy - s / 10, cx - s * 3 / 10, cy - s * 47 / 100,
                   cx + s * 3 / 10, cy - s * 47 / 100, cx + s * 45 / 100, cy - s / 10 };
    polygonFill(4, win, bg);
    roundRectF(cx - s, cy - s / 10, cx + s, cy + s / 2, s / 6 + 1, col);
    circleF(cx - s * 6 / 10, cy + s / 5, s / 7 + 1, bg);
    circleF(cx + s * 6 / 10, cy + s / 5, s / 7 + 1, bg);
    rectF(cx - s / 4, cy + s / 5, cx + s / 4, cy + s / 5 + s / 12, bg);
    rectF(cx - s * 85 / 100, cy + s / 2, cx - s * 5 / 10, cy + s * 75 / 100, col);
    rectF(cx + s * 5 / 10, cy + s / 2, cx + s * 85 / 100, cy + s * 75 / 100, col);
}


/*  Charging station        */

int ledX[40], ledY[40], nLed = 0;
// [CHARGER] تقدّم الشحن وحالة كل شاحن (مشغول / متاح)
int chargeProgress[40] = {0};
bool ledBusy[40] = {false};

// [CHARGER] لون خلفية شاشة الشاحن (بالليل ازرق مضيء شوي)
int screenBgColor()
{
    return nightMode ? COLOR(15, 55, 70) : C(mk(30, 45, 55));
}

void drawCharger(int x, int y)
{
    rectF(x - 6, y + 25, x + 6, y + 28, C(mk(90, 95, 100)));
    roundRectF(x - 6, y - 1, x + 6, y + 26, 3, C(mk(70, 80, 90)));
    roundRectF(x - 5, y, x + 5, y + 25, 3, C(mk(232, 235, 238)));

    // [CHARGER] خلفية الشاشة + الاطار (شريط الشحن بينرسم بالحلقة)
    rectF(x - 3, y + 4, x + 3, y + 11, screenBgColor());
    setcolor(C(mk(60, 70, 80)));
    rectangle(x - 3, y + 4, x + 3, y + 11);
    chargeProgress[nLed] = 0;

    rectF(x - 3, y + 14, x + 3, y + 15, C(mk(60, 200, 90)));
    ledX[nLed] = x; ledY[nLed] = y + 14; ledBusy[nLed] = false; nLed++;

    setcolor(C(mk(20, 20, 22)));
    arc(x + 5, y + 25, 0, 90, 9);
    arc(x + 5, y + 25, 270, 360, 9);

    // [NIGHT] توهّج الشاشة بالليل
    glow(x, y + 8, 12, mk(0, 120, 140));
}

// [CHARGER] شريط تقدّم الشحن على شاشة الشاحن
void drawChargingProgress(int x, int y, int progress)
{
    int progressColor = nightMode ? COLOR(60, 230, 100) : C(mk(60, 200, 90));

    rectF(x - 3, y + 4, x + 3, y + 11, screenBgColor());

    int width = progress * 6 / 100;
    if (width > 0)
        rectF(x - 3, y + 7, x - 3 + width, y + 9, progressColor);

    setcolor(C(mk(60, 70, 80)));
    rectangle(x - 3, y + 4, x + 3, y + 11);
}

void drawSolarCanopy(int x1, int x2, int y1, int y2)
{
    int frame[8] = { x1 + 6, y1 - 2, x2 - 6, y1 - 2, x2 + 2, y2 + 1, x1 - 2, y2 + 1 };
    polygonFill(4, frame, C(mk(205, 210, 215)));
    int panel[8] = { x1 + 7, y1, x2 - 7, y1, x2, y2, x1, y2 };
    polygonFill(4, panel, C(C_SOLAR));

    int refl[8] = { x1 + 30, y1 + 1, x1 + 60, y1 + 1, x1 + 52, y2 - 1, x1 + 18, y2 - 1 };
    polygonFill(4, refl, C(C_SOLAR, 1.25f));

    int cells = 10;
    for (int i = 1; i < cells; i++) {
        int xt = x1 + 7 + (x2 - x1 - 14) * i / cells;
        int xb = x1 + (x2 - x1) * i / cells;
        lineC(xt, y1, xb, y2, C(mk(95, 135, 200)));
    }
    int ym = (y1 + y2) / 2;
    lineC(x1 + 4, ym, x2 - 4, ym, C(mk(95, 135, 200)));

    rectF(x1, y2 + 1, x2, y2 + 5, C(mk(226, 229, 232)));
    rectF(x1, y2 + 6, x2, y2 + 7, C(C_TEAL));
}

void drawStationSign(int x1, int y1, int x2, int y2)
{
    setcolor(C(mk(90, 95, 100)));
    setfillstyle(SOLID_FILL, C(mk(130, 135, 140)));
    bar3d(x1 - 3, y2 - 4, x2 - 1, y2 + 2, 4, 1);

    roundRectF(x1, y1, x2, y2, 5, C(C_TEAL, 0.75f));
    roundRectF(x1 + 2, y1 + 2, x2 - 2, y2 - 6, 4, C(C_TEAL));
    rectF(x1 + 2, y1 + 6, x1 + 5, y2 - 10, C(mk(50, 165, 145)));
    int cx = (x1 + x2) / 2;
    drawCarIcon(cx, y1 + 30, 10, WHITE, C(C_TEAL));
    lineC(cx + 6, y1 + 22, cx + 9, y1 + 13, WHITE);
    lineC(cx + 9, y1 + 13, cx + 4, y1 + 10, WHITE);
    rectF(cx - 2, y1 + 8, cx + 4, y1 + 12, WHITE);
    lineC(cx - 5, y1 + 9, cx - 2, y1 + 9, WHITE);
    lineC(cx - 5, y1 + 11, cx - 2, y1 + 11, WHITE);
}

void drawLabel(int cx, int cy, const char *s)
{
    settextstyle(BOLD_FONT, HORIZ_DIR, 2);
    int hw = textwidth((char *)s) / 2 + 12;
    int hh = 12;
    roundRectF(cx - hw - 2, cy - hh - 2, cx + hw + 2, cy + hh + 2, 6, C(mk(110, 120, 130)));
    roundRectF(cx - hw, cy - hh, cx + hw, cy + hh, 5, C(C_NAVY));
    textAt(cx, cy + 1, s, BOLD_FONT, 2, WHITE, C(C_NAVY));
}

const int LOT_W = 250, LOT_H = 125;

void drawStation(int lx, int ty, const char *label)
{
    roundRectF(lx - 5, ty - 5, lx + LOT_W + 5, ty + LOT_H + 5, 15, C(mk(214, 214, 208)));
    roundRectF(lx, ty, lx + LOT_W, ty + LOT_H, 12, C(C_LOT));
    rectF(lx + 52, ty + 26, lx + 238, ty + 58, C(C_CONCRETE));

    int bx = lx + 56, bw = 44, by1 = ty + 58, by2 = ty + 118;
    setcolor(WHITE);
    setlinestyle(SOLID_LINE, 0, THICK_WIDTH);
    for (int i = 0; i <= 4; i++) line(bx + i * bw, by1, bx + i * bw, by2);
    moveto(bx, by2);
    lineto(bx + 4 * bw, by2);
    normalLine();

    int ex = bx + 2 * bw;
    rectF(ex + 6, by1 + 10, ex + bw - 6, by2 - 8, C(mk(56, 150, 120)));
    setcolor(C(mk(120, 200, 170)));
    rectangle(ex + 6, by1 + 10, ex + bw - 6, by2 - 8);
    int bolt[12] = { ex + 25, by1 + 15, ex + 15, by1 + 32, ex + 22, by1 + 32,
                     ex + 18, by1 + 46, ex + 30, by1 + 27, ex + 23, by1 + 27 };
    polygonFill(6, bolt, WHITE, ex + 21, by1 + 24);
    floodfill(ex + 24, by1 + 33, WHITE);

    rectF(lx + 60, ty + 20, lx + 64, ty + 56, C(mk(185, 190, 195)));
    rectF(lx + 226, ty + 20, lx + 230, ty + 56, C(mk(185, 190, 195)));

    for (int i = 0; i < 4; i++) drawCharger(bx + i * bw + 14, ty + 28);

    drawParkedCar(bx + 0 * bw + bw / 2, by1 + 8, mk(30, 70, 170));
    drawParkedCar(bx + 1 * bw + bw / 2, by1 + 8, mk(236, 238, 240));
    drawParkedCar(bx + 3 * bw + bw / 2, by1 + 8, mk(32, 34, 38));

    drawSolarCanopy(lx + 52, lx + 238, ty - 6, ty + 20);

    drawStationSign(lx + 10, ty - 14, lx + 44, ty + 60);
    drawLabel(lx + 145, ty - 26, label);

    hedgeRow(lx + 6, lx + LOT_W - 6, ty + LOT_H + 13);

    block(lx - 10, ty - 44, lx + LOT_W + 10, ty + LOT_H + 20);
}


/*  Connection routes : yellow dashed paths drawn with moveto/lineto   */

void routePath(int n, int *p)
{
    setcolor(C(C_YELLOW));
    setlinestyle(USERBIT_LINE, ROUTE_DASH, THICK_WIDTH);
    moveto(p[0], p[1]);
    for (int i = 1; i < n; i++) lineto(p[2 * i], p[2 * i + 1]);
    normalLine();

    for (int i = 0; i < n - 1; i++) {
        int x1 = p[2 * i], y1 = p[2 * i + 1], x2 = p[2 * i + 2], y2 = p[2 * i + 3];
        if (x1 > x2) { int t = x1; x1 = x2; x2 = t; }
        if (y1 > y2) { int t = y1; y1 = y2; y2 = t; }
        block(x1 - 3, y1 - 3, x2 + 3, y2 + 3);
    }
}

void drawRoutes()
{
    int r1[] = { 232, 300, 350, 300, 350, 156, 868, 156 };
    routePath(4, r1);
    int r2[] = { 1124, 156, 1124, 300, 990, 300 };
    routePath(3, r2);
    int r3[] = { 469, 156, 469, 300, 520, 300 };
    routePath(3, r3);
    int r4[] = { 240, 447, 318, 447, 318, 598, 889, 598, 889, 447, 960, 447 };
    routePath(6, r4);
    int r5[] = { 462, 598, 462, 447, 560, 447 };
    routePath(3, r5);
    int r6[] = { 728, 598, 728, 447, 670, 447 };
    routePath(3, r6);
}

/*  [DIST] Distance between station centres (distance formula)         */

const int NST = 6;
int stX[NST] = { 92 + LOT_W / 2, 475 + LOT_W / 2, 868 + LOT_W / 2,
                 60 + LOT_W / 2, 470 + LOT_W / 2, 895 + LOT_W / 2 };
int stY[NST] = { 160 + LOT_H / 2, 160 + LOT_H / 2, 160 + LOT_H / 2,
                 455 + LOT_H / 2, 455 + LOT_H / 2, 455 + LOT_H / 2 };

/* d = sqrt((x2 - x1)^2 + (y2 - y1)^2), rounded to the nearest pixel */
int stationDist(int a, int b)
{
    int dx = stX[b] - stX[a], dy = stY[b] - stY[a];
    return (int)(sqrt((double)(dx * dx + dy * dy)) + 0.5);
}

void drawDistanceLabel(int a, int b, int offX)
{
    char buf[32];
    sprintf(buf, "S%d-S%d: %d px", a + 1, b + 1, stationDist(a, b));

    int mx = (stX[a] + stX[b]) / 2 + offX, my = (stY[a] + stY[b]) / 2;
    settextstyle(SANS_SERIF_FONT, HORIZ_DIR, 1);
    int w = textwidth(buf) / 2 + 6, h = 11;   /* fixed half-height (textheight is missing in this WinBGIm build) */

    roundRectF(mx - w, my - h, mx + w, my + h, 4, C(C_NAVY));
    setcolor(C(C_YELLOW));
    rectangle(mx - w, my - h, mx + w, my + h);
    textAt(mx, my, buf, SANS_SERIF_FONT, 1, COLOR(255, 255, 255), C(C_NAVY));

    block(mx - w, my - h, mx + w, my + h);   /* keep trees away */
}

void drawDistances()
{
    drawDistanceLabel(0, 1, 0);     /* S1-S2 */
    drawDistanceLabel(1, 2, 0);     /* S2-S3 */
    drawDistanceLabel(0, 3, 50);    /* S1-S4 (shifted to avoid the red car) */
    drawDistanceLabel(2, 5, 0);     /* S3-S6 */
    drawDistanceLabel(3, 4, 0);     /* S4-S5 */
    drawDistanceLabel(4, 5, 0);     /* S5-S6 */
}


/*  Buildings                                                          */

void building3D(int x, int y, int w, int h, int depth, Col wall, Col roof, int edge)
{
    int dy = depth / 2;
    int fy = y + dy;

    rectF(x + 6, fy + h + 1, x + w + depth + 4, fy + h + 6, C(mk(80, 120, 55)));

    setcolor(edge);
    normalLine();
    setfillstyle(SOLID_FILL, C(wall));
    bar3d(x, fy, x + w, fy + h, depth, 1);

    setfillstyle(SOLID_FILL, C(roof));
    floodfill(x + w / 2, fy - 2, edge);
    setfillstyle(SOLID_FILL, C(wall, 0.78f));
    floodfill(x + w + 2, fy + h / 2, edge);

    block(x - 4, y - 4, x + w + depth + 6, fy + h + 8);
}

void drawBuilding(int x, int y, int w, int h, int depth, Col wall, Col roof,
                  int rows, int cols, Col win)
{
    int edge = C(wall, 0.55f);
    building3D(x, y, w, h, depth, wall, roof, edge);
    int fy = y + depth / 2;

    setcolor(C(mk(120, 122, 125)));
    setfillstyle(SOLID_FILL, C(mk(175, 177, 180)));
    bar3d(x + depth / 2 + 4, fy - depth / 4 - 2, x + depth / 2 + 14, fy - depth / 4 + 2, 3, 1);
    if (w > 60)
        bar3d(x + w - 8, fy - depth / 4 - 2, x + w + 2, fy - depth / 4 + 2, 3, 1);

    int gx = (w - 10) / cols, gy = (h - 8) / rows;
    // [NIGHT] الشبابيك مضيئة بالليل
    int winCol = nightMode ? COLOR(255, 215, 120) : C(win);
    for (int r = 0; r < rows; r++)
        for (int c = 0; c < cols; c++) {
            int wx = x + 6 + c * gx, wy = fy + 6 + r * gy;
            rectF(wx, wy, wx + gx - 5, wy + gy - 6, winCol);
            rectF(wx, wy, wx + (gx - 5) / 2, wy + 2, nightMode ? COLOR(255, 235, 170) : C(win, 1.3f));
            setcolor(C(wall, 0.7f));
            rectangle(wx, wy, wx + gx - 5, wy + gy - 6);
        }
}

void drawGlassOffice(int x, int y, int w, int h, int depth)
{
    building3D(x, y, w, h, depth, mk(205, 205, 200), mk(140, 143, 147), C(mk(95, 98, 102)));
    int fy = y + depth / 2;

    int n = 8, cw = (w - 16) / n;
    for (int c = 0; c < n; c++) {
        int cx = x + 8 + c * cw;
        rectF(cx, fy + 6, cx + cw - 4, fy + h - 22, C(mk(60, 110, 165)));
        rectF(cx, fy + 6, cx + 4, fy + h - 22, C(mk(110, 160, 205)));
        for (int r = 1; r < 4; r++)
            lineC(cx, fy + 6 + r * (h - 28) / 4, cx + cw - 4, fy + 6 + r * (h - 28) / 4,
                  C(mk(190, 195, 200)));
    }
    int ex = x + w / 2;
    rectF(ex - 24, fy + h - 24, ex + 24, fy + h - 20, C(mk(230, 230, 228)));
    rectF(ex - 16, fy + h - 20, ex + 16, fy + h, C(mk(40, 60, 85)));
    lineC(ex, fy + h - 20, ex, fy + h, C(mk(180, 185, 190)), THICK_WIDTH);
    block(x - 4, y - 4, x + w + depth + 6, fy + h + 26);
}

void drawFountain(int cx, int cy)
{
    setbkcolor(C(mk(224, 213, 186)));
    setcolor(C(mk(224, 213, 186)));
    setfillstyle(HATCH_FILL, C(mk(206, 194, 165)));
    bar(cx - 8, cy, cx + 8, cy + 60);
    fillellipse(cx, cy, 60, 27);

    ellipseF(cx, cy, 40, 17, C(mk(190, 192, 195)));
    setcolor(C(mk(150, 152, 156)));
    ellipse(cx, cy, 0, 360, 40, 17);
    ellipseF(cx, cy, 36, 14, C(mk(90, 175, 215)));
    ellipseF(cx - 6, cy - 2, 22, 7, C(mk(140, 205, 235)));
    setcolor(C(mk(180, 225, 245)));
    ellipse(cx, cy + 1, 0, 360, 28, 10);
    ellipseF(cx, cy, 9, 4, C(mk(200, 202, 205)));
    rectF(cx - 2, cy - 14, cx + 2, cy, C(mk(200, 202, 205)));

    setcolor(C(mk(235, 245, 255)));
    ellipse(cx, cy - 3, 0, 180, 24, 13);
    ellipse(cx, cy - 3, 0, 180, 15, 13);
    ellipse(cx, cy - 3, 0, 180, 7, 13);
    circleF(cx, cy - 17, 3, C(mk(240, 248, 255)));

    setcolor(C(mk(90, 55, 30)));
    setfillstyle(SOLID_FILL, C(mk(130, 85, 45)));
    bar3d(cx - 58, cy - 33, cx - 42, cy - 30, 3, 1);
    bar3d(cx + 42, cy - 33, cx + 58, cy - 30, 3, 1);
    block(cx - 64, cy - 38, cx + 64, cy + 30);
    block(cx - 10, cy, cx + 10, cy + 60);
}

void drawPond(int x, int y)
{
    ellipseF(x + 48, y + 40, 52, 36, C(mk(95, 140, 70)));
    ellipseF(x + 48, y + 40, 48, 32, C(mk(64, 150, 165)));
    ellipseF(x + 70, y + 20, 30, 20, C(mk(64, 150, 165)));
    ellipseF(x + 40, y + 34, 26, 12, C(mk(110, 185, 195)));
    setcolor(C(mk(140, 200, 210)));
    ellipse(x + 40, y + 34, 200, 340, 30, 16);
    ellipse(x + 60, y + 48, 200, 340, 18, 8);

    int gx = x + 62, gy = y + 96;
    ellipseF(gx + 3, gy + 14, 18, 5, C(mk(80, 120, 55)));
    rectF(gx - 13, gy, gx + 13, gy + 12, C(mk(235, 230, 220)));
    int roof[6] = { gx - 18, gy + 2, gx, gy - 14, gx + 18, gy + 2 };
    polygonFill(3, roof, C(mk(95, 80, 70)));
    block(x - 6, y - 4, W, y + 115);
}

// [NIGHT] لمبة مضيئة (ما بتتغمّق)
void drawStreetLamp(int x, int y)
{
    lineC(x, y, x, y - 14, C(mk(60, 62, 66)), THICK_WIDTH);
    circleF(x, y - 15, 3, nightMode ? COLOR(255, 240, 170) : C(mk(250, 240, 190)));
    circleF(x, y + 1, 2, C(mk(60, 62, 66)));
}

void drawCafe(int x, int y)
{
    drawBuilding(x, y, 96, 48, 22, mk(225, 190, 140), mk(190, 125, 85), 1, 4, mk(70, 95, 120));
    int fy = y + 11;
    rectF(x + 40, fy + 26, x + 56, fy + 48, C(mk(90, 60, 40)));

    setbkcolor(C(mk(245, 235, 215)));
    setcolor(C(mk(160, 60, 45)));
    setfillstyle(LINE_FILL, C(mk(190, 70, 55)));
    bar(x, fy + 1, x + 96, fy + 6);

    for (int i = 0; i < 3; i++) {
        int ux = x + 18 + i * 34, uy = y + 86;
        ellipseF(ux + 4, uy + 9, 15, 4, C(mk(150, 130, 100)));
        rectF(ux - 1, uy, ux + 1, uy + 10, C(mk(90, 70, 50)));
        for (int a = 0; a < 360; a += 45) {
            int col = (a / 45) % 2 ? C(mk(245, 232, 200)) : C(mk(225, 200, 155));
            setFill(col);
            pieslice(ux, uy - 3, a, a + 45, 14);
        }
        circleF(ux, uy - 3, 2, C(mk(120, 95, 70)));
    }
    block(x - 6, y - 6, x + 130, y + 104);
}


/*  Overlays : legend, title banner, north arrow                       */

void drawLeaf(int cx, int cy, int s, int col)
{
    int pts[40];
    int n = 0;
    for (int i = 0; i <= 9; i++) {
        float t = i / 9.0f;
        float px = -s + 2 * s * t, py = -sin(t * 3.14159f) * s * 0.5f;
        pts[n++] = cx + (int)((px + py) * 0.707f);
        pts[n++] = cy + (int)((-px + py) * 0.707f);
    }
    for (int i = 9; i >= 0; i--) {
        float t = i / 9.0f;
        float px = -s + 2 * s * t, py = sin(t * 3.14159f) * s * 0.5f;
        pts[n++] = cx + (int)((px + py) * 0.707f);
        pts[n++] = cy + (int)((-px + py) * 0.707f);
    }
    polygonFill(20, pts, col, cx, cy);
}

void drawLegend()
{
    int x1 = 12, y1 = 630, x2 = 242, y2 = 774;
    roundRectF(x1 + 3, y1 + 4, x2 + 3, y2 + 4, 10, C(mk(60, 80, 45)));
    roundRectF(x1, y1, x2, y2, 10, C(mk(70, 78, 88)));
    roundRectF(x1 + 2, y1 + 2, x2 - 2, y2 - 2, 9, C(mk(246, 241, 229)));
    roundRectF(x1 + 2, y1 + 2, x2 - 2, y1 + 32, 9, C(C_NAVY));
    rectF(x1 + 2, y1 + 20, x2 - 2, y1 + 32, C(C_NAVY));
    textAt((x1 + x2) / 2, y1 + 18, "MAP LEGEND", BOLD_FONT, 1, WHITE, C(C_NAVY));

    int bg = C(mk(246, 241, 229));
    int ink = C(mk(35, 40, 48));
    int ix = x1 + 22, tx = x1 + 70;

    int y = y1 + 50;
    roundRectF(ix - 14, y - 7, ix + 30, y + 7, 3, C(C_ASPHALT));
    dashLine(ix - 10, y, ix + 27, y, WHITE, LANE_DASH, NORM_WIDTH);
    textAt(tx, y, "Main Roads", SANS_SERIF_FONT, 1, ink, bg, LEFT_TEXT, CENTER_TEXT);

    y += 27;
    dashLine(ix - 14, y, ix + 30, y, C(C_YELLOW), ROUTE_DASH, THICK_WIDTH);
    textAt(tx, y, "Connection Routes", SANS_SERIF_FONT, 1, ink, bg, LEFT_TEXT, CENTER_TEXT);

    y += 27;
    roundRectF(ix + 2, y - 11, ix + 14, y + 11, 3, C(C_TEAL));
    rectF(ix + 5, y - 7, ix + 11, y - 1, WHITE);
    rectF(ix + 7, y + 2, ix + 9, y + 7, WHITE);
    textAt(tx, y, "Charger", SANS_SERIF_FONT, 1, ink, bg, LEFT_TEXT, CENTER_TEXT);

    y += 27;
    rectF(ix + 7, y + 2, ix + 9, y + 10, C(mk(105, 72, 40)));
    circleF(ix + 8, y - 2, 8, C(mk(45, 120, 40)));
    circleF(ix + 6, y - 5, 4, C(mk(95, 165, 60)));
    textAt(tx, y, "Trees", SANS_SERIF_FONT, 1, ink, bg, LEFT_TEXT, CENTER_TEXT);
}

void drawBanner()
{
    int x1 = 285, y1 = 666, x2 = 935, y2 = 774;
    int bg = C(mk(40, 48, 58));
    roundRectF(x1 + 4, y1 + 5, x2 + 4, y2 + 5, 16, C(mk(60, 80, 45)));
    roundRectF(x1, y1, x2, y2, 16, C(mk(120, 130, 140)));
    roundRectF(x1 + 3, y1 + 3, x2 - 3, y2 - 3, 14, bg);

    int g = C(C_EVGREEN);
    drawCarIcon(345, 728, 28, g, bg);
    setcolor(g);
    setlinestyle(SOLID_LINE, 0, THICK_WIDTH);
    arc(373, 698, 270, 360, 20);
    normalLine();
    roundRectF(386, 684, 400, 698, 3, g);
    lineC(390, 684, 390, 676, g, THICK_WIDTH);
    lineC(397, 684, 397, 676, g, THICK_WIDTH);

    const char *title = "SMART EV CHARGING STATIONS";
    int size = 6;
    settextstyle(BOLD_FONT, HORIZ_DIR, size);
    while (size > 1 && textwidth((char *)title) > 505) {
        size--;
        settextstyle(BOLD_FONT, HORIZ_DIR, size);
    }
    textAt(660, 704, title, BOLD_FONT, size, WHITE, bg);
    textAt(661, 704, title, BOLD_FONT, size, WHITE, bg);

    const char *sub = "Six Public Charging Stations";
    settextstyle(SANS_SERIF_FONT, HORIZ_DIR, 2);
    int half = textwidth((char *)sub) / 2;
    lineC(660 - half - 52, 746, 660 - half - 12, 746, g, THICK_WIDTH);
    textAt(660, 746, sub, SANS_SERIF_FONT, 2, WHITE, bg);
    lineC(660 + half + 12, 746, 660 + half + 52, 746, g, THICK_WIDTH);
    drawLeaf(660 + half + 70, 744, 10, g);
    lineC(660 + half + 62, 754, 660 + half + 58, 758, g);
}

void drawNorthArrow(int cx, int cy)
{
    setcolor(BLACK);
    setlinestyle(SOLID_LINE, 0, THICK_WIDTH);
    moveto(cx, cy - 38);
    lineto(cx + 18, cy + 36);
    lineto(cx, cy + 22);
    lineto(cx, cy - 38);
    normalLine();
    setfillstyle(SOLID_FILL, WHITE);
    floodfill(cx + 6, cy + 15, BLACK);

    int left[6] = { cx, cy - 38, cx - 18, cy + 36, cx, cy + 22 };
    polygonFill(3, left, BLACK, cx - 6, cy + 15);

    textAt(cx, cy - 52, "N", BOLD_FONT, 2, BLACK, C(C_GRASS));
}


/*  Trees filling the empty grass (painted top-to-bottom for depth)   */

struct TreeP { int x, y, r; };
TreeP trees[700];
int nTrees = 0;

void plantTrees()
{
    int yellow = C(C_YELLOW), asphalt = C(C_ASPHALT);
    for (int attempt = 0; attempt < 30000 && nTrees < 700; attempt++) {
        int r = 8 + rand() % 7;
        int x = rand() % W, y = rand() % H;
        if (!isFree(x, y, r - 4)) continue;

        int p = getpixel(x, y);
        if (sameColor(p, yellow) || sameColor(p, asphalt)) continue;

        bool ok = true;
        for (int i = 0; i < nTrees; i++) {
            int dx = trees[i].x - x, dy = trees[i].y - y;
            int md = (trees[i].r + r) * 6 / 10;
            if (dx * dx + dy * dy < md * md) { ok = false; break; }
        }
        if (!ok) continue;
        trees[nTrees].x = x; trees[nTrees].y = y; trees[nTrees].r = r;
        nTrees++;
    }
    for (int i = 1; i < nTrees; i++) {
        TreeP t = trees[i];
        int j = i - 1;
        while (j >= 0 && trees[j].y > t.y) { trees[j + 1] = trees[j]; j--; }
        trees[j + 1] = t;
    }
    for (int i = 0; i < nTrees; i++) {
        if (rand() % 5 == 0) drawBush(trees[i].x, trees[i].y + 2, 6);
        else drawTree(trees[i].x, trees[i].y, trees[i].r);
    }
}

/* ------------------------------------------------------------------ */
int main(int argc, char *argv[])
{
    // النافذة بتفتح بأقصى الزاوية فوق يسار الشاشة (0, 0)
    initwindow(1200, 800, "Smart EV Charging Stations - BGI", 0, 0);
    W = getmaxx() + 1;
    H = getmaxy() + 1;

    // وضع --save بدون قائمة اختيار (نهار افتراضياً، ولليل: --save --night)
    bool autoSave = (argc > 1 && strcmp(argv[1], "--save") == 0);

    if (autoSave) {
        nightMode = (argc > 2 && strcmp(argv[2], "--night") == 0);
    } else {
        // [NIGHT] شاشة اختيار الوضع
        setbkcolor(BLACK);
        cleardevice();

        setcolor(WHITE);
        settextstyle(BOLD_FONT, HORIZ_DIR, 3);
        outtextxy(400, 250, "SMART EV CHARGING");

        settextstyle(BOLD_FONT, HORIZ_DIR, 2);
        outtextxy(440, 330, "SELECT MODE");

        outtextxy(450, 390, "1- DAY MODE");
        outtextxy(450, 440, "2- NIGHT MODE");

        int choice = getch();
        while (choice != '1' && choice != '2')
            choice = getch();

        nightMode = (choice == '2');
    }
    cleardevice();

    srand(2024);

    drawGrass();
    drawRoads();

    /* reserve overlay and traffic light areas before planting trees */
    block(8, 624, 250, H);
    block(280, 660, 942, H);
    block(1140, 640, W, H);
    block(340, 270, 362, 316);
    block(432, 270, 454, 316);
    block(746, 270, 768, 316);
    block(842, 270, 864, 316);

    /* city blocks */
    drawFountain(282, 80);
    drawBuilding(60, 10, 100, 92, 28, mk(222, 196, 160), mk(200, 186, 165), 4, 4, mk(80, 110, 140));
    drawBuilding(0, 126, 48, 104, 20, mk(215, 205, 190), mk(180, 175, 170), 4, 2, mk(70, 120, 165));
    drawGlassOffice(490, 0, 188, 94, 26);
    drawBuilding(848, 4, 62, 68, 20, mk(220, 200, 170), mk(195, 185, 172), 3, 3, mk(80, 110, 140));
    drawBuilding(988, 6, 88, 92, 24, mk(225, 205, 170), mk(200, 190, 175), 4, 4, mk(80, 110, 140));
    drawBuilding(1110, 40, 64, 72, 22, mk(215, 185, 150), mk(190, 175, 160), 3, 3, mk(80, 110, 140));
    drawPond(1128, 150);
    drawBuilding(0, 418, 32, 82, 16, mk(205, 205, 200), mk(175, 175, 172), 3, 2, mk(70, 120, 165));
    drawBuilding(1154, 428, 30, 84, 14, mk(225, 190, 140), mk(195, 175, 150), 3, 2, mk(80, 110, 140));

    /* yellow connection routes, then the six stations on top */
    drawRoutes();
    drawStation(92, 160, "S1");
    drawStation(475, 160, "S2");
    drawStation(868, 160, "S3");
    drawStation(60, 455, "S4");
    drawStation(470, 455, "S5");
    drawStation(895, 455, "S6");

    drawDistances();          /* [DIST] */

    drawCafe(985, 652);

    plantTrees();

    /* street lamps + توهّج (لازم بعد الاشجار) */
    int lampX[] = { 60, 200, 300, 470, 730, 900, 1040, 1150 };
    for (int i = 0; i < 8; i++) {
        drawStreetLamp(lampX[i], MAIN_Y1 - 2);
        drawStreetLamp(lampX[i] + 20, MAIN_Y2 + 14);
        glow(lampX[i], MAIN_Y1 - 17, 38, mk(255, 210, 120));
        glow(lampX[i] + 20, MAIN_Y2 - 1, 38, mk(255, 210, 120));
    }

    /* [TRAFFIC] اشارات المرور (بعد تحديد nightMode عشان الالوان تطلع صح) */
    TrafficLight tl1(351, 293, "GREEN");
    TrafficLight tl2(443, 293, "RED");
    TrafficLight tl3(757, 293, "RED");
    TrafficLight tl4(853, 293, "GREEN");
    tl1.draw();
    tl2.draw();
    tl3.draw();
    tl4.draw();

    /* traffic */
    drawRoadCar(175, 368, mk(200, 30, 35));
    drawRoadCar(338, 340, mk(240, 240, 242));
    drawRoadCar(805, 338, mk(205, 35, 40));
    drawRoadCar(880, 370, mk(40, 120, 210));

    drawLegend();
    drawBanner();
    drawNorthArrow(1170, 734);

    if (autoSave) {
        writeimagefile("output.bmp", 0, 0, W - 1, H - 1);
        closegraph();
        return 0;
    }

    /* [CHARGER] + [TRAFFIC] الحلقة الرئيسية: كل 0.5 ثانية بتتحدّث الشواحن والاشارات */
    int counter = 0;   // لتغيير حالة شاحن عشوائي كل 4 ثواني
    int step = 0;      // لدورة اشارات المرور

    while (!kbhit())
    {
        // [CHARGER] كل 4 ثواني بتتبدّل حالة شاحن عشوائي (متاح <-> مشغول)
        if (counter >= 8)
        {
            // شاحن المكان الفاضي (رقم 2 بكل محطة) يضل متاح
            int randomCharger;
            do { randomCharger = rand() % nLed; } while (randomCharger % 4 == 2);
            ledBusy[randomCharger] = !ledBusy[randomCharger];
            counter = 0;
        }

        // [CHARGER] تحديث كل الشواحن
        for (int i = 0; i < nLed; i++)
        {
            int lightColor;

            if (ledBusy[i])
                lightColor = nightMode ? COLOR(255, 50, 50) : C(mk(230, 30, 30));   // احمر = مشغول
            else
                lightColor = nightMode ? COLOR(60, 230, 100) : C(mk(60, 200, 90));  // اخضر = متاح

            rectF(ledX[i] - 3, ledY[i], ledX[i] + 3, ledY[i] + 1, lightColor);

            // شريط الشحن بيتقدّم بس لما الشاحن مشغول، وبيصفّر لما يصير متاح
            if (ledBusy[i]) {
                chargeProgress[i] += 2;
                if (chargeProgress[i] >= 100) chargeProgress[i] = 0;
            } else {
                chargeProgress[i] = 0;
            }

            drawChargingProgress(ledX[i], ledY[i] - 14, chargeProgress[i]);
        }

        // [TRAFFIC] دورة 16 خطوة (كل خطوة 0.5 ثانية):
        // A (tl1,tl4): اخضر 6 -> اصفر 2 -> احمر 8
        // B (tl2,tl3): احمر 8 -> اخضر 6 -> اصفر 2
        int t = step % 16;
        const char *a, *b;
        if (t < 6)       { a = "GREEN";  b = "RED"; }
        else if (t < 8)  { a = "YELLOW"; b = "RED"; }
        else if (t < 14) { a = "RED";    b = "GREEN"; }
        else             { a = "RED";    b = "YELLOW"; }

        tl1.setState(a);
        tl4.setState(a);
        tl2.setState(b);
        tl3.setState(b);

        step++;
        counter++;
        delay(500);
    }
    getch();
    closegraph();
    return 0;
}
