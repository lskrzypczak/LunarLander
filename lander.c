#include <stdio.h>
#include <stdlib.h>
#include <curses.h>
#include <unistd.h>
#include <math.h>
#include <string.h>

double gk = 1.62; // przespieszenie grawitacyjne Księżyca

double ml = 2000; // pusty lądownik
double mp = 3000; // paliwo

int zpmax = 20; // zużycie paliwa przy 100% ciągu
int dstart = 1000;
int Vmax = 1.0;   // maksymalna prędkość lądowania
int Fcmax = 8200; // ciąg maksymalny [N]

double c = 0.0; // ciąg - 0->100%
double v = 0.0; // prędkość
double dt = 0.1;     // interwał czasu
double Fl = 0;
int landed = 0, crashed = 0;

int FuelBarLength = 40;
int FuelBarPosition = 0;
int ThrustBarLength = 40;

void rectangle(int y1, int x1, int y2, int x2)
{
    mvhline(y1, x1, 0, x2 - x1);
    mvhline(y2, x1, 0, x2 - x1);
    mvvline(y1, x1, 0, y2 - y1);
    mvvline(y1, x2, 0, y2 - y1);
    mvaddch(y1, x1, ACS_ULCORNER);
    mvaddch(y2, x1, ACS_LLCORNER);
    mvaddch(y1, x2, ACS_URCORNER);
    mvaddch(y2, x2, ACS_LRCORNER);
}

int colornum(int fg, int bg)
{
    int B, bbb, ffff;

    B = 1 << 7;
    bbb = (7 & bg) << 4;
    ffff = 7 & fg;

    return (B | bbb | ffff);
}

short curs_color(int fg)
{
    switch (7 & fg)
    {       /* RGB */
    case 0: /* 000 */
        return (COLOR_BLACK);
    case 1: /* 001 */
        return (COLOR_BLUE);
    case 2: /* 010 */
        return (COLOR_GREEN);
    case 3: /* 011 */
        return (COLOR_CYAN);
    case 4: /* 100 */
        return (COLOR_RED);
    case 5: /* 101 */
        return (COLOR_MAGENTA);
    case 6: /* 110 */
        return (COLOR_YELLOW);
    default: /* 111 */
        return (COLOR_WHITE);
    }
}

void init_colorpairs(void)
{
    int fg, bg;
    int colorpair;

    for (bg = 0; bg <= 7; bg++)
    {
        for (fg = 0; fg <= 7; fg++)
        {
            colorpair = colornum(fg, bg);
            init_pair(colorpair, curs_color(fg), curs_color(bg));
        }
    }
}

int is_bold(int fg)
{
    /* zwroc bit intensywnosci */

    int i;

    i = 1 << 3;
    return (i & fg);
}

void setcolor(int fg, int bg)
{
    /* ustaw pare kolorow (colornum) i pogrubienie/jasnosc (A_BOLD) */

    attron(COLOR_PAIR(colornum(fg, bg)));
    if (is_bold(fg))
    {
        attron(A_BOLD);
    }
}

void unsetcolor(int fg, int bg)
{
    /* wylacz pare kolorow (colornum) i
       pogrubienie/jasnosc (A_BOLD) */

    attroff(COLOR_PAIR(colornum(fg, bg)));
    if (is_bold(fg))
    {
        attroff(A_BOLD);
    }
}

void HasLanded()
{
    printf("                    Eagle has landed !\n");
    printf("\n");
    printf("                                          _/\\_\n");
    printf("                                          |  |\n");
    printf("                                         _|--|_\n");
    printf("             /~\\                        // || \\\\\n");
    printf("_____/\\_____/   \\____________/~~~~~\\___//  ||  \\\\____________/\\______\n\n");
}

void HasCrashed()
{
    printf("                    HOUSTON, WE HAVE A PROBLEM !!!\n");
    printf("                   _____\n");
    printf("                  /     \\        _____\n");
    printf("                  |R.I.P|       /     \\\n");
    printf("                  |     |       |R.I.P|\n");
    printf("______/\\__________|     |_______|     |______________________/\\________\n");
}

int main(int argc, char *argv[])
{
    double d = dstart;
    double FuelMax = mp;
    int ThrustBarPosition = FuelBarPosition + FuelBarLength + 2;
    char cinp;
    double zp, Fc;
    int cols, rows;
    int i;
    int blink = 0;

    initscr();
    cbreak();
    keypad(stdscr, TRUE);
    noecho();
    timeout(dt * 1000);

    /* inicjalizuj kolory */
    if (has_colors() == FALSE)
    {
        endwin();
        printf("Your terminal does not support color\n");
        return 1;
    }

    start_color();
    init_colorpairs();
    setcolor(7 + 8, 0);

    getmaxyx(stdscr, rows, cols);
    
    if (cols < 80 || rows < 50)
    {
        endwin();
        printf("Terminal window is too small. Please resize to at least 80x50.\n");
        return 1;
    }

    char aboutTxt1[] = "Lunar Lander";
    char aboutTxt2[] = "(C)L.Skrzypczak 2026 (slk@data.pl)";
    mvprintw(0, (cols - strlen(aboutTxt2)), "%s", aboutTxt1);
    mvprintw(1, (cols - strlen(aboutTxt2)), "%s", aboutTxt2);
    refresh();

    int VelocityBarLength = rows - 10;

    mvprintw(rows - 5, 0, "Thrust: %0.2f %%, Fuel: %0.2f kg, Velocity: %0.2f m/s, Distance: "
                          "%0.2f m\n",
             c, mp, v, d);

    mvprintw(0, FuelBarPosition, "FUEL");
    rectangle(1, FuelBarPosition, 3, FuelBarPosition + FuelBarLength + 1);

    mvprintw(0, ThrustBarPosition, "THRUST");
    rectangle(1, ThrustBarPosition, 3, ThrustBarPosition + ThrustBarLength + 1);

    mvprintw(4, 0, "VELOCITY");
    rectangle(5, 0, VelocityBarLength + 3, 3);
    mvaddch(5 + VelocityBarLength / 2 - 1, 0, ACS_LTEE);
    mvhline(5 + VelocityBarLength / 2 - 1, 1, 0, 2);
    mvaddch(5 + VelocityBarLength / 2 - 1, 3, ACS_RTEE);

    mvprintw(4, cols - strlen("ACCEL"), "ACCEL");
    rectangle(5, cols - 4, VelocityBarLength + 3, cols - 1);
    mvaddch(5 + VelocityBarLength / 2 - 1, cols - 4, ACS_LTEE);
    mvhline(5 + VelocityBarLength / 2 - 1, cols - 3, 0, 2);
    mvaddch(5 + VelocityBarLength / 2 - 1, cols - 1, ACS_RTEE);

    // ramka wykresu predkosci
    rectangle(5, 10, rows - 6, cols - 10);
    int VChartRows = rows - 6 - 5 - 1;
    int VChartCols = cols - 10 - 10;

    // tablica danych wykresu predkosci
    const double VChartMax = 5;
    const double VChartMin = -2;
    int VChartElementCount = VChartCols - VChartCols / 3;
    int VChart[VChartElementCount];
    for (i = 0; i < VChartElementCount; i++)
        VChart[i] = 0;

    while (!landed && !crashed)
    {
        cinp = getch();
        switch (cinp)
        {
        case '1':
            c = 10;
            break;
        case '2':
            c = 20;
            break;
        case '3':
            c = 30;
            break;
        case '4':
            c = 40;
            break;
        case '5':
            c = 50;
            break;
        case '6':
            c = 60;
            break;
        case '7':
            c = 70;
            break;
        case '8':
            c = 80;
            break;
        case '9':
            c = 90;
            break;
        case '=':
            c = 100;
            break;
        case '+':
            c++;
            break;
        case '-':
            c--;
            break;
        case '0':
            c = 0;
            break;
        case 'q':
            endwin();
            return 0;
        }

        if (c == '*')
        {
            // oszukane ladowanie
            mp = 0;
            v = 0;
            d = 0;
            dt = 0;
        }

        if (c < 0)
            c = 0;
        if (c > 100)
            c = 100;
        zp = (c / 100) * zpmax;

        // masa paliwa
        mp = mp - zp * dt;
        if (mp <= 0)
        {
            mp = 0;
            c = 0;
        }
        // wypelnij pasek paliwa
        double fuel = mp / FuelMax * FuelBarLength;
        char fuelBar[FuelBarLength + 1];
        for (i = 0; i < FuelBarLength; i++)
        {
            if (i < (int)floor(fuel))
                fuelBar[i] = '#';
            else
                fuelBar[i] = ' ';
        }
        fuelBar[FuelBarLength] = 0;
        if (mp < 300)
            setcolor(4 + 8, 0);
        mvprintw(2, FuelBarPosition + 1, "%s", fuelBar);
        setcolor(7 + 8, 0);

        // pasek ciagu
        double thrust = c / 100 * ThrustBarLength;
        char thrustBar[ThrustBarLength + 1];
        for (i = 0; i < ThrustBarLength; i++)
        {
            if (i < (int)floor(thrust))
                thrustBar[i] = '#';
            else
                thrustBar[i] = ' ';
        }
        thrustBar[ThrustBarLength] = 0;
        mvprintw(2, ThrustBarPosition + 1, "%s", thrustBar);

        // pasek predkosci
        int VmaxBarLength = VelocityBarLength / 2;
        // wartosc bezwzgledna
        double v_limit = fabs(v);
        // ogranicz pasek do max 10 m/s
        if (v_limit > 10)
            v_limit = 10;
        int VBarLength = (int)(floor(v_limit / 10 * (VmaxBarLength - 1)));
        // kierunek paska
        int vDir = (v >= 0) ? 1 : -1;
        // dodatkowe odsuniecie paska dla ujemnych predkosci (w gore)
        int negOffset = vDir < 0 ? -2 : 0;

        for (i = 0; i < VmaxBarLength - 2; i++)
        {
            unsigned int dc = ' ';
            if (i < VBarLength - 2)
                dc = '#';
            else if (v_limit == 10)
                dc = vDir == 1 ? ACS_DARROW : ACS_UARROW;
            // kolor
            if (fabs(v) <= Vmax)
                setcolor(2 + 8, 0);
            else if (v_limit < 5)
                setcolor(14, 0);
            else
                setcolor(4 + 8, 0);
            mvaddch(5 + VelocityBarLength / 2 + (i * vDir) + negOffset, 2, dc);
        }
        setcolor(7 + 8, 0);

        // siła ciągu
        Fc = (c / 100) * Fcmax;

        // siła działająca na londownik
        Fl = (ml + mp) * gk - Fc;

        // prędkość
        v = v + Fl / (ml + mp) * dt;

        // odległość
        d = d - v * dt;

        // przyspieszenie
        double a = v / dt;

        // pasek przyspieszenia
        int AmaxBarLength = VelocityBarLength / 2;
        // wartosc bezwzgledna
        double a_limit = fabs(a);
        // ogranicz pasek do max 3 m/s2
        if (a_limit > 3)
            a_limit = 3;
        int aBarLength = (int)(floor(a_limit / 3 * (AmaxBarLength - 1)));
        // kierunek paska
        int aDir = (a >= 0) ? 1 : -1;
        // dodatkowe odsuniecie paska dla ujemnych predkosci (w gore)
        negOffset = aDir < 0 ? -2 : 0;

        for (i = 0; i < AmaxBarLength - 2; i++)
        {
            unsigned int dc = ' ';
            if (i < aBarLength - 2)
                dc = '#';
            else if (a_limit == 3)
                dc = aDir == 1 ? ACS_DARROW : ACS_UARROW;
            mvaddch(5 + VelocityBarLength / 2 + (i * aDir) + negOffset, cols - 3, dc);
        }

        mvprintw(0, FuelBarPosition, "FUEL: %0.2f kg", mp);
        mvprintw(0, ThrustBarPosition, "THRUST: %0.2f %%", c);
        mvprintw(4, 0, "VELOCITY: %0.2f m/s", v);
        char accelTxt[25];
        sprintf(accelTxt, "ACCEL: %0.2f m/s2", a);
        mvprintw(4, cols - strlen(accelTxt), "%s", accelTxt);

        // wypelnij wykres predkosci danymi
        // przesun wartosci w tablicy
        for (i = 1; i < VChartElementCount; i++)
        {
            mvaddch(6 + 15 - VChart[i], 11 + i, ' ');
            VChart[i - 1] = VChart[i];
        }
        // limit
        v_limit = v;
        if (v_limit < VChartMin)
            v_limit = VChartMin;
        if (v_limit > VChartMax)
            v_limit = VChartMax;
        // skala
        int VChartSize = vDir < 0 ? 15 : VChartRows - 15;
        double VChartLimit = vDir < 0 ? VChartMin : VChartMax;
        int VChartValue = (int)(floor((fabs(v_limit) / VChartLimit) * (VChartSize - 1) * -1));
        VChart[VChartElementCount - 1] = VChartValue;

        // narysuj poziome linie V=0 i V=1 m/s
        mvhline(6 + 15, 11, 0, VChartCols - 1); // 0
        mvprintw(6 + 15 - 1, 11 + VChartCols - strlen("V = 0 m/s") - 1, "V = 0 m/s");
        int VChartValueSafe = (int)(floor((1 / VChartMax) * (VChartRows - 15 - 1) * -1));
        mvhline(6 + 15 - VChartValueSafe, 11, 0, VChartCols - 1); // 1
        mvprintw(6 + 15 - VChartValueSafe - 1, 11 + VChartCols - strlen("V = 1 m/s") - 1, "V = 1 m/s");
        for (i = 0; i < VChartElementCount; i++)
            mvaddch(6 + 15 - VChart[i], 11 + i, '*');

        mvprintw(rows - 5, 0, "Thrust: %0.2f %%, Fuel: %0.2f kg, Velocity: %0.2f m/s, Distance: "
                              "%0.2f m\n",
                 c, mp, v, d);

        int keySpacing = cols / 13;
        char keys[13] = {'1', '2', '3', '4', '5', '6', '7', '8', '9', '0', '=', '-', '+'};
        char Tval[13][5] = {"10%", "20%", "30%", "40%", "50%", "60%", "70%", "80%", "90%", "0%", "100%", "-1", "+1"};
        rectangle(rows - 4, 0, rows - 1, cols - 1);
        for (i = 0; i < 13; i++)
        {
            mvaddch(rows - 3, keySpacing - keySpacing / 2 + (keySpacing * i), keys[i]);
            mvprintw(rows - 2, keySpacing - keySpacing / 2 + (keySpacing * i), "%s", Tval[i]);
        }

        // wyswietlaj odleglosc od 300 m
        if (d < 300) mvprintw(2, cols / 2, "300 m");
        if (d < 200) mvprintw(2, cols / 2, "200 m");
        if (d < 100) mvprintw(2, cols / 2, "100 m");
        if (d < 100) {
                mvprintw(2, cols / 2, "%d m ", (int)d);
        }

        // wyswietl ostrzezenie o niskim poziomie paliwa
        if (mp < 300 && blink)
            mvprintw(3, cols / 2, "LOW FUEL !");
        else
            mvprintw(3, cols / 2, "          ");

        if (d <= 0 && v <= Vmax)
            landed = 1;
        else if (d <= 0 && v >= Vmax)
            crashed = 1;

        if (blink) blink = 0;
        else blink = 1;

        refresh();
    }
    endwin();

    if (landed)
        HasLanded();


    if (crashed)
        HasCrashed();

    return 0;
}
