import unittest

from visualization_core import (
    INF,
    MapValidationError,
    astar,
    cost_matrix,
    distances_from_shelters,
    heuristic_details,
    hungarian,
    move_state,
    parse_map,
)


DEMO_MAP = """\
########
#@..S..#
#@..S..#
########
"""


class Day10VisualizationTests(unittest.TestCase):
    def test_part_one_cost_matrix_and_assignment(self) -> None:
        region = parse_map(DEMO_MAP)
        distances = distances_from_shelters(region)
        costs = cost_matrix(region, distances)

        total, assignments, trace = hungarian(costs)

        self.assertEqual(costs, ((3, 4), (4, 3)))
        self.assertEqual(total, 6)
        self.assertEqual(assignments, ((0, 0, 3), (1, 1, 3)))
        self.assertTrue(trace)

    def test_part_two_astar_finds_three_shared_moves(self) -> None:
        region = parse_map(DEMO_MAP)
        distances = distances_from_shelters(region)
        result = astar(region, distances)

        self.assertTrue(result.solved)
        self.assertEqual(result.cost, 3)
        self.assertEqual(result.directions, ("rechts", "rechts", "rechts"))
        self.assertEqual(result.states[-1], region.shelters)
        heuristic, robot_rows, threshold_rows = heuristic_details(
            result.expansions[0]["Zustand"],
            distances,
        )
        self.assertEqual(heuristic, result.expansions[0]["h (Heuristik)"])
        self.assertEqual(heuristic, 3)
        self.assertEqual(robot_rows[0]["Nächste Distanz"], 3)
        self.assertEqual(threshold_rows[-1]["Vollständiges Matching"], "Ja")
        self.assertIn("R1 → S1 (3)", threshold_rows[-1]["Matching"])

    def test_robots_follow_each_other_without_overlapping(self) -> None:
        region = parse_map(
            "#######\n"
            "#@@.SS#\n"
            "#######\n"
        )
        start = tuple(sorted(region.robots))

        self.assertEqual(move_state(region, start, 2), (9, 10))

    def test_unreachable_shelter_is_reported(self) -> None:
        region = parse_map(
            "########\n"
            "#@..#S.#\n"
            "#...#..#\n"
            "########\n"
        )
        distances = distances_from_shelters(region)
        result = astar(region, distances)

        self.assertEqual(cost_matrix(region, distances)[0][0], INF)
        self.assertFalse(result.solved)
        self.assertFalse(result.limit_reached)

    def test_invalid_map_shapes_are_rejected(self) -> None:
        with self.assertRaises(MapValidationError):
            parse_map("#####\n#@S#\n#####\n")
        with self.assertRaises(MapValidationError):
            parse_map(".....\n#@S##\n#####\n")
        with self.assertRaises(MapValidationError):
            parse_map("#####\n#@S##\n#####\n\n#####\n#@S##\n#####\n")


if __name__ == "__main__":
    unittest.main()
