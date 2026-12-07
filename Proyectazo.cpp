#include <SFML/Graphics.hpp>
#include <algorithm>
#include <array>
#include <cmath>
#include <iostream>
#include <optional>
#include <queue>
#include <random>
#include <sstream>
#include <string>
#include <unordered_map>
#include <vector>

using namespace std;

class Tablero {
public:
    static constexpr int TAM = 3;
    static constexpr int CELDAS = TAM * TAM;
    using Estado = array<int, CELDAS>;

    Tablero() : celdas(metaPorDefecto()) {}

    explicit Tablero(const Estado& estado) {
        celdas = esEstadoValido(estado) ? estado : metaPorDefecto();
    }

    static Estado metaPorDefecto() {
        return {1, 2, 3, 4, 5, 6, 7, 8, 0};
    }

    static bool esEstadoValido(const Estado& candidato) {
        array<bool, CELDAS> vistos{};
        for (int valor : candidato) {
            if (valor < 0 || valor >= CELDAS || vistos[valor]) {
                return false;
            }
            vistos[valor] = true;
        }
        return true;
    }

    Estado obtenerEstado() const {
        return celdas;
    }

    int obtenerPosicionVacio() const {
        for (int i = 0; i < CELDAS; ++i) {
            if (celdas[i] == 0) {
                return i;
            }
        }
        return -1;
    }

    bool esMovimientoValido(int indiceCelda) const {
        if (indiceCelda < 0 || indiceCelda >= CELDAS) {
            return false;
        }
        int vacio = obtenerPosicionVacio();
        if (vacio < 0 || indiceCelda == vacio) {
            return false;
        }
        int filaFicha = indiceCelda / TAM;
        int colFicha = indiceCelda % TAM;
        int filaVacio = vacio / TAM;
        int colVacio = vacio % TAM;
        return (abs(filaFicha - filaVacio) + abs(colFicha - colVacio)) == 1;
    }

    bool moverFicha(int indiceCelda) {
        if (!esMovimientoValido(indiceCelda)) {
            return false;
        }
        int vacio = obtenerPosicionVacio();
        swap(celdas[indiceCelda], celdas[vacio]);
        return true;
    }

    vector<int> obtenerMovimientosPosibles() const {
        vector<int> movimientos;
        for (int i = 0; i < CELDAS; ++i) {
            if (esMovimientoValido(i)) {
                movimientos.push_back(i);
            }
        }
        return movimientos;
    }

    bool estaResuelto(const Estado& meta) const {
        return celdas == meta;
    }

    int calcularDistanciaManhattan(const Estado& meta) const {
        int distanciaTotal = 0;
        for (int i = 0; i < CELDAS; ++i) {
            int ficha = celdas[i];
            if (ficha == 0) {
                continue;
            }
            int indiceMeta = -1;
            for (int j = 0; j < CELDAS; ++j) {
                if (meta[j] == ficha) {
                    indiceMeta = j;
                    break;
                }
            }
            if (indiceMeta != -1) {
                int filaActual = i / TAM;
                int colActual = i % TAM;
                int filaMeta = indiceMeta / TAM;
                int colMeta = indiceMeta % TAM;
                distanciaTotal += abs(filaActual - filaMeta) + abs(colActual - colMeta);
            }
        }
        return distanciaTotal;
    }

    int contarInversiones() const {
        int inversiones = 0;
        for (int i = 0; i < CELDAS; ++i) {
            if (celdas[i] == 0) continue;
            for (int j = i + 1; j < CELDAS; ++j) {
                if (celdas[j] == 0) continue;
                if (celdas[i] > celdas[j]) {
                    ++inversiones;
                }
            }
        }
        return inversiones;
    }

    bool esResoluble(const Estado& meta) const {
        if (!esEstadoValido(meta)) return false;
        Tablero tableroMeta(meta);
        return (contarInversiones() % 2) == (tableroMeta.contarInversiones() % 2);
    }

    void generarAleatorioResoluble(const Estado& meta, int pasosAleatorios) {
        celdas = esEstadoValido(meta) ? meta : metaPorDefecto();
        if (pasosAleatorios < 1) pasosAleatorios = 1;

        static random_device rd;
        static mt19937 rng(rd());

        int ultimoVacio = -1;
        for (int paso = 0; paso < pasosAleatorios; ++paso) {
            int vacioActual = obtenerPosicionVacio();
            vector<int> candidatos = obtenerMovimientosPosibles();
            if (candidatos.empty()) break;

            vector<int> filtrados;
            for (int idx : candidatos) {
                if (idx != ultimoVacio) {
                    filtrados.push_back(idx);
                }
            }

            const vector<int>& listaElegible = filtrados.empty() ? candidatos : filtrados;
            uniform_int_distribution<size_t> dist(0, listaElegible.size() - 1);
            int elegido = listaElegible[dist(rng)];

            ultimoVacio = vacioActual;
            moverFicha(elegido);
        }
    }

    string aTexto() const {
        ostringstream oss;
        for (int fila = 0; fila < TAM; ++fila) {
            for (int col = 0; col < TAM; ++col) {
                int val = celdas[fila * TAM + col];
                oss << (val == 0 ? "[ ]" : "[" + to_string(val) + "]");
                if (col < TAM - 1) oss << ' ';
            }
            oss << '\n';
        }
        return oss.str();
    }

private:
    Estado celdas;
};

struct NodoBusqueda {
    Tablero::Estado estado;
    int costoG;
    int heuristicaH;
    int indiceMovimientoPrevio;
    vector<Tablero::Estado> camino;

    int obtenerF() const {
        return costoG + heuristicaH;
    }
};

struct ComparadorNodoAStar {
    bool operator()(const NodoBusqueda& a, const NodoBusqueda& b) const {
        if (a.obtenerF() == b.obtenerF()) {
            return a.heuristicaH > b.heuristicaH;
        }
        return a.obtenerF() > b.obtenerF();
    }
};

struct ResultadoBusqueda {
    bool resuelto = false;
    bool esResoluble = true;
    int nodosExpandidos = 0;
    vector<Tablero::Estado> pasos;
};

class SolucionadorAStar {
public:
    static ResultadoBusqueda resolver(
        const Tablero::Estado& estadoInicial,
        const Tablero::Estado& estadoMeta,
        int maxNodosExpandidos = 250000
    ) {
        ResultadoBusqueda resultado;
        Tablero tableroInicial(estadoInicial);

        if (!tableroInicial.esResoluble(estadoMeta)) {
            resultado.esResoluble = false;
            return resultado;
        }

        if (estadoInicial == estadoMeta) {
            resultado.resuelto = true;
            resultado.pasos.push_back(estadoInicial);
            return resultado;
        }

        priority_queue<NodoBusqueda, vector<NodoBusqueda>, ComparadorNodoAStar> abiertos;
        unordered_map<long long, int> mejorCostoG;

        NodoBusqueda raiz{
            estadoInicial,
            0,
            tableroInicial.calcularDistanciaManhattan(estadoMeta),
            -1,
            {estadoInicial}
        };

        abiertos.push(raiz);
        mejorCostoG[codificarEstado(estadoInicial)] = 0;

        while (!abiertos.empty() && resultado.nodosExpandidos < maxNodosExpandidos) {
            NodoBusqueda actual = abiertos.top();
            abiertos.pop();

            long long claveActual = codificarEstado(actual.estado);
            auto it = mejorCostoG.find(claveActual);
            if (it != mejorCostoG.end() && actual.costoG > it->second) {
                continue;
            }

            ++resultado.nodosExpandidos;

            if (actual.estado == estadoMeta) {
                resultado.resuelto = true;
                resultado.pasos = actual.camino;
                return resultado;
            }

            Tablero tableroActual(actual.estado);
            for (int idxFicha : tableroActual.obtenerMovimientosPosibles()) {
                Tablero siguienteTablero = tableroActual;
                siguienteTablero.moverFicha(idxFicha);
                Tablero::Estado nuevoEstado = siguienteTablero.obtenerEstado();
                long long nuevaClave = codificarEstado(nuevoEstado);
                int nuevoG = actual.costoG + 1;

                auto itSig = mejorCostoG.find(nuevaClave);
                if (itSig == mejorCostoG.end() || nuevoG < itSig->second) {
                    mejorCostoG[nuevaClave] = nuevoG;
                    NodoBusqueda sucesor{
                        nuevoEstado,
                        nuevoG,
                        siguienteTablero.calcularDistanciaManhattan(estadoMeta),
                        idxFicha,
                        actual.camino
                    };
                    sucesor.camino.push_back(nuevoEstado);
                    abiertos.push(sucesor);
                }
            }
        }

        return resultado;
    }

    static int sugerirMovimiento(
        const Tablero::Estado& estadoActual,
        const Tablero::Estado& estadoMeta,
        int profundidadMaxima = 14
    ) {
        if (estadoActual == estadoMeta) return -1;

        Tablero tableroRaiz(estadoActual);
        if (!tableroRaiz.esResoluble(estadoMeta)) return -1;

        struct NodoSug {
            Tablero::Estado estado;
            int costoG;
            int heuristicaH;
            int primerMovimiento;
            int obtenerF() const { return costoG + heuristicaH; }
        };

        struct CompSug {
            bool operator()(const NodoSug& a, const NodoSug& b) const {
                if (a.obtenerF() == b.obtenerF()) return a.heuristicaH > b.heuristicaH;
                return a.obtenerF() > b.heuristicaH;
            }
        };

        priority_queue<NodoSug, vector<NodoSug>, CompSug> abiertos;
        unordered_map<long long, int> mejorCostoG;

        NodoSug raiz{estadoActual, 0, tableroRaiz.calcularDistanciaManhattan(estadoMeta), -1};
        abiertos.push(raiz);
        mejorCostoG[codificarEstado(estadoActual)] = 0;

        NodoSug mejorAlcanzable = raiz;
        int nodosExplorados = 0;
        const int limiteNodos = 35000;

        while (!abiertos.empty() && nodosExplorados < limiteNodos) {
            NodoSug actual = abiertos.top();
            abiertos.pop();
            ++nodosExplorados;

            if (actual.estado == estadoMeta) {
                return actual.primerMovimiento;
            }

            if (actual.costoG > 0 &&
                (actual.heuristicaH < mejorAlcanzable.heuristicaH ||
                 (actual.heuristicaH == mejorAlcanzable.heuristicaH &&
                  actual.obtenerF() < mejorAlcanzable.obtenerF()))) {
                mejorAlcanzable = actual;
            }

            if (actual.costoG >= profundidadMaxima) continue;

            Tablero tActual(actual.estado);
            for (int idxFicha : tActual.obtenerMovimientosPosibles()) {
                Tablero tSig = tActual;
                tSig.moverFicha(idxFicha);
                Tablero::Estado estSig = tSig.obtenerEstado();
                long long claveSig = codificarEstado(estSig);
                int nuevoG = actual.costoG + 1;

                auto it = mejorCostoG.find(claveSig);
                if (it == mejorCostoG.end() || nuevoG < it->second) {
                    mejorCostoG[claveSig] = nuevoG;
                    int primerMov = (actual.costoG == 0) ? idxFicha : actual.primerMovimiento;
                    abiertos.push({estSig, nuevoG, tSig.calcularDistanciaManhattan(estadoMeta), primerMov});
                }
            }
        }

        return mejorAlcanzable.primerMovimiento;
    }

private:
    static long long codificarEstado(const Tablero::Estado& estado) {
        long long clave = 0;
        for (int valor : estado) {
            clave = clave * 10 + valor;
        }
        return clave;
    }
};

int main() {
    string alias;
    cout << "Ingresa tu alias para la partida: ";
    cin >> alias;

    const float OFFSET_X = 60.f;
    const float OFFSET_Y = 60.f;
    const float TAM_CELDA = 120.f;
    const float LADO_TABLERO = TAM_CELDA * 3.f;

    sf::FloatRect btnPista({60.f, 450.f}, {105.f, 42.f});
    sf::FloatRect btnResolver({180.f, 450.f}, {115.f, 42.f});
    sf::FloatRect btnMezclar({310.f, 450.f}, {110.f, 42.f});

    Tablero::Estado meta = Tablero::metaPorDefecto();
    Tablero tablero;
    tablero.generarAleatorioResoluble(meta, 15);

    int movimientos = 0;
    int fichaSugerida = -1;
    bool modoAuto = false;
    vector<Tablero::Estado> secuenciaAuto;
    size_t indiceAuto = 0;
    sf::Clock relojAuto;

    sf::Font fuente;
    bool fuenteCargada = fuente.openFromFile("C:/Windows/Fonts/arial.ttf");
    if (!fuenteCargada) {
        cout << "Aviso: no se pudo cargar arial.ttf, los textos en ventana podrian no verse.\n";
    }

    sf::RenderWindow ventana(sf::VideoMode({480u, 530u}), "8-Puzzle SFML 3 - " + alias);
    ventana.setFramerateLimit(60);

    while (ventana.isOpen()) {
        while (const optional<sf::Event> evento = ventana.pollEvent()) {
            if (evento->is<sf::Event::Closed>()) {
                ventana.close();
            }

            if (const auto* clic = evento->getIf<sf::Event::MouseButtonPressed>()) {
                if (clic->button == sf::Mouse::Button::Left) {
                    float mx = static_cast<float>(clic->position.x);
                    float my = static_cast<float>(clic->position.y);
                    sf::Vector2f puntoClic(mx, my);

                    if (btnPista.contains(puntoClic)) {
                        fichaSugerida = SolucionadorAStar::sugerirMovimiento(tablero.obtenerEstado(), meta, 14);
                        cout << "[" << alias << "] Pista A* sugiere indice: " << fichaSugerida << "\n";
                    } else if (btnResolver.contains(puntoClic)) {
                        ResultadoBusqueda res = SolucionadorAStar::resolver(tablero.obtenerEstado(), meta);
                        if (res.resuelto && res.pasos.size() > 1) {
                            secuenciaAuto = res.pasos;
                            indiceAuto = 1;
                            modoAuto = true;
                            relojAuto.restart();
                            fichaSugerida = -1;
                            cout << "[" << alias << "] Resolviendo con A* en "
                                 << (res.pasos.size() - 1) << " movimientos...\n";
                        }
                    } else if (btnMezclar.contains(puntoClic)) {
                        tablero.generarAleatorioResoluble(meta, 18);
                        movimientos = 0;
                        fichaSugerida = -1;
                        modoAuto = false;
                        cout << "[" << alias << "] Tablero mezclado.\n";
                    } else if (!modoAuto &&
                               mx >= OFFSET_X && mx < OFFSET_X + LADO_TABLERO &&
                               my >= OFFSET_Y && my < OFFSET_Y + LADO_TABLERO) {
                        int col = static_cast<int>((mx - OFFSET_X) / TAM_CELDA);
                        int fila = static_cast<int>((my - OFFSET_Y) / TAM_CELDA);
                        int indice = fila * 3 + col;

                        if (tablero.moverFicha(indice)) {
                            ++movimientos;
                            fichaSugerida = -1;
                            cout << "Movimientos: " << movimientos
                                 << " | Manhattan: " << tablero.calcularDistanciaManhattan(meta) << "\n";
                            if (tablero.estaResuelto(meta)) {
                                cout << "¡" << alias << " resolvio el puzzle en " << movimientos << " movimientos!\n";
                            }
                        }
                    }
                }
            }
        }

        if (modoAuto && relojAuto.getElapsedTime().asSeconds() >= 0.45f) {
            if (indiceAuto < secuenciaAuto.size()) {
                tablero = Tablero(secuenciaAuto[indiceAuto]);
                ++indiceAuto;
                ++movimientos;
                relojAuto.restart();
            } else {
                modoAuto = false;
                cout << "Solucion automatica completada.\n";
            }
        }

        ventana.clear(sf::Color(30, 34, 42));

        Tablero::Estado estadoActual = tablero.obtenerEstado();
        for (int i = 0; i < 9; ++i) {
            int fila = i / 3;
            int col = i % 3;
            float x = OFFSET_X + col * TAM_CELDA;
            float y = OFFSET_Y + fila * TAM_CELDA;

            sf::RectangleShape cuadro({TAM_CELDA - 6.f, TAM_CELDA - 6.f});
            cuadro.setPosition({x + 3.f, y + 3.f});

            if (estadoActual[i] == 0) {
                cuadro.setFillColor(sf::Color(45, 50, 60));
            } else if (i == fichaSugerida) {
                cuadro.setFillColor(sf::Color(235, 180, 52));
            } else {
                cuadro.setFillColor(sf::Color(70, 130, 180));
            }
            ventana.draw(cuadro);

            if (estadoActual[i] != 0 && fuenteCargada) {
                sf::Text texto(fuente, to_string(estadoActual[i]), 36);
                texto.setFillColor(sf::Color::White);
                sf::FloatRect bounds = texto.getLocalBounds();
                texto.setOrigin({bounds.position.x + bounds.size.x / 2.f,
                                   bounds.position.y + bounds.size.y / 2.f});
                texto.setPosition({x + TAM_CELDA / 2.f, y + TAM_CELDA / 2.f});
                ventana.draw(texto);
            }
        }

        auto dibujarBoton = [&](const sf::FloatRect& rect, const string& etiqueta, sf::Color color) {
            sf::RectangleShape b({rect.size.x, rect.size.y});
            b.setPosition({rect.position.x, rect.position.y});
            b.setFillColor(color);
            ventana.draw(b);

            if (fuenteCargada) {
                sf::Text t(fuente, etiqueta, 16);
                t.setFillColor(sf::Color::White);
                sf::FloatRect tb = t.getLocalBounds();
                t.setOrigin({tb.position.x + tb.size.x / 2.f,
                             tb.position.y + tb.size.y / 2.f});
                t.setPosition({rect.position.x + rect.size.x / 2.f,
                               rect.position.y + rect.size.y / 2.f});
                ventana.draw(t);
            }
        };

        dibujarBoton(btnPista, "Pista A*", sf::Color(46, 160, 67));
        dibujarBoton(btnResolver, "Resolver A*", sf::Color(137, 87, 229));
        dibujarBoton(btnMezclar, "Mezclar", sf::Color(180, 83, 9));

        if (fuenteCargada) {
            sf::Text info(fuente, "Jugador: " + alias + " | Movs: " + to_string(movimientos), 18);
            info.setFillColor(sf::Color(220, 225, 235));
            info.setPosition({60.f, 20.f});
            ventana.draw(info);
        }

        ventana.display();
    }

    return 0;
}