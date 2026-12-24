#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <queue>
#include <map>
#include <unordered_map>
#include <cmath>
#include <algorithm>

using namespace std;
using ld = long double;
using ll = long long;

const ld EPS = 1e-9L;
 /* We want to solve the file as a system of linear equations because
  our original approach does not allow us to determine X.
  The system of equations is solved using Gauss-Jordan elimination
To reduce the amount of computation, we use the original tree idea 
for exampel B = A + 17, D = B + 5, 2·Z − B − D = 0 Without Union-Find, we have 4 unknowns. With Union-Find, we can connect them all to A and obtain.
B = A + 17
D = A + 22, 
2·Z − (A + 17) − (A + 22) = 0
2·Z − A − A − 39 = 0
2·Z − 2·A = 39
Additionally, we use propagation, meaning that if we have
determined an unknown, we substitute its value everywhere.
 Together, these techniques result in a very efficient algorithm.
*/


vector<int> parent_;
vector<ll> offx, offy; // Stores the distance to the parent      

int getId(unordered_map<string, int>& ids, const string& n) {// Converts the name into a number, which is useful later for array indexing.The names are assigned consecutive numbers in the order they are encountered: 0, 1, 2, and so on
    auto [it, ins] = ids.try_emplace(n, (int)ids.size());
    if (ins) { parent_.push_back(it->second); offx.push_back(0); offy.push_back(0); }
    return it->second;
}

int findRoot(int v) {// We need the distance from a node C directly to its leader A, but currently only have the path C -> B -> A. We add the distance from C to B to the distance from B to A, then set A as the parent of C and store the result as offx/offy
    if (parent_[v] == v) return v;
    int p = parent_[v];
    int r = findRoot(p);
    offx[v] += offx[p];
    offy[v] += offy[p];
    parent_[v] = r;
    return r;
}

void unite(int y, int x, ll dx, ll dy) {     // Position(y) = Position(x) + (dx,dy)
    int rx = findRoot(x), ry = findRoot(y);
    if (rx == ry) return;
    parent_[ry] = rx;
    offx[ry] = offx[x] + dx - offx[y];
    offy[ry] = offy[x] + dy - offy[y];
}

// Data types 
struct At { int v; ll x, y; };
struct Bt { int z, x, y; };

struct Input {
    unordered_map<string, int> ids; // Name and its corresponding ID (Name,ID) 
    vector<At> ats; // Keeps track of locations with already known positions 
    vector<Bt> betweens; // Stores the locations that lie in between 
};

struct Eq {                      
    vector<pair<int, ld>> t; 
    ld rx = 0, ry = 0; // We have the equation 2 * R_z - R_x - R_y = constant. rx/ry are pairs, where the second entry represents the coefficient. In this case, the coefficients are 2, -1, and -1. The first entry represents the column indices (which are always leaders)
};

struct System {
    int m = 0;                   // Number of groups (= unknown at the beginning)
    vector<int> col;             // Only set for the leader; represents its column index 
    vector<Eq> eqs;              // All equations
};

struct Known {
    vector<char> known; //ist die position des leaders bekannt 
    vector<ld> kx, ky; // die cordinaten eines gelösten leaders  
    int solved = 0; //wie viele anführer wurden gelöst für statistik 
};

struct Reduced {                 
    int um = 0; // Number of unknown leaders
    vector<int> ucol;  // Only unknown leaders 
    vector<vector<ld>> A; // The matrix with two additional columns
    vector<int> pivRow; // Stores the row of the pivot for each column, or -1 if no pivot exists. Only used during Gauss-Jordan elimination 
};

// 1. Reading input 
bool readInput(const string& file, Input& in) {
    ifstream f(file);
    if (!f) return false;

    string line;
    while (getline(f, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (line.empty()) continue;
        size_t p = line.find(" is ");
        string name = line.substr(0, p);
        stringstream ss(line.substr(p + 4));
        string w1; ss >> w1; // Separates the location from the rest and removes the "is" 
        int me = getId(in.ids, name); // ids contains the name and its assigned ID, which is needed for array indexing

        if (w1 == "at") {
            string xy; ss >> xy;
            size_t c = xy.find(',');
            in.ats.push_back({ me, stoll(xy.substr(0, c)), stoll(xy.substr(c + 1)) });
        }
        else if (w1 == "between") {
            string x, und, y; ss >> x >> und >> y;
            in.betweens.push_back({ me, getId(in.ids, x), getId(in.ids, y) });
        }
        else {
            string from, base; ss >> from >> base;
            size_t c = w1.find(',');
            unite(me, getId(in.ids, base), stoll(w1.substr(0, c)), stoll(w1.substr(c + 1)));
        }// Here we directly store the relative distance from location A to B. For example: Position(B) = Position(A) + (17, -161)
    }
    return true;
}

// 2. Setting up the equations 
System buildSystem(const Input& in) {
    System s;
    int n = in.ids.size();
    for (int v = 0; v < n; v++) findRoot(v);       //We need the distance from a node C directly to its leader A, but currently only have the path C -> B -> A. We add the distance from C to B to the distance from B to A and set A as the parent of C

    s.col.assign(n, -1);
    for (int v = 0; v < n; v++) if (parent_[v] == v) s.col[v] = s.m++; //initalises number of groupes 

    for (auto& a : in.ats) {
        Eq e;
        e.t.push_back({ s.col[parent_[a.v]], 1 });
        e.rx = a.x - offx[a.v];
        e.ry = a.y - offy[a.v];
        s.eqs.push_back(e);
    } // Fills S.eq with the equations for the "at" lines
    for (auto& b : in.betweens) {
        map<int, ld> mp;                           
        mp[s.col[parent_[b.z]]] += 2;
        mp[s.col[parent_[b.x]]] -= 1;
        mp[s.col[parent_[b.y]]] -= 1; // Consider Z = (X + Y) / 2. This is the equation for an "in between" relation. Multiplying by 2 and rearranging gives: 2 * Z - X - Y = 0. These are the coefficients we calculate. For example, if X and Y belong to the same group, their combined coefficient is -2
        Eq e;
        for (auto& [c, k] : mp) if (fabsl(k) > EPS) e.t.push_back({ c, k });// Adds the coefficients 
        if (e.t.empty()) continue;  // Equations may cancel themselves out, for example, if all variables belong to the same group. Therefore, we check for an empty equation  e.rx = -(2 * offx[b.z] - offx[b.x] - offx[b.y]);
        e.ry = -(2 * offy[b.z] - offy[b.x] - offy[b.y]);// Calculates the constant on the right-hand side of the equation.
// The coefficients of the offsets (o) are relevant here, while the leader variables (R) may cancel each other out. 2 * R_z - R_x - R_y + (2 * o_z - o_x - o_y) = 0 The offsets (o) are individual constants, whereas the leader variables (R) may be identical 
        s.eqs.push_back(e);
    }
    return s;
}

// 3. Propagation 
Known propagate(const System& s) {
    Known k;
    k.known.assign(s.m, 0);
    k.kx.assign(s.m, 0);
    k.ky.assign(s.m, 0);

    vector<vector<int>> inEq(s.m);                 
    for (int i = 0; i < (int)s.eqs.size(); i++)
        for (auto& [c, coef] : s.eqs[i].t) inEq[c].push_back(i);//fült den vector mit spalten gleicungen nachlagen z.b (4, 1), (7, -2) ist gleichugn 2 inEq[4] = [2] und inEq[7] = [2]

    queue<int> q;
    for (int i = 0; i < (int)s.eqs.size(); i++) q.push(i); //warteschlange für alle gleichungen zu begin 

    while (!q.empty()) {
        int i = q.front(); q.pop();
        const Eq& e = s.eqs[i];
        ld sx = e.rx, sy = e.ry;
        int cnt = 0, unk = -1;
        for (int j = 0; j < (int)e.t.size(); j++) {
            int c = e.t[j].first;
            if (k.known[c]) { sx -= e.t[j].second * k.kx[c]; sy -= e.t[j].second * k.ky[c]; }// zieht das bekannt ab von unserem x y wert 
            else { cnt++; unk = j; }//falls wert nicht bekannt erhöhe anzahl der unbekanten und merke position des unbekantens 
        }
        if (cnt != 1) continue;                    //gibt es nur eine unbekannte lössen wir alles 
        int c = e.t[unk].first;
        ld coef = e.t[unk].second;
        k.kx[c] = sx / coef;
        k.ky[c] = sy / coef; //wir haben nur noch coef · R_c = sx teilen durch coef ergibt den gesuchten leader
        k.known[c] = 1;
        k.solved++;
        for (int j : inEq[c]) q.push(j);           // die gleichungen in denen c vorkam müssen neu geprüft werden 
    }
    return k;
}

//  4. Rest-Matrix aufstellen 
Reduced buildReduced(const System& s, const Known& k) {
    Reduced r;
    r.ucol.assign(s.m, -1);
    for (int c = 0; c < s.m; c++) if (!k.known[c]) r.ucol[c] = r.um++;

    for (auto& e : s.eqs) {
        int cnt = 0;
        for (auto& [c, coef] : e.t) if (!k.known[c]) cnt++;
        if (cnt < 2) continue;  //wir machen unsere rest matrix nur aus den gleichungen die noch 2 unbekante haben                   
        vector<ld> row(r.um + 2, 0);
        row[r.um] = e.rx; row[r.um + 1] = e.ry;
        for (auto& [c, coef] : e.t) {
            if (k.known[c]) { row[r.um] -= coef * k.kx[c]; row[r.um + 1] -= coef * k.ky[c]; }//wie in probagade bekannt wird direkt abgezogen
            else row[r.ucol[c]] += coef;
        }
        r.A.push_back(row);//matrix erzeugt 
    }
    return r;
}

// 5. Gauß-Jordan-Elimination mit partieller Pivotisierung
void gaussJordan(Reduced& r) {
    int R = r.A.size(), um = r.um;
    r.pivRow.assign(um, -1);
    int pr = 0;
    for (int c = 0; c < um && pr < R; c++) {
        int best = pr;
        for (int i = pr + 1; i < R; i++)
            if (fabsl(r.A[i][c]) > fabsl(r.A[best][c])) best = i;
        if (fabsl(r.A[best][c]) < EPS) continue;
        swap(r.A[pr], r.A[best]);
        ld d = r.A[pr][c];
        for (auto& v : r.A[pr]) v /= d;
        for (int i = 0; i < R; i++) {
            if (i == pr || fabsl(r.A[i][c]) < EPS) continue;
            ld f = r.A[i][c];
            for (int j = 0; j < um + 2; j++) r.A[i][j] -= f * r.A[pr][j];
        }
        r.pivRow[c] = pr++;
    }
}

// 6. Ziel auslesen 
void printTarget(const string& t, const Input& in, const System& s, //hier lessen wir X und SHOVEL aus 
    const Known& k, const Reduced& r) {
    auto it = in.ids.find(t);
    if (it == in.ids.end()) { cout << t << ": Name nicht im Input\n"; return; }
    int v = it->second;
    int c = s.col[parent_[v]];//finde die spalte des leader
    ld bx, by;
    if (k.known[c]) {//wurde es in up gefunden 
        bx = k.kx[c]; by = k.ky[c];                
    }
    else {// falls nciht schaun wir ihn die matrix 
        int u = r.ucol[c], row = r.pivRow[u];
        bool unique = (row != -1);
        if (unique)
            for (int j = 0; j < r.um; j++)
                if (j != u && r.pivRow[j] == -1 && fabsl(r.A[row][j]) > EPS) unique = false;
        if (!unique) { cout << t << ": nicht eindeutig bestimmt\n"; return; }
        bx = r.A[row][r.um]; by = r.A[row][r.um + 1];
    }
    cout << t << " = " << llroundl(bx + offx[v]) << "," << llroundl(by + offy[v]) << "\n";
}

// 0. main 
int main(int argc, char** argv) {
    string inputFile = (argc > 1) ? argv[1] : "input.txt";   
    Input in;
    if (!readInput(inputFile, in)) { cerr << inputFile << " nicht gefunden\n"; return 1; }

    System s = buildSystem(in);        // Gleichungen aufstellen
    Known k = propagate(s);           // Bekanntes einsetzen
    Reduced r = buildReduced(s, k);     // Rest-Matrix
    gaussJordan(r);                        // Rest lösen

    cerr << "Gruppen=" << s.m << "  durch Propagation bekannt=" << k.solved
        << "  Rest-Matrix=" << r.A.size() << " x " << r.um << "\n";

    vector<string> targets;
    for (int i = 2; i < argc; i++) targets.push_back(argv[i]);
    if (targets.empty()) targets = { "X", "SHOVEL" };
    for (auto& t : targets) printTarget(t, in, s, k, r);
}

/*das sit die option nur für den ersten teil was heir gemacht ist ist von SHOVEL aus wird im prinzip ein dependency graph nach oben aufgebaut also vom blatt SHOVEL aus 
* wir nutzen das von oben herabe den geschätzt schnellsten pfad durch zu berechenen dabei sehen wir from als bedseitige option z.b GQ is +129,+147 from HJTMS =HJTMS is -129,-147 from GQ 
* und betwenn ähnlich als GDKSGJ is between X and D haben wir GDKSGJ und X könne wir D bestimmen z.B X + (X-GDKSGJ)= D


#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>
#include <optional>
#include <utility>

using namespace std;
using P = pair<long long, long long>;

struct Step {
    string name;
    string rule;   
};
using Plan = vector<Step>;

unordered_map<string, vector<string>> rules;
unordered_map<string, Plan> memo;       
unordered_set<string> visiting;         

P parseXY(const string& s) {
    size_t c = s.find(',');
    return { stoll(s.substr(0, c)), stoll(s.substr(c + 1)) };
}


void addStep(Plan& pl, const Step& s) {
    for (const Step& t : pl)
        if (t.name == s.name) return;
    pl.push_back(s);
}


Plan merge(const Plan& a, const Plan& b) {
    Plan res = a;
    unordered_set<string> have;
    for (const Step& s : a) have.insert(s.name);
    for (const Step& s : b)
        if (have.insert(s.name).second) res.push_back(s);
    return res;
}

optional<Plan> plan(const string& name) {
    if (auto m = memo.find(name); m != memo.end()) return m->second;

    auto it = rules.find(name);
    if (it == rules.end()) return nullopt;        
    if (visiting.count(name)) return nullopt;     

    vector<string> alternatives = it->second;     
    visiting.insert(name);

    optional<Plan> best;
    for (const string& rule : alternatives) {
        stringstream ss(rule);
        string w1;
        ss >> w1;
        Plan cand;

        if (w1 == "at") {
            cand = { {name, rule} };

        }
        else if (w1 == "between") {             
            string a, und, b;
            ss >> a >> und >> b;
            auto pa = plan(a);
            if (!pa) continue;
            auto pb = plan(b);
            if (!pb) continue;
            cand = merge(*pa, *pb);
            addStep(cand, { name, rule });

        }
        else if (w1 == "mirror") {              
            string z, y;
            ss >> z >> y;
            auto pz = plan(z);
            if (!pz) continue;
            auto py = plan(y);
            if (!py) continue;
            cand = merge(*pz, *py);
            addStep(cand, { name, rule });

        }
        else {                                 
            string from, base;
            ss >> from >> base;
            auto pb = plan(base);
            if (!pb) continue;
            cand = *pb;
            addStep(cand, { name, rule });
        }

        if (!best || cand.size() < best->size()) best = cand;
        if (best->size() == 1) break;             
    }

    visiting.erase(name);
    if (best) memo[name] = *best;
    return best;
}


P compute(const Plan& pl, const string& target) {
    unordered_map<string, P> coord;
    for (const Step& s : pl) {
        stringstream ss(s.rule);
        string w1;
        ss >> w1;

        if (w1 == "at") {
            string xy;
            ss >> xy;
            coord[s.name] = parseXY(xy);

        }
        else if (w1 == "between") {
            string a, und, b;
            ss >> a >> und >> b;
            P p1 = coord[a], p2 = coord[b];
            coord[s.name] = { (p1.first + p2.first) / 2,
                              (p1.second + p2.second) / 2 };

        }
        else if (w1 == "mirror") {
            string z, y;
            ss >> z >> y;
            P pz = coord[z], py = coord[y];
            coord[s.name] = { 2 * pz.first - py.first,
                              2 * pz.second - py.second };

        }
        else {
            string from, base;
            ss >> from >> base;
            P d = parseXY(w1), b = coord[base];
            coord[s.name] = { b.first + d.first, b.second + d.second };
        }
    }
    return coord[target];
}

int main() {
    ifstream in("input.txt");
    if (!in) { cerr << "input.txt nicht gefunden\n"; return 1; }

    string line;
    while (getline(in, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (line.empty()) continue;

        size_t p = line.find(" is ");
        string name = line.substr(0, p);
        string rest = line.substr(p + 4);
        rules[name].push_back(rest);              

        
        stringstream ss(rest);
        string w1;
        ss >> w1;
        if (w1 == "between") {
            string x, und, y;
            ss >> x >> und >> y;
            rules[x].push_back("mirror " + name + " " + y);   
            rules[y].push_back("mirror " + name + " " + x);   
        }
        else if (w1 != "at") {
            string from, base;
            ss >> from >> base;
            P d = parseXY(w1);
            rules[base].push_back(to_string(-d.first) + "," +
                to_string(-d.second) + " from " + name);
        }
    }

    auto pl = plan("SHOVEL");
    if (!pl) { cerr << "SHOVEL nicht aufloesbar\n"; return 1; }

    P s = compute(*pl, "SHOVEL");
    cout << s.first << "," << s.second << "\n";
}*/