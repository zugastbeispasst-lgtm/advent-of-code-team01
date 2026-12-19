#define main day10ProgramMain
#include "main.cpp"
#undef main

#include <cassert>
#include <iostream>

namespace {

void testSingleRobot() {
    const Region adjacent = setup({"#####", "#@S##", "#####"});
    assert(adjacent.robots.size() == 1);
    assert(adjacent.shelters.size() == 1);
    assert(solvePart1(adjacent) == 1);
    assert(solvePart2(adjacent) == 1);

    const Region twoSteps = setup({"######", "#@.S##", "######"});
    assert(solvePart1(twoSteps) == 2);
    assert(solvePart2(twoSteps) == 2);
}

void testMultipleRobotsAndShelters() {
    const Region region = setup({
        "########",
        "#@..S..#",
        "#@..S..#",
        "########"
    });
    assert(region.robots.size() == 2);
    assert(region.shelters.size() == 2);
    assert(solvePart1(region) == 6);
    assert(solvePart2(region) == 3);
}

} // namespace

int main() {
    testSingleRobot();
    testMultipleRobotsAndShelters();
    std::cout << "Day 10 syntax and health tests passed.\n";
    return 0;
}
