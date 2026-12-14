// =====================================
//METRI LCR UI CODE
//Ver 0.2.1
// =====================================

#include <Arduino.h>
#include <SPI.h>
#include <Adafruit_GFX.h>
#include <Adafruit_ILI9341.h>
#include <math.h>

// =====================================
// HARDWARE
// =====================================

#define TFT_DC D2
#define TFT_RST D9

#define BUTTON_MODE D3
#define BUTTON_NEXT D4

Adafruit_ILI9341 tft(-1, TFT_DC, TFT_RST);

// Colours
#define BLACK ILI9341_BLACK
#define WHITE ILI9341_WHITE
#define BLUE 0x001F
#define GREEN 0x07E0
#define RED 0xF800
#define GREY 0xC618
#define PURPLE 0x801F
#define ORANGE 0xFD20

// =====================================
// COMPONENT DATA
// =====================================

struct Component
{
    const char* name;
    const char* resistance;
    const char* capacitance;
    const char* inductance;
    const char* voltage;
    const char* diodeStatus;
};

Component components[] =
{
    {
        "RESISTOR",
        "875.0 OHMS",
        "--",
        "--",
        "0.68 V",
        "DETECTED"
    },

    {
        "CAPACITOR",
        "--",
        "4.70 uF",
        "--",
        "--",
        "NOT DETECTED"
    },

    {
        "INDUCTOR",
        "12.5 OHMS",
        "--",
        "10.0 mH",
        "--",
        "NOT DETECTED"
    }
};

const int TOTAL_COMPONENTS = 3;

int currentComponent = 0;

// =====================================
// GRAPH DATA
// =====================================

// 11 simulated measurement points per component.
// Values represent normalized impedance (0-100).

const float resistorGraph[] =
{
    54, 56, 55, 57, 54, 55,
    53, 56, 55, 54, 56
};

const float capacitorGraph[] =
{
    96, 83, 72, 62, 53, 44,
    37, 30, 25, 20, 16
};

const float inductorGraph[] =
{
    7, 11, 17, 25, 34, 44,
    55, 66, 77, 88, 97
};

const int GRAPH_POINTS = 11;

// =====================================
// PAGE SYSTEM
// =====================================

enum Page
{
    MEASUREMENT_PAGE,
    GRAPH_PAGE
};

Page currentPage = MEASUREMENT_PAGE;

/// =====================================
// BUTTON DEBOUNCING
// =====================================

struct Button
{
    uint8_t pin;
    bool lastState;
    bool stableState;
    unsigned long lastChange;
};

Button modeButton = {BUTTON_MODE, HIGH, HIGH, 0};
Button nextButton = {BUTTON_NEXT, HIGH, HIGH, 0};

const unsigned long DEBOUNCE_DELAY = 50;

bool buttonPressed(Button &button)
{
    bool reading = digitalRead(button.pin);

    if (reading != button.lastState)
    {
        button.lastChange = millis();
        button.lastState = reading;
    }

    if (millis() - button.lastChange >= DEBOUNCE_DELAY)
    {
        if (reading != button.stableState)
        {
            button.stableState = reading;

            if (button.stableState == LOW)
            {
                return true;
            }
        }
    }

    return false;
}

// =====================================
// STARTUP SCREEN
// =====================================

void drawLoadingScreen()
{
    tft.fillScreen(WHITE);

    tft.drawRect(5, 5, 310, 230, BLACK);

    tft.setTextColor(BLACK);
    tft.setTextSize(2);

    tft.setCursor(15, 18);
    tft.println("Metri LCR Meter");

    tft.setTextSize(1);

    tft.setCursor(15, 43);
    tft.println("MetriMeter V 0.2.1");

    tft.setTextSize(2);

    tft.setCursor(190, 205);
    tft.println("LOADING...");
}

void animateSpinner(int angle)
{
    tft.fillRect(115, 80, 90, 90, WHITE);

    tft.drawCircle(160, 125, 35, BLACK);

    float radians = angle * 0.0174533;

    int x = 160 + (int)(35 * cos(radians));
    int y = 125 + (int)(35 * sin(radians));

    tft.drawLine(160, 125, x, y, BLACK);
    tft.fillCircle(x, y, 3, BLACK);
}

// =====================================
// MEASUREMENT SCREEN
// =====================================

void drawMeasurementScreen()
{
    Component &c = components[currentComponent];

    tft.fillScreen(WHITE);

    // Border
    tft.drawRect(5, 5, 310, 230, BLACK);

    // Header
    tft.setTextSize(1);
    tft.setTextColor(BLACK);

    tft.setCursor(14, 17);
    tft.print("LCR Meter");

    tft.setCursor(112, 17);
    tft.print("MODE: MEASURE");

    tft.setCursor(240, 17);
    tft.print("BATTERY: 98%");

    tft.drawLine(15, 40, 305, 40, BLACK);

    // Component
    tft.setCursor(35, 53);
    tft.print("COMPONENT: ");
    tft.println(c.name);

    // Parameters
    tft.setCursor(35, 75);
    tft.println("PRIMARY PARAMETERS:");

    tft.setCursor(35, 99);
    tft.print("> R [RESISTANCE] = ");
    tft.println(c.resistance);

    tft.setCursor(35, 115);
    tft.print("> C [CAPACITANCE] = ");
    tft.println(c.capacitance);

    tft.setCursor(35, 131);
    tft.print("> L [INDUCTANCE] = ");
    tft.println(c.inductance);

    // Diode
    tft.setCursor(35, 160);
    tft.println("DIODE ANALYSIS:");

    tft.setCursor(35, 181);
    tft.print("> Vf = ");
    tft.println(c.voltage);

    tft.setCursor(35, 197);
    tft.print("> STATUS: ");
    tft.println(c.diodeStatus);

    // Component index
    tft.setCursor(245, 215);
    tft.print("PART ");
    tft.print(currentComponent + 1);
    tft.print("/3");
}

// =====================================
// SELECT GRAPH DATA
// =====================================

const float* getCurrentGraph()
{
    switch (currentComponent)
    {
        case 0:
            return resistorGraph;

        case 1:
            return capacitorGraph;

        case 2:
            return inductorGraph;

        default:
            return resistorGraph;
    }
}

// =====================================
// GRAPH COORDINATES
// =====================================

int graphX(int point)
{
    return 40 + point * 26;
}

int graphY(float value)
{
    return 180 - (int)(value * 1.1);
}

// =====================================
// GRAPH SCREEN
// =====================================

void drawGraphScreen()
{
    Component &c = components[currentComponent];

    const float* data = getCurrentGraph();

    tft.fillScreen(WHITE);

    // Border
    tft.drawRect(5, 5, 310, 230, BLACK);

    // Header
    tft.setTextSize(1);
    tft.setTextColor(BLACK);

    tft.setCursor(14, 17);
    tft.print("LCR Meter");

    tft.setCursor(112, 17);
    tft.print("MODE: GRAPH");

    tft.drawLine(15, 35, 305, 35, BLACK);

    // Title
    tft.setCursor(75, 43);
    tft.print("IMPEDANCE RESPONSE");

    tft.setCursor(205, 55);
    tft.print(c.name);

    // Graph boundaries
    const int left = 40;
    const int right = 300;
    const int top = 65;
    const int bottom = 180;

    // Horizontal grid
    for (int i = 0; i <= 4; i++)
    {
        int y = top + i * 28;

        tft.drawLine(left, y, right, y, GREY);
    }

    // Vertical grid
    for (int i = 0; i <= 5; i++)
    {
        int x = left + i * 52;

        tft.drawLine(x, top, x, bottom, GREY);
    }

    // Axes
    tft.drawLine(left, top, left, bottom, BLACK);
    tft.drawLine(left, bottom, right, bottom, BLACK);

    // Y axis labels
    tft.setCursor(12, 62);
    tft.print("100");

    tft.setCursor(15, 90);
    tft.print("75");

    tft.setCursor(15, 118);
    tft.print("50");

    tft.setCursor(15, 146);
    tft.print("25");

    tft.setCursor(20, 174);
    tft.print("0");

    // X axis labels
    for (int i = 0; i <= 5; i++)
    {
        tft.setCursor(37 + i * 52, 186);
        tft.print(i + 1);
    }

    // Axis titles
    tft.setCursor(7, 50);
    tft.print("|Z|");

    tft.setCursor(215, 200);
    tft.print("FREQUENCY (kHz)");

    // =================================
    // DRAW GRAPH CURVE
    // =================================

    for (int i = 0; i < GRAPH_POINTS - 1; i++)
    {
        int x1 = graphX(i);
        int y1 = graphY(data[i]);

        int x2 = graphX(i + 1);
        int y2 = graphY(data[i + 1]);

        tft.drawLine(x1, y1, x2, y2, BLUE);

        // Mark measurement points
        tft.fillCircle(x1, y1, 2, RED);
    }

    // Last measurement point
    tft.fillCircle(
        graphX(GRAPH_POINTS - 1),
        graphY(data[GRAPH_POINTS - 1]),
        2,
        RED
    );

    // Legend
    tft.fillCircle(45, 218, 3, RED);

    tft.setCursor(53, 214);
    tft.print("SAMPLE POINTS");

    tft.setCursor(185, 214);
    tft.print("SIMULATED DATA");
}

// =====================================
// REDRAW CURRENT PAGE
// =====================================

void redrawScreen()
{
    if (currentPage == MEASUREMENT_PAGE)
    {
        drawMeasurementScreen();
    }
    else
    {
        drawGraphScreen();
    }
}

// =====================================
// BUTTON ACTIONS
// =====================================

void switchMode()
{
    currentPage = (currentPage == MEASUREMENT_PAGE)
                    ? GRAPH_PAGE
                    : MEASUREMENT_PAGE;

    redrawScreen();
}

void nextComponent()
{
    currentComponent = (currentComponent + 1) % TOTAL_COMPONENTS;

    // Redraw current page with new component data
    redrawScreen();
}

void nextComponent()
{
    currentComponent++;

    if (currentComponent >= TOTAL_COMPONENTS)
    {
        currentComponent = 0;
    }

    // Update whichever screen is currently displayed
    redrawScreen();
}

// =====================================
// SETUP
// =====================================

void setup()
{
    pinMode(BUTTON_MODE, INPUT_PULLUP);
    pinMode(BUTTON_NEXT, INPUT_PULLUP);

    SPI.begin();

    delay(100);

    tft.begin(4000000);
    tft.setRotation(1);

    // Startup animation
    drawLoadingScreen();

    unsigned long startTime = millis();

    int angle = 0;

    while (millis() - startTime < 3000)
    {
        animateSpinner(angle);

        angle += 30;

        if (angle >= 360)
        {
            angle = 0;
        }

        delay(100);
    }

    currentComponent = 0;
    currentPage = MEASUREMENT_PAGE;

    drawMeasurementScreen();
}

// =====================================
// MAIN LOOP
// =====================================

void loop()
{
    // D3: Switch between measurement and graph
    if (buttonPressed(modeButton))
    {
        switchMode();
    }

    // D4: Cycle resistor, capacitor and inductor
    if (buttonPressed(nextButton))
    {
        nextComponent();
    }
}