// 8-Puzzle con SFML (A* + distancia Manhattan)
// compilar tipo: g++ puzzle.cpp -o puzzle -lsfml-graphics -lsfml-window -lsfml-system
// ojo: usa SFML 2.x y necesita una fuente (busca arial.ttf, si no la encuentra pon una al lado del exe)

#include <SFML/Graphics.hpp>
#include <iostream>
#include <fstream>
#include <vector>
#include <array>
#include <queue>
#include <unordered_map>
#include <algorithm>
#include <random>
#include <memory>
#include <string>
#include <ctime>
#include <cmath>
#include <cstdlib>
using namespace std;

// TABLERO
class Puzzle {
public:
    array<int, 9> c; // celdas, el 0 es el hueco

    Puzzle() { for (int i = 0; i < 8; i++) c[i] = i + 1; c[8] = 0; } // por defecto queda ordenado 1..8 y hueco al final

    int posHueco() const { // busca donde esta el hueco
        for (int i = 0; i < 9; i++) if (c[i] == 0) return i; //lo encontramos
        return -1; // nunca deberia pasar
    }

    bool puedeMover(int idx) const { // checa si la celda idx esta pegada al hueco
        if (idx < 0 || idx > 8 || c[idx] == 0) return false; // fuera de rango o es el hueco
        int h = posHueco(); // posicion del hueco
        int dist = abs(idx / 3 - h / 3) + abs(idx % 3 - h % 3); // distancia en filas+columnas
        return dist == 1; // adyacente = distancia 1
    }

    bool mover(int idx) { // intercambia la celda con el hueco si se puede
        if (!puedeMover(idx)) return false; // si no se puede no hace nada
        swap(c[idx], c[posHueco()]); // truque: la ficha se va al hueco
        return true;
    }

    bool operator==(const Puzzle& o) const { return c == o.c; } // comparar tableros

    int codigo() const { // convierte el tablero a un numero unico (base 9) para usarlo de llave
        int r = 0;
        for (int i = 0; i < 9; i++) r = r * 9 + c[i]; //vamos acumulando digitos
        return r;
    }

    static Puzzle desdeCodigo(int cod) { // el camino inverso: numero -> tablero
        Puzzle p;
        for (int i = 8; i >= 0; i--) { p.c[i] = cod % 9; cod /= 9; } //sacamos digito por digito
        return p;
    }

    int inversiones() const { // cuenta inversiones (sin contar el hueco) para saber si tiene solucion
        int n = 0;
        for (int i = 0; i < 9; i++)
            for (int j = i + 1; j < 9; j++)
                if (c[i] && c[j] && c[i] > c[j]) n++; // par desordenado
        return n;
    }
};

// GENERADOR ALEATORIO
class GeneradorPuzzle {
public:
    static mt19937& rng() { static mt19937 g((unsigned)time(nullptr)); return g; } // generador de numeros random (static para no usar global)

    static Puzzle metaOrdenada() { return Puzzle(); } // la meta clasica 1 2 3 / 4 5 6 / 7 8 _

    static Puzzle permutacionAleatoria() { // un tablero revuelto cualquiera (puede no tener solucion)
        Puzzle p;
        shuffle(p.c.begin(), p.c.end(), rng()); // revolvemos todo
        return p;
    }

    // genera un tablero random que SI se pueda alcanzar desde/hacia "ref" (misma paridad de inversiones) y que no sea igual
    static Puzzle alcanzable(const Puzzle& ref) {
        Puzzle p;
        do {
            p = permutacionAleatoria(); // probamos uno
        } while (p.inversiones() % 2 != ref.inversiones() % 2 || p == ref); // si no sirve, generamos otro
        return p;
    }
};

// HEURISTICAS
class Heuristica { // clase base abstracta
public:
    virtual ~Heuristica() {}
    virtual int calcular(const Puzzle& actual, const Puzzle& meta) const = 0; // cada heuristica lo hace a su modo
};

class HeuristicaManhattan : public Heuristica {
public:
    int calcular(const Puzzle& actual, const Puzzle& meta) const override {
        int posMeta[9]; // donde va cada ficha en la meta
        for (int i = 0; i < 9; i++) posMeta[meta.c[i]] = i; // guardamos posicion objetivo por ficha
        int suma = 0;
        for (int i = 0; i < 9; i++) {
            if (actual.c[i] == 0) continue; // el hueco no cuenta
            int p = posMeta[actual.c[i]]; // donde deberia estar
            suma += abs(i / 3 - p / 3) + abs(i % 3 - p % 3); // |dfila| + |dcol|
        }
        return suma;
    }
};

// ALGORITMO A*
class ResolverAEstrella {
    struct Nodo { int f, g, cod; bool operator>(const Nodo& o) const { return f > o.f; } }; // nodo de la cola de prioridad
    HeuristicaManhattan heuristica; // usamos manhattan como pide el proyecto
public:
    // regresa la lista de tableros desde inicio hasta meta (vacia si no hay solucion)
    vector<Puzzle> resolver(const Puzzle& inicio, const Puzzle& meta) const {
        vector<Puzzle> camino;
        if (inicio.inversiones() % 2 != meta.inversiones() % 2) return camino; // imposible
        if (inicio == meta) { camino.push_back(inicio); return camino; } // ya esta resuelto

        priority_queue<Nodo, vector<Nodo>, greater<Nodo>> abierta; // cola de prioridad, saca el f mas chico
        unordered_map<int, int> mejorG; // mejor costo g conocido por estado
        unordered_map<int, int> padre; // para reconstruir el camino
        int codInicio = inicio.codigo(), codMeta = meta.codigo();

        mejorG[codInicio] = 0;
        abierta.push({heuristica.calcular(inicio, meta), 0, codInicio}); // f = 0 + h
        bool encontrado = false;

        while (!abierta.empty()) {
            Nodo n = abierta.top(); abierta.pop(); // el mas prometedor
            if (n.g > mejorG[n.cod]) continue; // nodo viejo, ya hay uno mejor
            if (n.cod == codMeta) { encontrado = true; break; } // llegamos!
            Puzzle actual = Puzzle::desdeCodigo(n.cod);
            for (int i = 0; i < 9; i++) { // probamos todos los movimientos legales
                if (!actual.puedeMover(i)) continue; // solo los vecinos del hueco
                Puzzle sig = actual;
                sig.mover(i); // generamos sucesor
                int cs = sig.codigo(), ng = n.g + 1; // g del sucesor
                auto it = mejorG.find(cs);
                if (it == mejorG.end() || ng < it->second) { // si es nuevo o mejoramos el costo
                    mejorG[cs] = ng;
                    padre[cs] = n.cod;
                    abierta.push({ng + heuristica.calcular(sig, meta), ng, cs}); // f = g + h
                }
            }
        }
        if (!encontrado) return camino;

        vector<int> codigos; // reconstruimos de la meta hacia el inicio
        int cur = codMeta;
        codigos.push_back(cur);
        while (cur != codInicio) { cur = padre[cur]; codigos.push_back(cur); } //subimos por los padres
        reverse(codigos.begin(), codigos.end()); // lo volteamos para que vaya inicio->meta
        for (int cod : codigos) camino.push_back(Puzzle::desdeCodigo(cod));
        return camino;
    }
};

// PUNTAJES
struct Puntaje { string alias; int movimientos; int nivel; string fecha; }; // un registro del ranking

class GestorPuntajes {
    string archivo = "puntajes.txt"; // aqui se guardan
public:
    vector<Puntaje> cargar() const { // lee todo el archivo
        vector<Puntaje> v;
        ifstream in(archivo);
        if (!in) return v; // si no existe todavia, lista vacia
        Puntaje p;
        while (in >> p.alias >> p.movimientos >> p.nivel >> p.fecha) v.push_back(p); // alias mov nivel fecha
        return v;
    }

    void guardar(const Puntaje& p) const { // agrega un puntaje al final del archivo
        ofstream out(archivo, ios::app);
        if (!out) { cout << "No se pudo abrir el archivo de puntajes" << endl; return; } //por si falla
        out << p.alias << " " << p.movimientos << " " << p.nivel << " " << p.fecha << "\n";
    }

    vector<Puntaje> mejores(int n) const { // top n (menos movimientos = mejor)
        vector<Puntaje> v = cargar();
        stable_sort(v.begin(), v.end(), [](const Puntaje& a, const Puntaje& b) { return a.movimientos < b.movimientos; }); // ordenamos de menor a mayor
        if ((int)v.size() > n) v.resize(n); // nos quedamos con los primeros n
        return v;
    }

    static string fechaHoy() { // fecha actual tipo 27/11/2026
        time_t t = time(nullptr);
        char buf[16];
        strftime(buf, sizeof(buf), "%d/%m/%Y", localtime(&t));
        return string(buf);
    }
};

// UTILIDADES GRAFICAS
void dibujarTexto(sf::RenderWindow& w, const sf::Font& f, const string& s, float x, float y, unsigned tam, sf::Color col, bool centrado = false) {
    sf::Text t(s, f, tam); // creamos el texto
    t.setFillColor(col);
    if (centrado) { // si es centrado, (x,y) es el centro del texto
        sf::FloatRect b = t.getLocalBounds();
        t.setOrigin(b.left + b.width / 2, b.top + b.height / 2);
    }
    t.setPosition(x, y);
    w.draw(t);
}

class Boton { // boton simple con texto
public:
    sf::FloatRect area;
    string texto;
    sf::Color color;
    Boton() {}
    Boton(float x, float y, float w, float h, const string& t, sf::Color c = sf::Color(70, 100, 180)) : area(x, y, w, h), texto(t), color(c) {}

    bool contiene(sf::Vector2f p) const { return area.contains(p); } // el mouse esta encima

    void dibujar(sf::RenderWindow& w, const sf::Font& f) const {
        sf::Vector2i m = sf::Mouse::getPosition(w);
        bool hover = area.contains((float)m.x, (float)m.y); // si el mouse esta encima lo aclaramos
        sf::RectangleShape r(sf::Vector2f(area.width, area.height));
        r.setPosition(area.left, area.top);
        r.setFillColor(hover ? sf::Color(color.r + 40 > 255 ? 255 : color.r + 40, color.g + 40 > 255 ? 255 : color.g + 40, color.b + 40 > 255 ? 255 : color.b + 40) : color);
        r.setOutlineThickness(2);
        r.setOutlineColor(sf::Color::White);
        w.draw(r);
        dibujarTexto(w, f, texto, area.left + area.width / 2, area.top + area.height / 2, 22, sf::Color::White, true);
    }
};

// dibuja un tablero 3x3 en (x,y) con celdas de "tam" pixeles
void dibujarTablero(sf::RenderWindow& w, const sf::Font& f, const Puzzle& p, float x, float y, float tam, int resaltada, int seleccionada) {
    for (int i = 0; i < 9; i++) {
        float cx = x + (i % 3) * tam, cy = y + (i / 3) * tam; // posicion de la celda
        sf::RectangleShape r(sf::Vector2f(tam - 6, tam - 6));
        r.setPosition(cx, cy);
        if (p.c[i] == 0) r.setFillColor(sf::Color(20, 20, 30)); // el hueco oscuro
        else if (i == resaltada) r.setFillColor(sf::Color(230, 140, 30)); // casilla sugerida/ultima movida en naranja
        else if (i == seleccionada) r.setFillColor(sf::Color(200, 200, 60)); // seleccionada en el editor
        else r.setFillColor(sf::Color(60, 120, 200)); // ficha normal
        r.setOutlineThickness(2);
        r.setOutlineColor(sf::Color(200, 200, 200));
        w.draw(r);
        if (p.c[i] != 0) dibujarTexto(w, f, to_string(p.c[i]), cx + (tam - 6) / 2, cy + (tam - 6) / 2, (unsigned)(tam * 0.45f), sf::Color::White, true); // numero de la ficha
    }
}

// APP Y PANTALLAS
class Pantalla; // adelantamos la clase

enum Destino { NINGUNO, MENU_PRINCIPAL, MENU_MODO, MENU_NIVEL, ALIAS, PUNTAJES, EDITOR, JUEGO, SALIR }; // a donde podemos ir

struct Config { // lo que se va eligiendo en los menus
    int modo = 1;   // 1 = manual, 2 = inteligente
    int nivel = 1;  // 1 o 2
    string alias;   // nombre del jugador
    Puzzle inicio, meta; // para cuando el editor define el inicio
    bool definidos = false; // true si el editor ya dejo inicio y meta listos
};

class App {
public:
    sf::RenderWindow window;
    sf::Font font;
    Config cfg;
    Destino pedido = NINGUNO; // pantalla a la que queremos cambiar
    unique_ptr<Pantalla> pantalla; // pantalla actual
    ~App();
    void cambiarA(Destino d) { pedido = d; } // solo pedimos el cambio, se hace al inicio del ciclo
    void ejecutar();
};

class Pantalla { // clase base de todas las pantallas
protected:
    App& app;
public:
    Pantalla(App& a) : app(a) {}
    virtual ~Pantalla() {}
    virtual void manejarEvento(const sf::Event& e) = 0; // cada pantalla maneja sus eventos
    virtual void dibujar() = 0; // y se dibuja a su manera
};

// menu
class PantallaMenu : public Pantalla {
protected:
    string titulo;
    vector<Boton> botones;
public:
    PantallaMenu(App& a, const string& t, const vector<string>& opciones) : Pantalla(a), titulo(t) {
        for (size_t i = 0; i < opciones.size(); i++) botones.push_back(Boton(250, 200 + i * 80, 300, 60, opciones[i])); // un boton por opcion
    }
    virtual void alElegir(int i) = 0; // lo que pasa al elegir cada opcion

    void manejarEvento(const sf::Event& e) override {
        if (e.type == sf::Event::MouseButtonPressed && e.mouseButton.button == sf::Mouse::Left) {
            sf::Vector2f p((float)e.mouseButton.x, (float)e.mouseButton.y);
            for (size_t i = 0; i < botones.size(); i++)
                if (botones[i].contiene(p)) { alElegir((int)i); break; } // click en una opcion
        }
    }
    void dibujar() override {
        app.window.clear(sf::Color(30, 30, 46));
        dibujarTexto(app.window, app.font, titulo, 400, 100, 48, sf::Color::White, true);
        for (auto& b : botones) b.dibujar(app.window, app.font);
    }
};

class MenuPrincipal : public PantallaMenu {
public:
    MenuPrincipal(App& a) : PantallaMenu(a, "8-PUZZLE", {"Nueva partida", "Puntajes", "Salir"}) {}
    void alElegir(int i) override {
        if (i == 0) app.cambiarA(MENU_MODO); //nueva partida
        else if (i == 1) app.cambiarA(PUNTAJES);
        else app.cambiarA(SALIR);
    }
};

class MenuModo : public PantallaMenu {
public:
    MenuModo(App& a) : PantallaMenu(a, "Modo de juego", {"Jugar yo", "Modo inteligente", "Atras"}) {}
    void alElegir(int i) override {
        if (i == 2) { app.cambiarA(MENU_PRINCIPAL); return; } // regresar
        app.cfg.modo = i + 1; // 1 manual, 2 inteligente
        app.cambiarA(MENU_NIVEL);
    }
};

class MenuNivel : public PantallaMenu {
public:
    MenuNivel(App& a) : PantallaMenu(a, "Nivel", {"Nivel 1", "Nivel 2", "Atras"}) {}
    void alElegir(int i) override {
        if (i == 2) { app.cambiarA(MENU_MODO); return; } // regresar
        app.cfg.nivel = i + 1;
        app.cfg.definidos = false;
        if (app.cfg.modo == 1) app.cambiarA(ALIAS); // manual: pedimos alias
        else if (app.cfg.nivel == 2) app.cambiarA(EDITOR); // inteligente nivel 2: el usuario arma el inicio
        else app.cambiarA(JUEGO); // inteligente nivel 1: directo
    }
};

// pantalla para pedir alias
class PantallaAlias : public Pantalla {
    string alias;
    Boton bVolver, bOk;
public:
    PantallaAlias(App& a) : Pantalla(a), bVolver(150, 400, 220, 55, "Atras"), bOk(430, 400, 220, 55, "Empezar") {}
    void manejarEvento(const sf::Event& e) override {
        if (e.type == sf::Event::TextEntered) {
            if (e.text.unicode == 8) { if (!alias.empty()) alias.pop_back(); } // borrar
            else if (e.text.unicode > 32 && e.text.unicode < 127 && alias.size() < 12) alias += (char)e.text.unicode; // sin espacios y max 12
        }
        else if (e.type == sf::Event::KeyPressed && e.key.code == sf::Keyboard::Return) confirmar(); // enter
        else if (e.type == sf::Event::MouseButtonPressed && e.mouseButton.button == sf::Mouse::Left) {
            sf::Vector2f p((float)e.mouseButton.x, (float)e.mouseButton.y);
            if (bVolver.contiene(p)) app.cambiarA(MENU_NIVEL);
            else if (bOk.contiene(p)) confirmar();
        }
    }
    void confirmar() { // solo avanza si escribio algo
        if (alias.empty()) return;
        app.cfg.alias = alias;
        app.cambiarA(JUEGO);
    }
    void dibujar() override {
        app.window.clear(sf::Color(30, 30, 46));
        dibujarTexto(app.window, app.font, "Escribe tu alias", 400, 150, 40, sf::Color::White, true);
        sf::RectangleShape caja(sf::Vector2f(400, 60));
        caja.setPosition(200, 250);
        caja.setFillColor(sf::Color(50, 50, 70));
        caja.setOutlineThickness(2);
        caja.setOutlineColor(sf::Color::White);
        app.window.draw(caja);
        dibujarTexto(app.window, app.font, alias + "_", 400, 280, 30, sf::Color::White, true);
        bVolver.dibujar(app.window, app.font);
        bOk.dibujar(app.window, app.font);
    }
};

// pantalla de puntajes
class PantallaPuntajes : public Pantalla {
    vector<Puntaje> lista;
    Boton bVolver;
public:
    PantallaPuntajes(App& a) : Pantalla(a), bVolver(290, 530, 220, 50, "Volver") { lista = GestorPuntajes().mejores(10); } // leemos el txt y nos quedamos con el top 10
    void manejarEvento(const sf::Event& e) override {
        if (e.type == sf::Event::MouseButtonPressed && e.mouseButton.button == sf::Mouse::Left)
            if (bVolver.contiene(sf::Vector2f((float)e.mouseButton.x, (float)e.mouseButton.y))) app.cambiarA(MENU_PRINCIPAL);
    }
    void dibujar() override {
        app.window.clear(sf::Color(30, 30, 46));
        dibujarTexto(app.window, app.font, "TOP 10 PUNTAJES", 400, 50, 38, sf::Color::White, true);
        dibujarTexto(app.window, app.font, "#", 90, 100, 22, sf::Color::Yellow);
        dibujarTexto(app.window, app.font, "Alias", 150, 100, 22, sf::Color::Yellow);
        dibujarTexto(app.window, app.font, "Movimientos", 340, 100, 22, sf::Color::Yellow);
        dibujarTexto(app.window, app.font, "Nivel", 530, 100, 22, sf::Color::Yellow);
        dibujarTexto(app.window, app.font, "Fecha", 620, 100, 22, sf::Color::Yellow);
        if (lista.empty()) dibujarTexto(app.window, app.font, "Todavia no hay puntajes", 400, 300, 26, sf::Color::White, true); //archivo vacio
        for (size_t i = 0; i < lista.size(); i++) {
            float y = 140 + i * 38;
            dibujarTexto(app.window, app.font, to_string(i + 1), 90, y, 22, sf::Color::White);
            dibujarTexto(app.window, app.font, lista[i].alias, 150, y, 22, sf::Color::White);
            dibujarTexto(app.window, app.font, to_string(lista[i].movimientos), 340, y, 22, sf::Color::White);
            dibujarTexto(app.window, app.font, to_string(lista[i].nivel), 530, y, 22, sf::Color::White);
            dibujarTexto(app.window, app.font, lista[i].fecha, 620, y, 22, sf::Color::White);
        }
        bVolver.dibujar(app.window, app.font);
    }
};

// editor del punto de inicio
class PantallaEditor : public Pantalla {
    Puzzle tablero; // el inicio que arma el usuario
    int seleccion = -1; // primera celda elegida para intercambiar
    Boton bConfirmar, bMenu;
public:
    PantallaEditor(App& a) : Pantalla(a), bConfirmar(540, 200, 220, 60, "Confirmar", sf::Color(40, 150, 70)), bMenu(540, 290, 220, 60, "Menu") {}
    void manejarEvento(const sf::Event& e) override {
        if (e.type != sf::Event::MouseButtonPressed || e.mouseButton.button != sf::Mouse::Left) return;
        sf::Vector2f p((float)e.mouseButton.x, (float)e.mouseButton.y);
        if (bMenu.contiene(p)) { app.cambiarA(MENU_PRINCIPAL); return; }
        if (bConfirmar.contiene(p)) { // dejamos listo el inicio y generamos la meta random alcanzable
            app.cfg.inicio = tablero;
            app.cfg.meta = GeneradorPuzzle::alcanzable(tablero);
            app.cfg.definidos = true;
            app.cambiarA(JUEGO);
            return;
        }
        int col = (int)((p.x - 40) / 150), fil = (int)((p.y - 110) / 150);
        if (p.x < 40 || p.y < 110 || col < 0 || col > 2 || fil < 0 || fil > 2) return; // click fuera del tablero
        int idx = fil * 3 + col;
        if (seleccion == -1) seleccion = idx; // primer click
        else { if (seleccion != idx) swap(tablero.c[seleccion], tablero.c[idx]); seleccion = -1; } // segundo click: intercambia
    }
    void dibujar() override {
        app.window.clear(sf::Color(30, 30, 46));
        dibujarTexto(app.window, app.font, "Define como inicia el puzzle", 40, 25, 28, sf::Color::White);
        dibujarTexto(app.window, app.font, "Click en dos casillas para intercambiarlas", 40, 70, 20, sf::Color(200, 200, 200));
        dibujarTablero(app.window, app.font, tablero, 40, 110, 150, -1, seleccion);
        bConfirmar.dibujar(app.window, app.font);
        bMenu.dibujar(app.window, app.font);
    }
};
// PANTALLA
class PantallaJuego : public Pantalla {
protected:
    Puzzle inicio, actual, meta;
    bool mostrarMeta = false; // si se esta viendo la meta
    int resaltada = -1; // celda marcada en naranja
    string mensaje;
    int nivel;
    bool terminado = false;
    ResolverAEstrella solver; // el A*
    Boton bAccion, bVerMeta, bNuevaMeta, bMenu; // botones de la derecha
public:
    PantallaJuego(App& a) : Pantalla(a), nivel(a.cfg.nivel),
        bAccion(540, 110, 220, 50, ""), bVerMeta(540, 170, 220, 50, "Ver meta"), bNuevaMeta(540, 230, 220, 50, "Nueva meta", sf::Color(150, 90, 40)), bMenu(540, 290, 220, 50, "Menu", sf::Color(150, 50, 50)) {}

    virtual void alClickCelda(int idx) = 0; // click en una ficha
    virtual void alPulsarAccion() = 0; // boton propio de cada modo (sugerir / siguiente paso)
    virtual void nuevaMeta() = 0; // generar otra meta (nivel 2)
    virtual string textoInfo() const = 0; // texto de arriba (movimientos / pasos)
    virtual string textoModo() const = 0;

    void manejarEvento(const sf::Event& e) override {
        if (e.type != sf::Event::MouseButtonPressed || e.mouseButton.button != sf::Mouse::Left) return;
        sf::Vector2f p((float)e.mouseButton.x, (float)e.mouseButton.y);
        if (bMenu.contiene(p)) { app.cambiarA(MENU_PRINCIPAL); return; }
        if (bAccion.contiene(p)) { alPulsarAccion(); return; }
        if (nivel == 2 && bVerMeta.contiene(p)) { mostrarMeta = !mostrarMeta; return; } //mostrar u ocultar meta
        if (nivel == 2 && bNuevaMeta.contiene(p)) { nuevaMeta(); return; }
        if (p.x >= 40 && p.y >= 110) {
            int col = (int)((p.x - 40) / 150), fil = (int)((p.y - 110) / 150);
            if (col >= 0 && col < 3 && fil >= 0 && fil < 3) alClickCelda(fil * 3 + col);
        }
    }

    void dibujar() override {
        app.window.clear(sf::Color(30, 30, 46));
        dibujarTexto(app.window, app.font, "Nivel " + to_string(nivel) + " - " + textoModo(), 40, 20, 26, sf::Color::White);
        dibujarTexto(app.window, app.font, textoInfo(), 40, 65, 22, sf::Color::Yellow);
        dibujarTablero(app.window, app.font, actual, 40, 110, 150, resaltada, -1);
        bAccion.dibujar(app.window, app.font);
        if (nivel == 2) { bVerMeta.dibujar(app.window, app.font); bNuevaMeta.dibujar(app.window, app.font); } // solo nivel 2
        bMenu.dibujar(app.window, app.font);
        if (nivel == 2 && mostrarMeta) { // mini tablero con la meta
            dibujarTexto(app.window, app.font, "Meta:", 540, 355, 22, sf::Color::White);
            dibujarTablero(app.window, app.font, meta, 540, 390, 55, -1, -1);
        }
        dibujarTexto(app.window, app.font, mensaje, 40, 570, 22, sf::Color(120, 255, 120));
    }
};

class PantallaJuegoManual : public PantallaJuego {
    int movimientos = 0; // contador, las sugerencias suman 3
public:
    PantallaJuegoManual(App& a) : PantallaJuego(a) {
        if (nivel == 1) { meta = GeneradorPuzzle::metaOrdenada(); inicio = GeneradorPuzzle::alcanzable(meta); } // nivel 1: meta ordenada
        else { inicio = GeneradorPuzzle::permutacionAleatoria(); meta = GeneradorPuzzle::alcanzable(inicio); } // nivel 2: meta random pero alcanzable
        actual = inicio;
        bAccion.texto = "Sugerir (+3)";
    }
    string textoModo() const override { return "Manual (" + app.cfg.alias + ")"; }
    string textoInfo() const override { return "Movimientos: " + to_string(movimientos); }

    void alClickCelda(int idx) override {
        if (terminado) return; // ya gano, no se mueve mas
        if (actual.mover(idx)) { // solo se mueve si esta junto al hueco
            movimientos++;
            resaltada = -1; // se quita la sugerencia
            mensaje = "";
            if (actual == meta) { // gano!
                terminado = true;
                GestorPuntajes().guardar({app.cfg.alias, movimientos, nivel, GestorPuntajes::fechaHoy()}); // guardamos en el txt
                mensaje = "Ganaste! Movimientos: " + to_string(movimientos);
            }
        }
    }
    void alPulsarAccion() override { // sugerencia con A*
        if (terminado) return;
        vector<Puzzle> camino = solver.resolver(actual, meta);
        if (camino.size() >= 2) {
            resaltada = camino[1].posHueco(); // la ficha a mover es la que esta donde el hueco va a llegar
            movimientos += 3; // penalizacion
            mensaje = "Sugerencia: mueve la casilla naranja (+3)";
        }
    }
    void nuevaMeta() override { // otra meta random alcanzable desde donde estamos
        if (terminado) return;
        meta = GeneradorPuzzle::alcanzable(actual);
        resaltada = -1;
        mensaje = "Nueva meta generada";
    }
};

class PantallaJuegoInteligente : public PantallaJuego {
    vector<Puzzle> camino; // solucion completa
    int paso = 0; // en que paso vamos
public:
    PantallaJuegoInteligente(App& a) : PantallaJuego(a) {
        if (app.cfg.definidos) { inicio = app.cfg.inicio; meta = app.cfg.meta; app.cfg.definidos = false; } // vienen del editor
        else { meta = GeneradorPuzzle::metaOrdenada(); inicio = GeneradorPuzzle::alcanzable(meta); } // nivel 1
        bAccion.texto = "Siguiente paso";
        reiniciar();
    }
    string textoModo() const override { return "Inteligente"; }
    string textoInfo() const override { return "Paso " + to_string(paso) + " de " + to_string(camino.empty() ? 0 : camino.size() - 1); }

    void reiniciar() { // calcula la solucion desde el inicio
        actual = inicio;
        camino = solver.resolver(inicio, meta);
        paso = 0; resaltada = -1; terminado = false;
        mensaje = "Dale a Siguiente paso";
    }
    void alClickCelda(int) override {} // aqui el usuario no mueve fichas
    void alPulsarAccion() override {
        if (camino.empty() || paso + 1 >= (int)camino.size()) return; // ya termino
        resaltada = camino[paso].posHueco(); // la ficha movida queda donde estaba el hueco
        paso++;
        actual = camino[paso];
        if (paso + 1 >= (int)camino.size()) { terminado = true; mensaje = "Resuelto en " + to_string(paso) + " pasos!"; }
        else mensaje = "";
    }
    void nuevaMeta() override { // otra meta y volvemos a calcular todo
        meta = GeneradorPuzzle::alcanzable(inicio);
        reiniciar();
        mensaje = "Nueva meta generada";
    }
};

App::~App() {} // se define aqui para que Pantalla ya sea completa
void App::ejecutar() {
    window.create(sf::VideoMode(800, 600), "8-Puzzle", sf::Style::Titlebar | sf::Style::Close);
    window.setFramerateLimit(60);
    const char* rutas[] = {"arial.ttf", "C:/Windows/Fonts/arial.ttf", "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf", "/Library/Fonts/Arial.ttf"}; // donde buscamos la fuente
    bool ok = false;
    for (const char* r : rutas) if (font.loadFromFile(r)) { ok = true; break; } //la primera que cargue
    if (!ok) { cout << "No encontre ninguna fuente, pon arial.ttf junto al ejecutable" << endl; return; }

    pedido = MENU_PRINCIPAL;
    while (window.isOpen()) {
        if (pedido != NINGUNO) { // toca cambiar de pantalla
            Destino d = pedido;
            pedido = NINGUNO;
            switch (d) {
                case MENU_PRINCIPAL: pantalla.reset(new MenuPrincipal(*this)); break;
                case MENU_MODO: pantalla.reset(new MenuModo(*this)); break;
                case MENU_NIVEL: pantalla.reset(new MenuNivel(*this)); break;
                case ALIAS: pantalla.reset(new PantallaAlias(*this)); break;
                case PUNTAJES: pantalla.reset(new PantallaPuntajes(*this)); break;
                case EDITOR: pantalla.reset(new PantallaEditor(*this)); break;
                case JUEGO:
                    if (cfg.modo == 1) pantalla.reset(new PantallaJuegoManual(*this));
                    else pantalla.reset(new PantallaJuegoInteligente(*this));
                    break;
                case SALIR: window.close(); break;
                default: break;
            }
        }
        sf::Event e;
        while (window.pollEvent(e)) {
            if (e.type == sf::Event::Closed) window.close(); // cerrar ventana
            else if (pantalla && pedido == NINGUNO) pantalla->manejarEvento(e); // la pantalla actual se encarga
        }
        if (!window.isOpen()) break;
        if (pantalla) pantalla->dibujar();
        window.display();
    }
}

int main() {
    App app; // todo el programa vive en App
    app.ejecutar();
    return 0;
}