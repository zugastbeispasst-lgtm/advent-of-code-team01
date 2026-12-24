#include <iostream>
#include <fstream>
#include <string>
#include <set>
#include <vector>
using namespace std;

int part_one(const string& zeile) {
    int n = zeile.size();
   /* Originally, we used the approach shown below for speed.
 However, it only really makes sense for multiple different characters
 and larger lines. since The overhead is almost as high as the speedup,
*/

  /* The idea is, instead of intelligent backtracking,
 where we test all possible assignments, to take advantage of the fact
 that we are only looking for the shortest sequence of instructions.*/
    for (int p = 1; p <= n; p++) {
        bool ok = true;// Check for conflicting assignments 
        for (int r = 0; r < p && ok; r++) {
            char found = '?'; // Remembers the first actual character found 
            for (int i = r; i < n; i += p) {
                char c = zeile[i];
                if (c == '?') continue;
                if (found == '?') found = c;
                else if (found != c) { ok = false; break; }// Here we compare the characters and ignore '?' when comparing with c
            }
        }
        if (ok) return p;
    }
    return n;
}

int main(int argc, char* argv[]) {
    if (argc < 2) { cerr << "Usage: " << argv[0] << " <input>\n"; return 1; }

    ifstream in(argv[1]);
    if (!in) { cerr << "Datei nicht gefunden\n"; return 1; }

    vector<string> line; // Use a vector so we don't have to read the input twice 
    string z;
    while (in >> z) line.push_back(z);   

    long long summ = 0;
    string oneline;
    for (const string& s : line) { // Here we calculate the sum for Part 1 and directly concatenate everything into one large string for Part 2
        summ += part_one(s);   
        oneline += s;
    }

    cout <<"loesung teil 1:"<<endl << summ << endl;
    cout << "loesung teil 2:" << endl<< part_one(oneline) << endl; // Part 1 and Part 2 use the same solver because they are essentially the same problem. Shortcuts are not possible, since the period could theoretically also be 1 

   
}

/* oben angemerkt teil
 bool gesehen[256] = { false };
    int start = 0;
    for (char c : zeile)
        if (c != '?' && !gesehen[(unsigned char)c]) {
            gesehen[(unsigned char)c] = true;
            start++;
        }
    if (start < 1) start = 1;
*/