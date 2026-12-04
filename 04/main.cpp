#include <iostream>
#include <fstream>
#include <string>
#include <set>
#include <vector>
using namespace std;

int part_one(const string& zeile) {
    int n = zeile.size();
    //ursprünglich hatten wir siehe unten alls speed ab der wahr allerdings nur wirklich sinvoll für mehrer verschiedene buchstaben udn größere zeilen overhead ist fast gleich speed up und nicht sinfoll für part 2

    //die idea ist stat inteligent back tracking wo wir alle möglichen belegungen testen nutzen wir aus das uns nur die hortest sequence of instructions gesucht ist d.h 
    //für ein gegebenen buchstaben v muss bei einer periode v? von 2 jeder zweite buchstabe v oder ? sein also cheken wir 0,2,4,... 1,3,5,.... u.s.w gibt es keine konflikte(d.h v != a mit v,a != ? und a position != v position mit a position = r+xp und v position = r+yp) mit dem ersten echten gefunden buchstaben (nicht ?) gilt das ist die gesuchte periode
    for (int p = 1; p <= n; p++) {
        bool ok = true;//chek für wiedersprüchliche belegungen 
        for (int r = 0; r < p && ok; r++) {
            char found = '?'; //merkt sich den erst gefunden echten buchstaben 
            for (int i = r; i < n; i += p) {
                char c = zeile[i];
                if (c == '?') continue;
                if (found == '?') found = c;
                else if (found != c) { ok = false; break; }//hier vergleichen wir und ignoriren ? mit c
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

    vector<string> line; //vector damti wir nicht 2 mal einlesen müssen 
    string z;
    while (in >> z) line.push_back(z);   

    long long summ = 0;
    string oneline;
    for (const string& s : line) { //hier berechene wir die summe für part 1 und fügen direkt den einen großen strinng für part 2 zusamen 
        summ += part_one(s);   
        oneline += s;
    }

    cout <<"loesung teil 1:"<<endl << summ << endl;
    cout << "loesung teil 2:" << endl<< part_one(oneline) << endl; //part 1 und 2 nutzen den selben solver da es das selbe problem ist und verkürzungen nicht möglich sind da es theoretisch auch grad möglich ist das die periode 1 ist 

   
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