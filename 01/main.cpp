#include <iostream>
#include <fstream>
#include <unordered_map>
#include <array>
#include <limits>
#include <string>

long long teil_1(const std::unordered_map<int, int>& count) {
    std::array<std::pair<int, int>, 3> top = {}; //wir gehen jetzt die map durch und speichern immer die top 3 elemente 

    for (const auto& entry : count) {
        if (entry.second > top[2].second) { // wir schaun ob die anzahl der eintr‰ge grˆﬂer ist als unsere top 3 wenn ja finden wir den richtigen platz


            int i = 2;

            while (i > 0 && entry.second > top[i - 1].second) {
                top[i] = top[i - 1];
                i--;
            }

            top[i] = entry;
        }//wir wisse nicht was wir tun sollen wenn wir mehrer ids die gleichen count haben hier ist es etwas zuf‰llig da aber nichts erw‰hnt wird was unsere strategie ist gehe ich davon aus das es nicht vorkommt

        }
    return static_cast<long long>(top[0].first) * top[1].first * top[2].first;// wir kasten es nach long long falls sehr groﬂe ids vorhanden sind 

}

long long teil_2(const std::unordered_map<int, int>& count) { //genau das selbe nur < vertauscht
    std::array<std::pair<int, int>, 3> bottom = { };
    bottom.fill(std::pair<int, int>(0, std::numeric_limits<int>::max()));//einzige ‰nderung ansonsten w‰re nichts kleienr wie der default count von 0
    for (const auto& entry : count) {
        if (entry.second < bottom[2].second) {


            int i = 2;

            while (i > 0 && entry.second < bottom[i - 1].second) {
                bottom[i] = bottom[i - 1];
                i--;
            }

            bottom[i] = entry;
        }
    }
    return static_cast<long long>(bottom[0].first) * bottom[1].first * bottom[2].first;

}

int main(int argc, char* argv[])
{
    const std::string pfad = (argc > 1) ? argv[1] : "input.txt";
    std::ifstream file(pfad);

    if (!file.is_open()) {//fals vergesen wurde den datei pfad zu ‰ndern
        std::cerr << "Datei konnte nicht geˆffnet werden bitte datei einf¸gen!\n";
        return 1;
    }

    std::unordered_map<int, int> count;//unorderd map ist perfekt hierf¸r findet sehr schnell die eintr‰ge dank hash map

    int number;
    while (file >> number) {
        count[number]++;
    }




    std::cout << "die loesung von teil 1 ist " << teil_1(count) << '\n';
    std::cout << "die loesung von teil 2 ist " << teil_2(count)<< '\n';

}