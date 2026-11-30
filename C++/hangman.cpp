// =====================================================
//  KARATAVAS (Hangman) ar SFML biblioteku
//  Kompilesana (MSYS2 UCRT64 logaa):
//  g++ hangman.cpp -o hangman -std=c++17 -lsfml-graphics -lsfml-window -lsfml-system
//
//  Vadiba:
//    A-Z    - minet burtu
//    Enter  - jauna speele (kad speele ir beigusies)
//    Esc    - iziet
// =====================================================

#include <SFML/Graphics.hpp>
#include <iostream>
#include <fstream>
#include <string>
#include <vector> 
#include <cstdlib>
#include <ctime>
using namespace std; 

// ---------- Makro (8. lekcija) ----------
#define WIN_WIDTH 800
#define WIN_HEIGHT 600
#define MAX_ERRORS 6
#define ALPHABET 26
#define FONT_FILE "C:/Windows/Fonts/arial.ttf"
#define WORDS_FILE "words.txt"

#define COLOR_BACK sf::Color(30, 30, 46)
#define COLOR_TEXT sf::Color(240, 240, 240)
#define COLOR_GOOD sf::Color(80, 200, 120)
#define COLOR_BAD  sf::Color(230, 80, 80)
#define COLOR_GRAY sf::Color(90, 90, 110)
#define COLOR_WOOD sf::Color(160, 110, 60)

// ---------- Uzskaitijumi (8. lekcija) ----------
// Speles stavoklis
enum GameState {
    PLAYING,
    WON,
    LOST
};

// Notikuma veids (peles/tastaturas notikumi)
enum EventType {
    EV_NONE,    // vairs nav notikumu
    EV_CLOSE,   // logs aizverts
    EV_CHAR,    // nospiests burts vai cits simbols
    EV_OTHER    // kaut kas cits, ko mes ignoreejam
};

// =====================================================
//  SFML versiju atskiriba
//  SFML 2 un SFML 3 dazas komandas raksta citadi,
//  tapec salidzinam versiju (nosacita kompilacija, 8. lekcija)
// =====================================================
#if SFML_VERSION_MAJOR >= 3  //Ar AI paliidziibu
    #define SFML3
#endif

// Izveido loga izmeru
sf::VideoMode makeVideoMode(int w, int h) {
#ifdef SFML3
    return sf::VideoMode(sf::Vector2u(w, h));
#else
    return sf::VideoMode(w, h);
#endif
}

// Ieladee fontu no faila, atgriez true, ja izdevas
bool loadFont(sf::Font & font, string fileName) {  //Ar AI paliidziibu
#ifdef SFML3
    return font.openFromFile(fileName);
#else
    return font.loadFromFile(fileName);
#endif
}

// Pagriez figuru par noteiktu grādu skaitu
void setAngle(sf::Transformable & shape, float degrees) {
#ifdef SFML3
    shape.setRotation(sf::degrees(degrees));
#else
    shape.setRotation(degrees);
#endif
}

// Nolasa vienu notikumu no loga.
// Ja notikums ir simbols, to ieraksta mainigaja c (atsauce - 4. lekcija)
EventType getEvent(sf::RenderWindow & window, char & c) {
#ifdef SFML3
    auto ev = window.pollEvent();
    if (!ev) return EV_NONE;
    if (ev->is<sf::Event::Closed>()) return EV_CLOSE;
    auto t = ev->getIf<sf::Event::TextEntered>();
    if (t && t->unicode < 128) {
        c = (char)t->unicode;
        return EV_CHAR;
    }
    return EV_OTHER;
#else
    sf::Event ev;
    if (!window.pollEvent(ev)) return EV_NONE;
    if (ev.type == sf::Event::Closed) return EV_CLOSE;
    if (ev.type == sf::Event::TextEntered && ev.text.unicode < 128) {
        c = (char)ev.text.unicode;
        return EV_CHAR;
    }
    return EV_OTHER;
#endif
}

// =====================================================
//  KLASE WordList - vardu saraksts
// =====================================================
class WordList {
        vector<string> words;   // STL konteiners (7. lekcija)
    public:
        WordList();
        void loadFromFile(string fileName);
        string getRandomWord();
    private:
        string toUpper(string s);
        bool isValid(string s);
};

// Konstruktors - ieliek sakuma vardus
WordList::WordList() {  //Ar AI paliidziibu
    words.push_back("PROGRAMMING");
    words.push_back("COMPUTER");
    words.push_back("KEYBOARD");
    words.push_back("MONITOR");
    words.push_back("INTERNET");
    words.push_back("NETWORK");
    words.push_back("SECURITY");
    words.push_back("PASSWORD");
    words.push_back("DATABASE");
    words.push_back("FUNCTION");
    words.push_back("VARIABLE");
    words.push_back("POINTER");
    words.push_back("CLASS");
    words.push_back("OBJECT");
    words.push_back("LIBRARY");
    words.push_back("COMPILER");
    words.push_back("MEMORY");
    words.push_back("PROCESSOR");
    words.push_back("SOFTWARE");
    words.push_back("HARDWARE");
    words.push_back("ALGORITHM");
    words.push_back("ENCRYPTION");
    words.push_back("TRADING");
    words.push_back("MARKET");
    words.push_back("BITCOIN");
    words.push_back("UNIVERSITY");
    words.push_back("STUDENT");
    words.push_back("LECTURE");
    words.push_back("EXAMPLE");
    words.push_back("TEMPLATE");
}

// Parveido visus burtus par lieliem
string WordList::toUpper(string s) {  
    for (int i = 0; i < s.length(); i++) {
        if (s[i] >= 'a' && s[i] <= 'z') {  //Ar AI paliidziibu
            s[i] = s[i] - 'a' + 'A';
        }
    }
    return s;
}

// Parbauda, vai vards sastav tikai no burtiem A-Z un nav parak isis
bool WordList::isValid(string s) {
    if (s.length() < 3) return false;
    if (s.length() > 10) return false;
    for (int i = 0; i < s.length(); i++) {
        if (s[i] < 'A' || s[i] > 'Z') return false;
    }
    return true;
}

// Ielasa vardus no teksta faila (3. lekcija)
// Ja faila nav, paliek sakuma vardi
void WordList::loadFromFile(string fileName) {
    ifstream f;
    f.open(fileName.c_str(), ios::in);
    if (!f.is_open()) {
        clog << "Fails " << fileName << " nav atrasts, lietojam standarta vardus." << endl;
        return;
    }
    vector<string> fileWords;
    string w;
    while (f >> w) {  //Ar AI paliidziibu
        w = toUpper(w);
        if (isValid(w)) fileWords.push_back(w);
    }
    f.close();
    // ja failaa bija vismaz viens derigs vards, aizstajam sarakstu
    if (fileWords.size() > 0) {
        words = fileWords;
    }
}

// Atgriez nejaušu vardu
string WordList::getRandomWord() {
    int index = rand() % words.size();  //Ar AI paliidziibu
    return words[index];
}

// =====================================================
//  KLASE Hangman - speles loģika (bez SFML)
// =====================================================
class Hangman {
        string secret;      // slepenais vards
        bool * used;        // used[0] = vai burts A jau minets, used[1] = B ...
        int errors;         // cik kludas
        GameState state;    // PLAYING, WON vai LOST
    public:
        Hangman();
        ~Hangman();
        void newGame(string word);
        void guess(char c);
        bool isUsed(char c);
        bool isInSecret(char c);
        string getMaskedWord();
        string getWrongLetters();
        string getSecret();
        int getErrors();
        GameState getState();
    private:
        bool isWordGuessed();
};

// Konstruktors - izveido dinamisku masivu (4. lekcija)
Hangman::Hangman() {
    used = new bool[ALPHABET];
    secret = "";
    errors = 0;
    state = PLAYING;
    for (int i = 0; i < ALPHABET; i++) used[i] = false;
}

// Destruktors - atbrivo atminu (4. un 5. lekcija)
Hangman::~Hangman() {
    delete [] used;
}

// Sak jaunu speli ar doto vardu
void Hangman::newGame(string word) {
    secret = word;
    errors = 0;
    state = PLAYING;
    for (int i = 0; i < ALPHABET; i++) used[i] = false;
}

// Parbauda, vai burts jau ir minets
bool Hangman::isUsed(char c) {
    if (c < 'A' || c > 'Z') return false;
    return used[c - 'A'];
}

// Parbauda, vai burts ir slepenaja vardaa
bool Hangman::isInSecret(char c) {
    for (int i = 0; i < secret.length(); i++) {
        if (secret[i] == c) return true;
    }
    return false;
}

// Parbauda, vai visi vardaa burti jau ir atminēti
bool Hangman::isWordGuessed() {
    for (int i = 0; i < secret.length(); i++) {
        if (!isUsed(secret[i])) return false;
    }
    return true;
}

// Galvenais gajiens - speletajs min burtu
void Hangman::guess(char c) {
    if (state != PLAYING) return;       // speele jau beigusies
    if (c < 'A' || c > 'Z') return;     // nav burts
    if (isUsed(c)) return;              // jau minets, kludu nesoda

    used[c - 'A'] = true;

    if (!isInSecret(c)) {
        errors++;
    }

    if (isWordGuessed()) {
        state = WON;
    }
    else if (errors >= MAX_ERRORS) {
        state = LOST;
    }
}

// Atgriez vardu ar apakssvitram, piemeram: P _ O G _ A M
string Hangman::getMaskedWord() {
    string result = "";
    for (int i = 0; i < secret.length(); i++) {
        if (isUsed(secret[i])) result += secret[i];
        else result += '_';
        result += ' ';
    }
    return result;
}

// Atgriez nepareizos burtus, piemeram: X Q Z
string Hangman::getWrongLetters() {
    string result = "";
    for (int i = 0; i < ALPHABET; i++) {
        char c = 'A' + i;
        if (used[i] && !isInSecret(c)) {  //Ar AI paliidziibu
            result += c;
            result += ' ';
        }
    }
    return result;
}

string Hangman::getSecret() {
    return secret;
}

int Hangman::getErrors() {
    return errors;
}

GameState Hangman::getState() {
    return state;
}

// =====================================================
//  KLASE Score - uzvaru un zaudejumu skaititajs
//  Operatora parslogosana (6. lekcija)
// =====================================================
class Score {
    public:
        int wins;
        int losses;
        Score() {
            wins = 0;
            losses = 0;
        }
        // score += true  ->  uzvara,  score += false  ->  zaudejums
        void operator+=(bool won) {
            if (won) wins++;
            else losses++;
        }
};

// =====================================================
//  KLASE Drawer - viss zimeshanas kods
// =====================================================
class Drawer {
        sf::RenderWindow * window;      // raditajs uz logu (4. lekcija)
        sf::Font font;
    public:
        Drawer(sf::RenderWindow * w);  //Ar AI paliidziibu
        void drawAll(Hangman & game, Score & score, string message);
    private:
        void drawRect(float x, float y, float w, float h, sf::Color color);
        void drawLine(float x, float y, float length, float angle, float thickness, sf::Color color);
        void drawText(string str, float x, float y, int size, sf::Color color);
        void drawGallows();
        void drawMan(int errors);
        void drawTitle(Score & score);
        void drawInfo(Hangman & game);
        void drawWord(Hangman & game);
        void drawKeyboard(Hangman & game);
        void drawMessage(Hangman & game, string message);
};

// Konstruktors - ieladee fontu. Ja neizdodas, izmet izņemumu (10. lekcija)
Drawer::Drawer(sf::RenderWindow * w) {
    window = w;
    if (!loadFont(font, FONT_FILE)) {
        throw "Neizdevas ieladet fontu! Parbaudi FONT_FILE celu.";
    }
}

// ---------- Pamata zimeshanas funkcijas ----------

// Zime taisnstura
void Drawer::drawRect(float x, float y, float w, float h, sf::Color color) {
    sf::RectangleShape rect(sf::Vector2f(w, h));
    rect.setPosition(sf::Vector2f(x, y));
    rect.setFillColor(color);
    window->draw(rect);
}

// Zime biezu liniju: sak punktaa (x,y), garums length, leņkis angle (grados)
// Linija ir taisnstura, kuru pagriež
void Drawer::drawLine(float x, float y, float length, float angle, float thickness, sf::Color color) {
    sf::RectangleShape line(sf::Vector2f(length, thickness));
    line.setPosition(sf::Vector2f(x, y));
    setAngle(line, angle);
    line.setFillColor(color);
    window->draw(line);
}

// Zime tekstu
void Drawer::drawText(string str, float x, float y, int size, sf::Color color) {
#ifdef SFML3
    sf::Text text(font, str, size);
#else
    sf::Text text;
    text.setFont(font);
    text.setString(str);
    text.setCharacterSize(size);
#endif
    text.setFillColor(color);
    text.setPosition(sf::Vector2f(x, y));
    window->draw(text);
}

// ---------- Karatavu zimejums ----------

// Karatavas (vienmer redzamas)
void Drawer::drawGallows() {
    drawRect(60, 520, 250, 15, COLOR_WOOD);     // pamats
    drawRect(160, 120, 12, 400, COLOR_WOOD);    // stabs
    drawRect(160, 120, 150, 12, COLOR_WOOD);    // augseja sija
    drawRect(300, 120, 6, 50, COLOR_TEXT);      // virve
}

// Cilveciņs - jo vairak kludu, jo vairak ķermeņa daļu
void Drawer::drawMan(int errors) {
    // 1. kluda - galva
    if (errors >= 1) {
        sf::CircleShape head(28);
        head.setPosition(sf::Vector2f(275, 170));
        head.setFillColor(sf::Color::Transparent); //Ar AI paliidziibu
        head.setOutlineThickness(5);
        head.setOutlineColor(COLOR_TEXT);
        window->draw(head);
    }
    // 2. kluda - ķermenis
    if (errors >= 2) {
        drawRect(300, 230, 6, 110, COLOR_TEXT);
    }
    // 3. kluda - kreisa roka
    if (errors >= 3) {
        drawLine(303, 255, 60, 135, 6, COLOR_TEXT);
    }
    // 4. kluda - laba roka
    if (errors >= 4) {
        drawLine(303, 255, 60, 45, 6, COLOR_TEXT);
    }
    // 5. kluda - kreisa kaja
    if (errors >= 5) {
        drawLine(303, 340, 70, 125, 6, COLOR_TEXT);
    }
    // 6. kluda - laba kaja
    if (errors >= 6) {
        drawLine(303, 340, 70, 55, 6, COLOR_TEXT);
    }
}

// ---------- Teksta dalas ----------

// Nosaukums un rezultats
void Drawer::drawTitle(Score & score) {
    drawText("KARATAVAS", 360, 15, 36, COLOR_TEXT);
    string s = "Uzvaras: " + to_string(score.wins) + "   Zaudejumi: " + to_string(score.losses);
    drawText(s, 360, 65, 20, COLOR_GRAY);
}

// Kludu skaits un nepareizie burti
void Drawer::drawInfo(Hangman & game) {
    string s = "Kludas: " + to_string(game.getErrors()) + " / " + to_string(MAX_ERRORS);
    drawText(s, 360, 105, 24, COLOR_BAD);
    drawText("Nepareizie: " + game.getWrongLetters(), 360, 140, 22, COLOR_TEXT);
}

// Vards ar apakssvitram
void Drawer::drawWord(Hangman & game) {
    drawText(game.getMaskedWord(), 360, 200, 44, COLOR_TEXT);
}

// Tastatura - 26 kvadrati ar burtiem
void Drawer::drawKeyboard(Hangman & game) { //Ar AI paliidziibu
    for (int i = 0; i < ALPHABET; i++) {
        char c = 'A' + i;
        int row = i / 9;
        int col = i % 9;
        float x = 360 + col * 46;
        float y = 290 + row * 50;

        // krasu izvelamies pec tam, vai burts ir minets
        sf::Color color = COLOR_GRAY;
        if (game.isUsed(c)) {
            if (game.isInSecret(c)) color = COLOR_GOOD;
            else color = COLOR_BAD;
        }

        drawRect(x, y, 40, 40, color);
        drawText(string(1, c), x + 11, y + 4, 26, COLOR_TEXT);
    }
}

// Zinojums par uzvaru, zaudejumu vai nepareizu ievadi
void Drawer::drawMessage(Hangman & game, string message) {
    if (game.getState() == WON) {
        drawText("UZVARA! Tu atmineji vardu!", 360, 465, 28, COLOR_GOOD);
        drawText("Enter - jauna speele", 360, 510, 22, COLOR_TEXT);
    }
    else if (game.getState() == LOST) {
        drawText("ZAUDEJI! Vards bija: " + game.getSecret(), 360, 465, 28, COLOR_BAD);
        drawText("Enter - jauna speele", 360, 510, 22, COLOR_TEXT);
    }
    else if (message != "") {
        drawText(message, 360, 465, 22, COLOR_BAD);     // kludas zinojums
    }
    else {
        drawText("Spied burtu uz tastaturas", 360, 465, 22, COLOR_GRAY);
    }
}

// Uzzimee visu logu
void Drawer::drawAll(Hangman & game, Score & score, string message) {
    window->clear(COLOR_BACK);
    drawGallows();
    drawMan(game.getErrors());
    drawTitle(score);
    drawInfo(game);
    drawWord(game);
    drawKeyboard(game);
    drawMessage(game, message);
    window->display();
}

// =====================================================
//  KLASE App - savieno visu kopa
// =====================================================
class App {
        sf::RenderWindow window;
        Hangman game;
        WordList words;
        Score score;
        string message;     // zinojums par nepareizu ievadi
        Drawer drawer;      // jabut pec window, jo lieto tā adresi
    public:
        App();
        void run();
    private:
        void startNewGame();
        void handleChar(char c);
};

// Konstruktors - izveido logu un ieladee vardus
App::App() : window(makeVideoMode(WIN_WIDTH, WIN_HEIGHT), "Karatavas"), drawer(&window) {
    window.setFramerateLimit(60);
    words.loadFromFile(WORDS_FILE);
    message = "";
}

// Izvelas jaunu vardu un sak speli
void App::startNewGame() {
    game.newGame(words.getRandomWord());
    message = "";
}

// Apstrada nospiestu simbolu
void App::handleChar(char c) {
    // Esc taustins
    if (c == 27) {
        window.close();
        return;
    }

    // Enter vai atstarpe - jauna speele
    if (c == 13 || c == 10 || c == ' ') {
        if (game.getState() != PLAYING) startNewGame();  //Ar AI paliidziibu
        else message = "Spele vel turpinas, mini burtu!";
        return;
    }

    // mazos burtus parveidojam par lieliem
    if (c >= 'a' && c <= 'z') {
        c = c - 'a' + 'A';
    }

    // ja speele ir beigusies, burtus vairs nemin
    if (game.getState() != PLAYING) return;

    // logiski nepareiza ievade: nav burts
    if (c < 'A' || c > 'Z') {
        message = "Nepareiza ievade! Ievadi burtu A-Z.";
        return;
    }

    // logiski nepareiza ievade: burts jau minets
    if (game.isUsed(c)) {
        message = "Burts " + string(1, c) + " jau ir minets!";
        return;
    }

    // derīga ievade
    message = "";
    game.guess(c);

    // ja speele tikko beidzas, atjaunojam rezultatu
    if (game.getState() == WON) score += true;
    if (game.getState() == LOST) score += false;
}

// Galvenais speles cikls
void App::run() {
    startNewGame();

    while (window.isOpen()) {
        // apstradajam visus notikumus
        char c = ' ';
        EventType type = getEvent(window, c);
        while (type != EV_NONE) {
            if (type == EV_CLOSE) window.close();
            if (type == EV_CHAR) handleChar(c);
            type = getEvent(window, c);
        }

        // zimejam
        if (window.isOpen()) {
            drawer.drawAll(game, score, message);
        }
    }
}

//  =====================================================
//  main
// =====================================================
int main() {
    srand(time(0));

    // try-catch (10. lekcija)
    try {
        App app;
        app.run();
    }
    catch (const char * errorMsg) {
        cerr << errorMsg << endl;
        return 1;
    }

    return 0;
}