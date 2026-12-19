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
#include <chrono>    // Timing
#include <cstdlib>
using namespace std;
typedef long long ll;
const int INF = 50000; // Practical infinity; increase this for larger instances.

// Shared by parts 1 and 2.
struct Region { // Stores a region and its relevant data.
    int H, W; // Number of rows and columns.
    vector<string> g; // The map.
    vector<int> robots, shelters; // Positions as r * W + c, which makes neighbor calculations efficient.
    vector<vector<int>> D; // D[j][cell] is the shortest distance from cell to shelter j.
    bool wall(int p) const { return g[p / W][p % W] == '#'; } // Is cell p a wall?
};

// Run reverse BFS from each shelter to compute distances for the part 1 cost matrix and part 2 heuristic.
Region setup(const vector<string>& lines) {
    Region R; R.g = lines; R.H = lines.size(); R.W = lines[0].size(); // Initialize the region; distances are populated below.
    for (int r = 0; r < R.H; r++)
        for (int c = 0; c < R.W; c++) {
            if (lines[r][c] == '@') R.robots.push_back(r * R.W + c);
            if (lines[r][c] == 'S') R.shelters.push_back(r * R.W + c);
        }
    int m = R.shelters.size();
    R.D.assign(m, vector<int>(R.H * R.W, INF)); // Initialize all distances to INF before running BFS from each shelter.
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

// Part 1: Hungarian algorithm.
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
    vector<vector<ll>> c(n + 1, vector<ll>(m + 1, 0)); // Initialize the cost matrix with zeroes, indexed by robot and shelter.
    for (int i = 0; i < n; i++)
        for (int j = 0; j < m; j++) c[i + 1][j + 1] = R.D[j][R.robots[i]]; // Populate the cost matrix.
    return hungarian(c, n, m);
}

// Part 2: A*.
typedef array<uint16_t, 16> St; // Sorted robot positions (maximum of 16 robots).

struct Solver {
    const Region& R; int n, m;
    Solver(const Region& r) : R(r), n(r.robots.size()), m(r.shelters.size()) {}

    
    int need; const St* cs; int matchs[16]; bool vis[16];
    // Assign robots to shelters for the heuristic.
    bool tryAssign(int i) {
        for (int j = 0; j < m; j++)
            if (R.D[j][(*cs)[i]] <= need && !vis[j]) { // Only consider shelters within the current distance threshold that have not been visited.
                vis[j] = true;
                if (matchs[j] < 0 || tryAssign(matchs[j])) { matchs[j] = i; return true; } // Assign this robot if the shelter is free; otherwise try to reassign its current robot.
            }
        return false;
    }
    int heur(const St& s) {
        need = 0; // Find each robot's nearest shelter, then use the largest of those distances as the initial threshold.
        for (int i = 0; i < n; i++) {
            int b = INF;
            for (int j = 0; j < m; j++) b = min(b, R.D[j][s[i]]);
            need = max(need, b);
        }
        if (need >= INF) return INF;
        cs = &s; // Set the state used by tryAssign.
        for (;; need++) {
            fill(matchs, matchs + 16, -1); bool ok = true; // matchs stores robot-to-shelter assignments; ok tracks whether all robots can be assigned.
            for (int i = 0; i < n && ok; i++) { fill(vis, vis + 16, false); ok = tryAssign(i); } // Reset visited shelters before assigning each robot.
            if (ok) return need;
            if (need >= INF) return INF; // Prevent an endless loop.
        }
    }

    // A move d (0=down, 1=up, 2=right, 3=left); robots move forward ("follow").
    St step(const St& s, int d) {
        int delta[4] = { R.W, -R.W, 1, -1 }; // Convert the direction into a position offset.
        int dl = delta[d];
        St cur = s; bool desc = (d == 0 || d == 2); // Choose movement order so adjacent robots can follow each other.
        for (int k = 0; k < n; k++) { // Move the robots.
            int idx = desc ? n - 1 - k : k;
            int q = s[idx] + dl;
            if (R.wall(q)) continue;
            bool occ = false;
            for (int i = 0; i < n; i++) if (cur[i] == q) { occ = true; break; } // Check that no other robot occupies the destination.
            if (!occ) cur[idx] = q;
        }
        sort(cur.begin(), cur.begin() + n); // Sort the robot positions again.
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
        St st; st.fill(0xFFFF); // Fill unused positions with an impossible index.
        vector<int> rob = R.robots; sort(rob.begin(), rob.end()); // Sort the robot positions.
        for (int i = 0; i < n; i++) st[i] = rob[i]; // Copy the sorted positions into the state.
        int h0 = heur(st); // Compute the initial heuristic.
        vector<vector<pair<St, int>>> bk(h0 + 2);          
        unordered_map<St, int, Hs> best(1 << 16, Hs{ n });
        bk[h0].push_back({ st, 0 }); best[st] = 0; // Buckets are indexed by g + h, reducing work compared with BFS.
        for (size_t F = 0; F < bk.size(); F++) {
            for (size_t k = 0; k < bk[F].size(); k++) {
                St s = bk[F][k].first; int g = bk[F][k].second;
                if (best[s] < g) continue; // Skip this state if a better path to it is already known.
                if ((int)F == g) return g; // Consistency and admissibility make the first solution found optimal.
                for (int d = 0; d < 4; d++) {
                    St ns = step(s, d);
                    auto it = best.find(ns); // Try each move to generate successor states.
                    if (it != best.end() && it->second <= g + 1) continue; // Skip states already reached in fewer moves.
                    int h = heur(ns); if (h >= INF) continue; // Skip states that cannot lead to a solution.
                    size_t ff = g + 1 + h; if (ff >= bk.size()) bk.resize(ff + 2); // Extend the buckets for the new estimated cost.
                    best[ns] = g + 1; bk[ff].push_back({ ns, g + 1 }); 
                }
            }
            vector<pair<St, int>>().swap(bk[F]); // Free the bucket's memory; consistent h means lower buckets will not be revisited.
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
        if (!line.empty() && line.back() == '\r') line.pop_back(); // Remove Windows line endings.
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