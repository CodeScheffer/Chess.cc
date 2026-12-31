// Terminal chess: you against the computer (C++17)
#include <algorithm>
#include <cctype>
#include <chrono>
#include <cstdlib>
#include <iostream>
#include <map>
#include <random>
#include <string>
#include <vector>
using namespace std;

// Squares 0..63: row 0 = rank 8. Uppercase = white, lowercase = black.
struct Lance { int de, para; char promo; };
struct Pos {
    string b = "rnbqkbnrpppppppp................................PPPPPPPPRNBQKBNR";
    bool brancas = true;
    int roque = 15;   // 1: O-O white, 2: O-O-O white, 4: O-O black, 8: O-O-O black
    int ep = -1;      // en passant capture square
    int relogio = 0;  // 50 move rule
};

const int CAVALO[8][2] = {{1,2},{2,1},{-1,2},{-2,1},{1,-2},{2,-1},{-1,-2},{-2,-1}};
const int RETO[4][2] = {{1,0},{-1,0},{0,1},{0,-1}};
const int DIAG[4][2] = {{1,1},{1,-1},{-1,1},{-1,-1}};

bool dentro(int r, int c) { return r >= 0 && r < 8 && c >= 0 && c < 8; }
bool daCor(char p, bool brancas) { return p != '.' && (bool)isupper(p) == brancas; }
char peca(const Pos& p, int r, int c) { return dentro(r, c) ? p.b[r*8+c] : 0; }

bool atacada(const Pos& p, int casa, bool porBrancas) {
    int r = casa / 8, c = casa % 8;
    auto eh = [&](char x, char t) { return x && x == (porBrancas ? toupper(t) : t); };
    int pr = porBrancas ? r + 1 : r - 1;
    if (eh(peca(p, pr, c-1), 'p') || eh(peca(p, pr, c+1), 'p')) return true;
    for (auto& d : CAVALO) if (eh(peca(p, r+d[0], c+d[1]), 'n')) return true;
    for (int dr = -1; dr <= 1; dr++)
        for (int dc = -1; dc <= 1; dc++)
            if ((dr || dc) && eh(peca(p, r+dr, c+dc), 'k')) return true;
    auto linha = [&](const int (&dirs)[4][2], char tipo) {
        for (auto& d : dirs)
            for (int i = 1; dentro(r+d[0]*i, c+d[1]*i); i++) {
                char x = p.b[(r+d[0]*i)*8 + c+d[1]*i];
                if (x == '.') continue;
                if (eh(x, tipo) || eh(x, 'q')) return true;
                break;
            }
        return false;
    };
    return linha(RETO, 'r') || linha(DIAG, 'b');
}

bool emXeque(const Pos& p, bool brancas) {
    return atacada(p, (int)p.b.find(brancas ? 'K' : 'k'), !brancas);
}

Pos jogar(Pos p, const Lance& m) {
    char x = p.b[m.de], t = tolower(x);
    bool captura = p.b[m.para] != '.';
    if (t == 'p' && m.para == p.ep) { p.b[m.para + (p.brancas ? 8 : -8)] = '.'; captura = true; }
    p.b[m.para] = m.promo ? (p.brancas ? toupper(m.promo) : m.promo) : x;
    p.b[m.de] = '.';
    if (t == 'k' && abs(m.para - m.de) == 2) { // castling: also move the rook
        int torre = m.para > m.de ? m.de + 3 : m.de - 4;
        p.b[(m.de + m.para) / 2] = p.b[torre];
        p.b[torre] = '.';
    }
    for (int s : {m.de, m.para}) { // lose castling rights
        if (s == 60) p.roque &= ~3;
        if (s == 63) p.roque &= ~1;
        if (s == 56) p.roque &= ~2;
        if (s == 4)  p.roque &= ~12;
        if (s == 7)  p.roque &= ~4;
        if (s == 0)  p.roque &= ~8;
    }
    p.ep = (t == 'p' && abs(m.para - m.de) == 16) ? (m.de + m.para) / 2 : -1;
    p.relogio = (t == 'p' || captura) ? 0 : p.relogio + 1;
    p.brancas = !p.brancas;
    return p;
}

vector<Lance> lancesLegais(const Pos& p) {
    vector<Lance> v, legais;
    bool w = p.brancas;
    for (int s = 0; s < 64; s++) {
        if (!daCor(p.b[s], w)) continue;
        int r = s / 8, c = s % 8;
        char t = tolower(p.b[s]);
        auto add = [&](int para) {
            if (t == 'p' && (para < 8 || para >= 56))
                for (char pr : string("qrbn")) v.push_back({s, para, pr});
            else v.push_back({s, para, 0});
        };
        auto passo = [&](int dr, int dc, bool desliza) {
            for (int i = 1; dentro(r+dr*i, c+dc*i); i++) {
                int para = (r+dr*i)*8 + c+dc*i;
                if (daCor(p.b[para], w)) break;
                add(para);
                if (!desliza || p.b[para] != '.') break;
            }
        };
        if (t == 'p') {
            int d = w ? -1 : 1;
            if (peca(p, r+d, c) == '.') {
                add(s + 8*d);
                if (r == (w ? 6 : 1) && peca(p, r+2*d, c) == '.') add(s + 16*d);
            }
            for (int dc : {-1, 1}) {
                if (!dentro(r+d, c+dc)) continue;
                int para = s + 8*d + dc;
                if (daCor(p.b[para], !w) || para == p.ep) add(para);
            }
        }
        if (t == 'n') for (auto& d : CAVALO) passo(d[0], d[1], false);
        if (t == 'r' || t == 'q') for (auto& d : RETO) passo(d[0], d[1], true);
        if (t == 'b' || t == 'q') for (auto& d : DIAG) passo(d[0], d[1], true);
        if (t == 'k') {
            for (auto& d : RETO) passo(d[0], d[1], false);
            for (auto& d : DIAG) passo(d[0], d[1], false);
            int casa = w ? 60 : 4;
            char torre = w ? 'R' : 'r';
            if (s == casa && !atacada(p, s, !w)) {
                if ((p.roque & (w ? 1 : 4)) && p.b[s+3] == torre && p.b[s+1] == '.' &&
                    p.b[s+2] == '.' && !atacada(p, s+1, !w)) add(s+2);
                if ((p.roque & (w ? 2 : 8)) && p.b[s-4] == torre && p.b[s-1] == '.' &&
                    p.b[s-2] == '.' && p.b[s-3] == '.' && !atacada(p, s-1, !w)) add(s-2);
            }
        }
    }
    for (auto& m : v)
        if (!emXeque(jogar(p, m), w)) legais.push_back(m);
    return legais;
}

// Computer player
int valor(char t) {
    switch (tolower(t)) {
        case 'p': return 100; case 'n': return 320; case 'b': return 330;
        case 'r': return 500; case 'q': return 900; default: return 0;
    }
}

int avaliar(const Pos& p) { // from the side to move
    int material = 0;
    for (char x : p.b) if (tolower(x) != 'p') material += valor(x);
    bool final_ = material <= 2600;
    int total = 0;
    for (int s = 0; s < 64; s++) {
        char x = p.b[s];
        if (x == '.') continue;
        bool w = isupper(x);
        char t = tolower(x);
        int r = s / 8, c = s % 8;
        int avanco = w ? 7 - r : r;
        int centro = 6 - (abs(2*r - 7) + abs(2*c - 7)) / 2; // -1 (corner) to 5 (center)
        int v = valor(x);
        if (t == 'p') v += avanco * (final_ ? 12 : 4) + ((c == 3 || c == 4) ? avanco * 4 : 0);
        if (t == 'n') v += centro * 10;
        if (t == 'b') v += centro * 6;
        if ((t == 'n' || t == 'b') && avanco == 0) v -= 15;
        if (t == 'r' && avanco == 6) v += 20;
        if (t == 'q') v += centro * 2;
        if (t == 'k') v += final_ ? centro * 10
                                  : -avanco * 20 + ((c == 1 || c == 2 || c == 6) ? 30 : 0);
        total += w ? v : -v;
    }
    return p.brancas ? total : -total;
}

void ordenar(const Pos& p, vector<Lance>& v) { // good captures first
    auto nota = [&](const Lance& m) {
        int n = m.promo ? valor(m.promo) : 0;
        if (p.b[m.para] != '.') n += 10 * valor(p.b[m.para]) - valor(p.b[m.de]) / 10;
        return n;
    };
    stable_sort(v.begin(), v.end(), [&](const Lance& a, const Lance& b) { return nota(a) > nota(b); });
}

chrono::steady_clock::time_point limite;
struct TempoEsgotado {};

int quiescencia(const Pos& p, int alfa, int beta) { // resolve pending exchanges
    int parado = avaliar(p);
    if (parado >= beta) return beta;
    alfa = max(alfa, parado);
    auto v = lancesLegais(p);
    ordenar(p, v);
    for (auto& m : v) {
        if (p.b[m.para] == '.' && !m.promo) continue;
        int n = -quiescencia(jogar(p, m), -beta, -alfa);
        if (n >= beta) return beta;
        alfa = max(alfa, n);
    }
    return alfa;
}

int busca(const Pos& p, int prof, int alfa, int beta, int nivel) {
    if (chrono::steady_clock::now() > limite) throw TempoEsgotado();
    auto v = lancesLegais(p);
    if (v.empty()) return emXeque(p, p.brancas) ? -100000 + nivel : 0;
    if (p.relogio >= 100) return 0;
    if (prof == 0) return quiescencia(p, alfa, beta);
    ordenar(p, v);
    for (auto& m : v) {
        int n = -busca(jogar(p, m), prof-1, -beta, -alfa, nivel+1);
        if (n >= beta) return beta;
        alfa = max(alfa, n);
    }
    return alfa;
}

Lance pensar(const Pos& p, int profMax, const map<string,int>& historico) {
    auto v = lancesLegais(p);
    static mt19937 sorteio(random_device{}());
    shuffle(v.begin(), v.end(), sorteio); // vary the games
    ordenar(p, v);
    Lance melhor = v[0];
    limite = chrono::steady_clock::now() + chrono::seconds(8);
    try {
        for (int prof = 1; prof <= profMax; prof++) {
            int alfa = -1000000;
            Lance atual = v[0];
            for (auto& m : v) {
                Pos q = jogar(p, m);
                auto it = historico.find(q.b + (q.brancas ? 'w' : 'p'));
                int n = (it != historico.end() && it->second >= 2)
                            ? 0 : -busca(q, prof-1, -1000000, -alfa, 1);
                if (n > alfa) { alfa = n; atual = m; }
            }
            melhor = atual;
            // search the best move first at the next depth
            auto it = find_if(v.begin(), v.end(), [&](const Lance& m) {
                return m.de == melhor.de && m.para == melhor.para && m.promo == melhor.promo; });
            rotate(v.begin(), it, it + 1);
        }
    } catch (TempoEsgotado&) {}
    return melhor;
}

// Interface
string nome(int s) { return string(1, 'a' + s % 8) + char('8' - s / 8); }
string texto(const Lance& m) { return nome(m.de) + nome(m.para) + (m.promo ? string(1, m.promo) : ""); }

void desenhar(const Pos& p, bool visaoBrancas) {
    const char* colunas = visaoBrancas ? "    a b c d e f g h" : "    h g f e d c b a";
    cout << "\n" << colunas << "\n  +-----------------+\n";
    for (int i = 0; i < 8; i++) {
        int r = visaoBrancas ? i : 7 - i;
        cout << 8 - r << " | ";
        for (int j = 0; j < 8; j++) cout << p.b[r*8 + (visaoBrancas ? j : 7 - j)] << ' ';
        cout << "| " << 8 - r << "\n";
    }
    cout << "  +-----------------+\n" << colunas << "\n\n";
}

bool materialInsuficiente(const Pos& p) {
    int menores = 0;
    for (char x : p.b) {
        char t = tolower(x);
        if (t == 'p' || t == 'r' || t == 'q') return false;
        if (t == 'n' || t == 'b') menores++;
    }
    return menores <= 1;
}

int main() {
    cout << "=== CHESS ===\nPlay as (w)hite or (b)lack? ";
    string e;
    if (!(cin >> e)) return 0;
    bool humanoBrancas = tolower(e[0]) != 'b';
    cout << "Level: 1 (easy), 2 (medium) or 3 (hard)? ";
    if (!(cin >> e)) return 0;
    int prof = e == "1" ? 1 : e == "3" ? 4 : 3;

    cout << "\nUppercase = white, lowercase = black.\n"
            "K king, Q queen, R rook, B bishop, N knight, P pawn.\n"
            "Moves: from square + to square (e2e4). Castling: move the king two squares (e1g1).\n"
            "Promotion: e7e8q (q, r, b or n). Commands: moves, undo, quit.\n";

    vector<Pos> partida{Pos()};
    map<string,int> historico;
    auto chave = [](const Pos& p) { return p.b + (p.brancas ? 'w' : 'p'); };
    historico[chave(partida.back())]++;

    while (true) {
        Pos p = partida.back();
        desenhar(p, humanoBrancas);
        auto legais = lancesLegais(p);
        if (legais.empty()) {
            if (!emXeque(p, p.brancas)) cout << "Draw by stalemate.\n";
            else cout << "Checkmate! " << (p.brancas == humanoBrancas ? "The computer wins." : "You win!") << "\n";
            break;
        }
        if (p.relogio >= 100) { cout << "Draw by the 50-move rule.\n"; break; }
        if (historico[chave(p)] >= 3) { cout << "Draw by repetition.\n"; break; }
        if (materialInsuficiente(p)) { cout << "Draw by insufficient material.\n"; break; }
        if (emXeque(p, p.brancas)) cout << "CHECK!\n";

        Lance escolhido{};
        if (p.brancas == humanoBrancas) {
            cout << "Your move: ";
            if (!(cin >> e)) break;
            transform(e.begin(), e.end(), e.begin(), [](unsigned char c) { return tolower(c); });
            if (e == "quit") break;
            if (e == "moves") {
                for (auto& m : legais) cout << texto(m) << ' ';
                cout << "\n";
                continue;
            }
            if (e == "undo") {
                if (partida.size() < 3) { cout << "Nothing to undo.\n"; continue; }
                for (int i = 0; i < 2; i++) { historico[chave(partida.back())]--; partida.pop_back(); }
                continue;
            }
            auto it = find_if(legais.begin(), legais.end(), [&](const Lance& m) {
                return texto(m) == e || (m.promo == 'q' && texto(m) == e + "q"); });
            if (it == legais.end()) { cout << "Invalid move. Type 'moves' to see the options.\n"; continue; }
            escolhido = *it;
        } else {
            cout << "Computer thinking..." << flush;
            escolhido = pensar(p, prof, historico);
            cout << " played " << texto(escolhido) << "\n";
        }
        partida.push_back(jogar(p, escolhido));
        historico[chave(partida.back())]++;
    }
}
