#include <vector>    
#include <string>    
#include <deque>     
#include <fstream>   
#include <cstdio>    
#include <climits>   
#include <algorithm> 
#include <array>     
#include <cstdint>   
#include <unordered_map> 
#include <chrono>    // Zeitmessung
#include <cstdlib>
using namespace std;
typedef long long ll;
const int INF = 50000; // effektiv unsere unendlich weit weg Distanz müsste geändert werden für größere aufgaben 

//für Teil 1 und Teil 2
struct Region {// stell die Region dar und speicher wichtige Daten von ihr
    int H, W; // Höhe/Zeilenzahl sowie Weite/Spaltenzahl 
    vector<string> g; // die Karte selbst 
    vector<int> robots, shelters;      // position roboter shelter geispeichert als Feldindex = r*W + c was schnelle berechnung der nachbarn erlaubt z.b index+1 rechts 
    vector<vector<int>> D;             // D[j][feld] kürzeste Weglänge vom Feld zum Shelter j 
    bool wall(int p) const { return g[p / W][p % W] == '#'; } // für jedes Feld: Steht dort ein Kristall?
};

// Rückwärts-BFS von jedem Shelter für JEDES Feld p für Teil 1 für die Kostenmatrix, Teil 2 für die Heuristik
Region setup(const vector<string>& lines) {
    Region R; R.g = lines; R.H = lines.size(); R.W = lines[0].size();// ausfühlen des Region objects R. D wird hiernach ausgefüllt 
    for (int r = 0; r < R.H; r++)
        for (int c = 0; c < R.W; c++) {
            if (lines[r][c] == '@') R.robots.push_back(r * R.W + c);
            if (lines[r][c] == 'S') R.shelters.push_back(r * R.W + c);
        }
    int m = R.shelters.size();
    R.D.assign(m, vector<int>(R.H * R.W, INF));//ein Bfs aus von sheltern anfangs alles auf INF ausfühlen von D
    for (int j = 0; j < m; j++) {
        deque<int> q; R.D[j][R.shelters[j]] = 0; q.push_back(R.shelters[j]);
        while (!q.empty()) {
            int p = q.front(); q.pop_front();
            for (int dl : {R.W, -R.W, 1, -1}) {
                int x = p + dl;
                if (!R.wall(x) && R.D[j][x] == INF) { R.D[j][x] = R.D[j][p] + 1; q.push_back(x); }
            }
        }
    } 
    return R;
}

//Teil 1: Hungarian 
ll hungarian(const vector<vector<ll>>& cost, int n, int m) {
    const ll BIG = LLONG_MAX / 4;
    vector<ll> u(n + 1), v(m + 1); vector<int> p(m + 1), way(m + 1);
    for (int i = 1; i <= n; i++) {
        p[0] = i; int j0 = 0;
        vector<ll> minv(m + 1, BIG); vector<char> used(m + 1, false);
        do {
            used[j0] = true; int i0 = p[j0], j1 = 0; ll delta = BIG;
            for (int j = 1; j <= m; j++) if (!used[j]) {
                ll cur = cost[i0][j] - u[i0] - v[j];
                if (cur < minv[j]) minv[j] = cur, way[j] = j0;
                if (minv[j] < delta) delta = minv[j], j1 = j;
            }
            for (int j = 0; j <= m; j++)
                if (used[j]) u[p[j]] += delta, v[j] -= delta; else minv[j] -= delta;
            j0 = j1;
        } while (p[j0] != 0);
        do { int j1 = way[j0]; p[j0] = p[j1]; j0 = j1; } while (j0);
    }
    ll total = 0;
    for (int j = 1; j <= m; j++) if (p[j]) total += cost[p[j]][j];
    return total;
}

ll solvePart1(const Region& R) {
    int n = R.robots.size(), m = R.shelters.size();
    vector<vector<ll>> c(n + 1, vector<ll>(m + 1, 0));// initialisirung kostenmatrix zuerst alles auf 0 mit [roboter nummer][shelter kost]
    for (int i = 0; i < n; i++)
        for (int j = 0; j < m; j++) c[i + 1][j + 1] = R.D[j][R.robots[i]];  // Kostenmatrix ausfühlen
    return hungarian(c, n, m);
}

//Teil 2: A* 
typedef array<uint16_t, 16> St;           // sortierte Roboterpositionen (max. 16 Roboter)

struct Solver {
    const Region& R; int n, m;
    Solver(const Region& r) : R(r), n(r.robots.size()), m(r.shelters.size()) {}

    
    int need; const St* cs; int matchs[16]; bool vis[16];
    //hier weisen wir jetzt roboter shelter zu für unsere heuristik
    bool tryAssign(int i) {
        for (int j = 0; j < m; j++)
            if (R.D[j][(*cs)[i]] <= need && !vis[j]) { //wir weisen nur dan zu wenn wir nicht über unser aktuel getestete distanz schwelle sind(need) und den shelter noch nicht betrachtet haben 
                vis[j] = true;
                if (matchs[j] < 0 || tryAssign(matchs[j])) { matchs[j] = i; return true; }//ist der shelter frei wird der roboter zugewisen falls nicht wird geschaut ob der besetzenden roboter ihn ein anderen shelter kann 
            }
        return false;
    }
    int heur(const St& s) {
        need = 0;//wir gehen jeder roboter und desen distancen zu jedem shelter i durch und nehmen das minimum wir nehmen dan das maximum diser minimalen distanc jedes roboter als need
        for (int i = 0; i < n; i++) {
            int b = INF;
            for (int j = 0; j < m; j++) b = min(b, R.D[j][s[i]]);
            need = max(need, b);
        }
        if (need >= INF) return INF;
        cs = &s; //setze cs für tryAssign
        for (;; need++) {
            fill(matchs, matchs + 16, -1); bool ok = true;//matchs welcher shelter welcher roboter zugeordnet wirde ok wahr der versuch erfolgreich alles wird in tryAssign verwendet 
            for (int i = 0; i < n && ok; i++) { fill(vis, vis + 16, false); ok = tryAssign(i); }//vis wurde shelter j schon ageschaut 
            if (ok) return need;
            if (need >= INF) return INF; //anti endlos schleife 
        }
    }

    // Ein Befehl d (0=runter, 1=hoch, 2=rechts, 3=links); Roboter rücken nach ("follow")
    St step(const St& s, int d) {
        int delta[4] = { R.W, -R.W, 1, -1 };//hier nutzen wir das wir einfach die richtung angeben können in di wir usn bewegen 
        int dl = delta[d];
        St cur = s; bool desc = (d == 0 || d == 2); //wir legen reinfolge der bewegung fest wir gehen davon aus das wenn zwei roboter sich nebneinander ihn die gleiche richtung gehn das sie beide ziehen können 
        for (int k = 0; k < n; k++) {//bewegt die roboter
            int idx = desc ? n - 1 - k : k;
            int q = s[idx] + dl;
            if (R.wall(q)) continue;
            bool occ = false;
            for (int i = 0; i < n; i++) if (cur[i] == q) { occ = true; break; }//chekt das kein roboter auf einem anderen steht 
            if (!occ) cur[idx] = q;
        }
        sort(cur.begin(), cur.begin() + n);//sotirt die roboter reinfolge neu
        return cur;
    }

    struct Hs {
        int n; size_t operator()(const St& s) const {
            uint64_t h = 1469598103934665603ULL;
            for (int i = 0; i < n; i++) { h ^= s[i]; h *= 1099511628211ULL; }
            return h;
        }
    };

    ll solve() {
        St st; st.fill(0xFFFF); //fühlen mit unmöglichen idexen also kein roboter hier 
        vector<int> rob = R.robots; sort(rob.begin(), rob.end());//sortirte liste der roboter position
        for (int i = 0; i < n; i++) st[i] = rob[i];//copirt die sortirte liste nach st
        int h0 = heur(st);//start heuristik berechnung 
        vector<vector<pair<St, int>>> bk(h0 + 2);          
        unordered_map<St, int, Hs> best(1 << 16, Hs{ n });
        bk[h0].push_back({ st, 0 }); best[st] = 0;//wir erstellen buckets die unsere order g+h haben das ist der kern so sparen wir zeit im vergleich zum bfs
        for (size_t F = 0; F < bk.size(); F++) {
            for (size_t k = 0; k < bk[F].size(); k++) {
                St s = bk[F][k].first; int g = bk[F][k].second;
                if (best[s] < g) continue;//möglich das der zustand mehrfach im bucket leigt ist unsere biseherige option besser skipen wir ihn 
                if ((int)F == g) return g; // wenn wir eine lösung finden ist sie optimal da h consistent und admisabel ist so wir mit dem neiderigsten bucket anfangen                 
                for (int d = 0; d < 4; d++) {
                    St ns = step(s, d);
                    auto it = best.find(ns);//alle befehle testen um nachfogler zu erzeugen 
                    if (it != best.end() && it->second <= g + 1) continue; //führt der befehl zu einem bekannte zustand verwerfen (verhindert imemr wieder ausführugn des selben zustand)
                    int h = heur(ns); if (h >= INF) continue; //chekt ob zustand hoffnugslos ist 
                    size_t ff = g + 1 + h; if (ff >= bk.size()) bk.resize(ff + 2); //schätzung für die neun gefunden zustände 
                    best[ns] = g + 1; bk[ff].push_back({ ns, g + 1 }); 
                }
            }
            vector<pair<St, int>>().swap(bk[F]);//bucket leer wir geben speicher frei (h ist addmisabel und consitent wir erhalten nie kleienr buckets )
        }
        return -1;
    }
};

ll solvePart2(const Region& R) { Solver S(R); return S.solve(); }

int main(int argc, char** argv) {
    if (argc < 2) { fprintf(stderr, "Aufruf: %s <input>\n", argv[0]); return 1; }
    ifstream f(argv[1]);
    if (!f) { fprintf(stderr, "Kann '%s' nicht öffnen\n", argv[1]); return 1; }

    vector<vector<string>> regs; vector<string> cur; string line;
    while (getline(f, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();   // Windows-Zeilenende entfernen
        if (line.empty()) { if (!cur.empty()) regs.push_back(cur), cur.clear(); }
        else cur.push_back(line);
    }
    if (!cur.empty()) regs.push_back(cur);

    ll prod1 = 1, prod2 = 1;
    for (auto& r : regs) {
        Region R = setup(r);
        prod1 *= solvePart1(R);
        prod2 *= solvePart2(R);
    }
    printf("Teil 1: %lld\nTeil 2: %lld\n", prod1, prod2);
    return 0;
}