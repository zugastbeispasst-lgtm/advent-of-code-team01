from __future__ import annotations

from collections import deque
from dataclasses import dataclass
from typing import Any


INF = 50_000
DIRECTIONS = (
    ("runter", 0),
    ("hoch", 1),
    ("rechts", 2),
    ("links", 3),
)


class MapValidationError(ValueError):
    """Raised when a map cannot safely be processed by the day 10 algorithms."""


@dataclass(frozen=True)
class Region:
    grid: tuple[str, ...]
    robots: tuple[int, ...]
    shelters: tuple[int, ...]

    @property
    def height(self) -> int:
        return len(self.grid)

    @property
    def width(self) -> int:
        return len(self.grid[0])

    def is_wall(self, position: int) -> bool:
        return self.grid[position // self.width][position % self.width] == "#"


@dataclass(frozen=True)
class SearchResult:
    solved: bool
    limit_reached: bool
    cost: int | None
    states: tuple[tuple[int, ...], ...]
    directions: tuple[str, ...]
    expansions: tuple[dict[str, Any], ...]


def parse_map(text: str) -> Region:
    lines = text.splitlines()
    while lines and not lines[0].strip():
        lines.pop(0)
    while lines and not lines[-1].strip():
        lines.pop()
    if any(not line.strip() for line in lines):
        raise MapValidationError(
            "Bitte jeweils eine Karte eingeben. Mehrere Regionen sind durch Leerzeilen getrennt."
        )
    rows = tuple(line.strip() for line in lines)
    if not rows:
        raise MapValidationError("Die Karte ist leer.")
    if len(rows) < 3 or len(rows[0]) < 3:
        raise MapValidationError("Die Karte muss mindestens 3 Zeilen und 3 Spalten haben.")
    if any(len(row) != len(rows[0]) for row in rows):
        raise MapValidationError("Alle Zeilen der Karte müssen gleich lang sein.")
    if len(rows) * len(rows[0]) > 2_500:
        raise MapValidationError("Die Karte darf höchstens 2.500 Felder enthalten.")
    if any(cell not in "#.@S" for row in rows for cell in row):
        raise MapValidationError("Erlaubte Zeichen sind # (Wand), . (Weg), @ (Roboter) und S (Shelter).")
    if any(cell != "#" for cell in rows[0] + rows[-1]):
        raise MapValidationError("Der obere und untere Kartenrand müssen vollständig aus Wänden bestehen.")
    if any(row[0] != "#" or row[-1] != "#" for row in rows):
        raise MapValidationError("Der linke und rechte Kartenrand müssen vollständig aus Wänden bestehen.")

    robots = tuple(
        row * len(rows[0]) + column
        for row, line in enumerate(rows)
        for column, cell in enumerate(line)
        if cell == "@"
    )
    shelters = tuple(
        row * len(rows[0]) + column
        for row, line in enumerate(rows)
        for column, cell in enumerate(line)
        if cell == "S"
    )
    if not robots:
        raise MapValidationError("Die Karte braucht mindestens einen Roboter (@).")
    if not shelters:
        raise MapValidationError("Die Karte braucht mindestens einen Shelter (S).")
    if len(robots) > 16 or len(shelters) > 16:
        raise MapValidationError("Die C++-Lösung unterstützt höchstens 16 Roboter und 16 Shelter.")
    if len(robots) > len(shelters):
        raise MapValidationError("Es muss mindestens so viele Shelter wie Roboter geben.")

    return Region(rows, robots, shelters)


def distances_from_shelters(region: Region) -> tuple[tuple[int, ...], ...]:
    distances: list[tuple[int, ...]] = []
    for shelter in region.shelters:
        distance = [INF] * (region.height * region.width)
        distance[shelter] = 0
        queue = deque([shelter])
        while queue:
            position = queue.popleft()
            for offset in (region.width, -region.width, 1, -1):
                neighbor = position + offset
                if not region.is_wall(neighbor) and distance[neighbor] == INF:
                    distance[neighbor] = distance[position] + 1
                    queue.append(neighbor)
        distances.append(tuple(distance))
    return tuple(distances)


def cost_matrix(
    region: Region,
    distances: tuple[tuple[int, ...], ...],
) -> tuple[tuple[int, ...], ...]:
    return tuple(
        tuple(distances[shelter_index][robot] for shelter_index in range(len(region.shelters)))
        for robot in region.robots
    )


def hungarian(
    costs: tuple[tuple[int, ...], ...],
) -> tuple[int, tuple[tuple[int, int, int], ...], tuple[dict[str, Any], ...]]:
    """Return the minimum assignment cost and an educational trace of the Hungarian algorithm."""
    n = len(costs)
    if n == 0:
        return 0, (), ()
    m = len(costs[0])
    if any(len(row) != m for row in costs) or n > m:
        raise ValueError("The cost matrix must be rectangular with no more robots than shelters.")

    big = 10**30
    u = [0] * (n + 1)
    v = [0] * (m + 1)
    matching = [0] * (m + 1)
    previous = [0] * (m + 1)
    trace: list[dict[str, Any]] = []

    for robot in range(1, n + 1):
        matching[0] = robot
        current_shelter = 0
        min_cost = [big] * (m + 1)
        used = [False] * (m + 1)
        iteration = 0
        while True:
            iteration += 1
            used[current_shelter] = True
            current_robot = matching[current_shelter]
            delta = big
            next_shelter = 0
            for shelter in range(1, m + 1):
                if used[shelter]:
                    continue
                reduced_cost = costs[current_robot - 1][shelter - 1] - u[current_robot] - v[shelter]
                if reduced_cost < min_cost[shelter]:
                    min_cost[shelter] = reduced_cost
                    previous[shelter] = current_shelter
                if min_cost[shelter] < delta:
                    delta = min_cost[shelter]
                    next_shelter = shelter

            for shelter in range(m + 1):
                if used[shelter]:
                    u[matching[shelter]] += delta
                    v[shelter] -= delta
                else:
                    min_cost[shelter] -= delta
            current_shelter = next_shelter
            trace.append(
                {
                    "Roboter": robot,
                    "Iteration": str(iteration),
                    "Besuchte Shelter": ", ".join(
                        str(index) for index in range(1, m + 1) if used[index]
                    ),
                    "Potenzialänderung Δ": delta,
                    "Nächster Shelter": current_shelter,
                    "Aktion": "Alternierenden Pfad fortsetzen",
                }
            )
            if matching[current_shelter] == 0:
                break

        while current_shelter:
            next_shelter = previous[current_shelter]
            matching[current_shelter] = matching[next_shelter]
            current_shelter = next_shelter

        assignments = tuple(
            (matching[shelter] - 1, shelter - 1, costs[matching[shelter] - 1][shelter - 1])
            for shelter in range(1, m + 1)
            if matching[shelter]
        )
        trace.append(
            {
                "Roboter": robot,
                "Iteration": "Zuordnung",
                "Besuchte Shelter": "",
                "Potenzialänderung Δ": None,
                "Nächster Shelter": None,
                "Aktion": "Zuordnung aktualisiert: "
                + ", ".join(
                    f"R{robot_index + 1} → S{shelter_index + 1}"
                    for robot_index, shelter_index, _ in assignments
                ),
            }
        )

    assignments = tuple(
        (matching[shelter] - 1, shelter - 1, costs[matching[shelter] - 1][shelter - 1])
        for shelter in range(1, m + 1)
        if matching[shelter]
    )
    return sum(distance for _, _, distance in assignments), assignments, tuple(trace)


def move_state(region: Region, state: tuple[int, ...], direction: int) -> tuple[int, ...]:
    offsets = (region.width, -region.width, 1, -1)
    offset = offsets[direction]
    current = list(state)
    descending = direction in (0, 2)
    for step in range(len(state)):
        robot_index = len(state) - 1 - step if descending else step
        destination = state[robot_index] + offset
        if region.is_wall(destination):
            continue
        if destination not in current:
            current[robot_index] = destination
    return tuple(sorted(current))


def _matching_at_threshold(
    state: tuple[int, ...],
    distances: tuple[tuple[int, ...], ...],
    threshold: int,
) -> tuple[tuple[int, int, int], ...] | None:
    shelter_match = [-1] * len(distances)

    def assign(robot: int, visited: list[bool]) -> bool:
        for shelter, shelter_distances in enumerate(distances):
            if shelter_distances[state[robot]] > threshold or visited[shelter]:
                continue
            visited[shelter] = True
            if shelter_match[shelter] < 0 or assign(shelter_match[shelter], visited):
                shelter_match[shelter] = robot
                return True
        return False

    for robot in range(len(state)):
        if not assign(robot, [False] * len(distances)):
            return None
    return tuple(
        (robot, shelter, distances[shelter][state[robot]])
        for shelter, robot in enumerate(shelter_match)
        if robot >= 0
    )


def heuristic_details(
    state: tuple[int, ...],
    distances: tuple[tuple[int, ...], ...],
) -> tuple[int, list[dict[str, int | str]], list[dict[str, int | str]]]:
    robot_distances = [
        [distances[shelter][position] for shelter in range(len(distances))]
        for position in state
    ]
    minimum_distances = [min(values, default=INF) for values in robot_distances]
    initial_threshold = max(minimum_distances, default=0)
    robots = []
    for robot, values in enumerate(robot_distances):
        row: dict[str, int | str] = {
            "Roboter": f"R{robot + 1}",
            "Nächste Distanz": minimum_distances[robot],
        }
        row.update(
            {f"Distanz zu S{shelter + 1}": distance for shelter, distance in enumerate(values)}
        )
        robots.append(row)

    if initial_threshold >= INF:
        return INF, robots, []

    trials = []
    for threshold in range(initial_threshold, INF):
        assignment = _matching_at_threshold(state, distances, threshold)
        allowed_edges = [
            f"R{robot + 1}–S{shelter + 1}"
            for robot, values in enumerate(robot_distances)
            for shelter, distance in enumerate(values)
            if distance <= threshold
        ]
        trials.append(
            {
                "Schwelle": threshold,
                "Mögliche Zuordnungen": ", ".join(allowed_edges) or "keine",
                "Vollständiges Matching": "Ja" if assignment is not None else "Nein",
            }
        )
        if assignment is not None:
            for trial in trials:
                if trial["Schwelle"] == threshold:
                    trial["Matching"] = ", ".join(
                        f"R{robot + 1} → S{shelter + 1} ({distance})"
                        for robot, shelter, distance in assignment
                    )
            return threshold, robots, trials
    return INF, robots, trials


def matching_heuristic(
    state: tuple[int, ...],
    distances: tuple[tuple[int, ...], ...],
) -> int:
    minimum_distances = [
        min((distances[shelter][position] for shelter in range(len(distances))), default=INF)
        for position in state
    ]
    threshold = max(minimum_distances, default=0)
    if threshold >= INF:
        return INF

    while threshold < INF:
        if _matching_at_threshold(state, distances, threshold) is not None:
            return threshold
        threshold += 1
    return INF


def astar(
    region: Region,
    distances: tuple[tuple[int, ...], ...],
    expansion_limit: int = 20_000,
) -> SearchResult:
    start = tuple(sorted(region.robots))
    initial_heuristic = matching_heuristic(start, distances)
    if initial_heuristic >= INF:
        return SearchResult(False, False, None, (), (), ())

    buckets: list[list[tuple[tuple[int, ...], int]]] = [[] for _ in range(initial_heuristic + 2)]
    buckets[initial_heuristic].append((start, 0))
    best_cost = {start: 0}
    parents: dict[tuple[int, ...], tuple[tuple[int, ...], str]] = {}
    heuristic_cache = {start: initial_heuristic}
    expansions: list[dict[str, Any]] = []
    found_path: tuple[tuple[tuple[int, ...], ...], tuple[str, ...]] | None = None

    bucket_index = 0
    while bucket_index < len(buckets):
        entries = buckets[bucket_index]
        entry_index = 0
        while entry_index < len(entries):
            state, steps = entries[entry_index]
            entry_index += 1
            if best_cost[state] < steps:
                continue
            if len(expansions) >= expansion_limit:
                return SearchResult(False, True, None, (), (), tuple(expansions))

            heuristic = heuristic_cache[state]
            event: dict[str, Any] = {
                "g (bisherige Züge)": steps,
                "h (Heuristik)": heuristic,
                "f = g + h": bucket_index,
                "Zustand": state,
                "Nachfolger": [],
                "Ziel erreicht": bucket_index == steps,
            }
            expansions.append(event)
            if bucket_index == steps:
                reverse_states = [state]
                reverse_directions: list[str] = []
                current = state
                while current != start:
                    parent, direction_name = parents[current]
                    reverse_states.append(parent)
                    reverse_directions.append(direction_name)
                    current = parent
                found_path = (
                    tuple(reversed(reverse_states)),
                    tuple(reversed(reverse_directions)),
                )
                break

            for direction_name, direction in DIRECTIONS:
                next_state = move_state(region, state, direction)
                successor: dict[str, Any] = {
                    "Befehl": direction_name,
                    "Zustand": next_state,
                    "Status": "",
                }
                if next_state in best_cost and best_cost[next_state] <= steps + 1:
                    successor["Status"] = "Bereits mit höchstens so vielen Zügen erreicht"
                else:
                    next_heuristic = heuristic_cache.get(next_state)
                    if next_heuristic is None:
                        next_heuristic = matching_heuristic(next_state, distances)
                        heuristic_cache[next_state] = next_heuristic
                    if next_heuristic >= INF:
                        successor["Status"] = "Keine vollständige Shelter-Zuordnung möglich"
                    else:
                        next_cost = steps + 1
                        priority = next_cost + next_heuristic
                        successor.update(
                            {
                                "Status": "In die Suche aufgenommen",
                                "g": next_cost,
                                "h": next_heuristic,
                                "f": priority,
                            }
                        )
                        if priority >= len(buckets):
                            buckets.extend(
                                [] for _ in range(priority + 2 - len(buckets))
                            )
                        best_cost[next_state] = next_cost
                        parents[next_state] = (state, direction_name)
                        buckets[priority].append((next_state, next_cost))
                event["Nachfolger"].append(successor)
            if found_path is not None:
                break
        if found_path is not None:
            break
        entries.clear()
        bucket_index += 1

    if found_path is None:
        return SearchResult(False, False, None, (), (), tuple(expansions))
    states, directions = found_path
    return SearchResult(True, False, len(directions), states, directions, tuple(expansions))
