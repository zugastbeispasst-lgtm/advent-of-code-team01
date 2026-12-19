from __future__ import annotations

from typing import Any

from visualization_core import (
    INF,
    MapValidationError,
    Region,
    SearchResult,
    astar,
    cost_matrix,
    distances_from_shelters,
    heuristic_details,
    hungarian,
    parse_map,
)


DEFAULT_MAP = """\
########
#@..S..#
#@..S..#
########
"""


def render_map(st: Any, region: Region, robot_positions: tuple[int, ...]) -> None:
    robot_cells = set(robot_positions)
    shelter_cells = set(region.shelters)
    tiles: list[str] = []
    for position, cell in enumerate(character for row in region.grid for character in row):
        if position in robot_cells:
            symbol = "🤖"
            title = "Roboter"
            style = "robot"
        elif cell == "#":
            symbol = ""
            title = "Wand"
            style = "wall"
        elif position in shelter_cells:
            symbol = "S"
            title = "Shelter"
            style = "shelter"
        else:
            symbol = ""
            title = "Weg"
            style = "floor"
        tiles.append(
            f'<div class="tile {style}" title="{title}">{symbol}</div>'
        )

    st.markdown(
        f"""
        <style>
        .warehouse-map {{
            display: grid;
            grid-template-columns: repeat({region.width}, 2.6rem);
            gap: 3px;
            width: max-content;
            margin: 0.6rem 0 1rem;
        }}
        .tile {{
            width: 2.6rem;
            height: 2.6rem;
            display: flex;
            align-items: center;
            justify-content: center;
            border-radius: 5px;
            font-size: 1.1rem;
            font-weight: 700;
        }}
        .wall {{ background: #394150; }}
        .floor {{ background: #e8edf3; }}
        .shelter {{ background: #b7edcf; color: #14532d; }}
        .robot {{ background: #f5c46b; }}
        </style>
        <div class="warehouse-map">{''.join(tiles)}</div>
        """,
        unsafe_allow_html=True,
    )
    st.caption("Legende: 🤖 Roboter · S Shelter · dunkles Feld Wand · helles Feld Weg")


def _format_distance(distance: int) -> str:
    return "∞" if distance >= INF else str(distance)


def _position_label(region: Region, position: int) -> str:
    return f"({position // region.width + 1}, {position % region.width + 1})"


def _render_overview(st: Any, region: Region, total: int, result: SearchResult) -> None:
    st.header("Tag 10 – Warehouse Robots")
    st.write(
        "Die Karte zeigt Roboter (`@`), Shelter (`S`), freie Wege (`.`) und Wände (`#`). "
        "Die Visualisierung bildet die beiden Algorithmen aus `main.cpp` nach."
    )
    render_map(st, region, region.robots)
    st.subheader("Ablauf")
    st.markdown(
        """
        1. **Distanzen vorberechnen:** Für jeden Shelter läuft eine Breitensuche (BFS)
           durch begehbare Felder.
        2. **Teil 1 – Zuordnung:** Die Distanz jedes Roboters zu jedem Shelter bildet
           eine Kostenmatrix. Der Hungarian-Algorithmus minimiert die Summe der
           zugeordneten Wege.
        3. **Teil 2 – gemeinsame Befehle:** Ein Befehl bewegt alle Roboter zugleich
           in dieselbe Richtung. A* sucht die kleinste Zahl an Befehlen. Seine
           Heuristik bestimmt die kleinste maximal nötige Distanz einer eindeutigen
           Zuordnung zu den Sheltern.
        """
    )
    st.markdown(
        """
        **Bezug zum C++-Code:** `setup()` berechnet die BFS-Distanzen,
        `solvePart1()` erzeugt die Kostenmatrix und `hungarian()` protokolliert
        die optimale Zuordnung. In Teil 2 zeigt die Karte die Zustände aus
        `Solver::step()`, die Heuristik aus `Solver::heur()` und die nach
        `g + h` sortierte Suche aus `Solver::solve()`.
        """
    )
    part_two = str(result.cost) if result.solved else ("Suche begrenzt" if result.limit_reached else "keine Lösung")
    first, second = st.columns(2)
    first.metric("Teil 1 · minimale Summe der Wege", _format_distance(total))
    second.metric("Teil 2 · gemeinsame Befehle", part_two)
    st.info(
        "Die Antworten unterscheiden sich, weil Teil 1 Weglängen einzeln addiert, "
        "während Teil 2 einen Befehl als gleichzeitige Bewegung aller Roboter zählt."
    )


def _render_part_one(
    st: Any,
    region: Region,
    distances: tuple[tuple[int, ...], ...],
    total: int,
    assignments: tuple[tuple[int, int, int], ...],
    trace: tuple[dict[str, Any], ...],
) -> None:
    st.header("Teil 1 – minimale Gesamtweglänge")
    st.write(
        "BFS berechnet die kürzesten Wege von jedem Shelter zu allen Feldern. "
        "Jeder Eintrag der folgenden Matrix ist anschließend die Laufdistanz "
        "eines Roboters zu einem Shelter."
    )
    rows = []
    for robot_index, robot_position in enumerate(region.robots):
        row: dict[str, str] = {
            "Roboter": f"R{robot_index + 1} · {_position_label(region, robot_position)}"
        }
        for shelter_index, shelter_position in enumerate(region.shelters):
            row[f"S{shelter_index + 1} · {_position_label(region, shelter_position)}"] = (
                _format_distance(distances[shelter_index][robot_position])
            )
        rows.append(row)
    st.dataframe(rows, hide_index=True, width="stretch")

    st.markdown(
        """
        Der **Hungarian-Algorithmus** findet eine globale Zuordnung mit minimaler
        Kostensumme. Er betrachtet reduzierte Kosten, passt die Potenziale `u` und
        `v` um `Δ` an und erweitert einen alternierenden Pfad, bis jeder Roboter
        einen eigenen Shelter erhält.
        """
    )
    assignment_rows = [
        {
            "Roboter": f"R{robot + 1}",
            "Shelter": f"S{shelter + 1}",
            "Distanz": _format_distance(distance),
        }
        for robot, shelter, distance in assignments
    ]
    st.dataframe(assignment_rows, hide_index=True, width="stretch")
    if any(distance >= INF for _, _, distance in assignments):
        st.warning("Mindestens ein Roboter kann keinen zugeordneten Shelter erreichen.")
    else:
        st.success(f"Minimale Summe der zugeordneten Distanzen: **{total}**")

    st.subheader("Hungarian-Schritte")
    if trace:
        st.caption(
            "Jede Zeile zeigt die Potenzialanpassung oder die daraus entstandene "
            "Zuordnung für den gerade eingefügten Roboter."
        )
        st.dataframe(list(trace), hide_index=True, width="stretch")
    else:
        st.caption("Für diese Eingabe sind keine Zuordnungsschritte nötig.")


def _render_part_two(
    st: Any,
    region: Region,
    distances: tuple[tuple[int, ...], ...],
    result: SearchResult,
) -> None:
    st.header("Teil 2 – A* für gemeinsame Bewegungen")
    st.markdown(
        """
        Ein Schritt wählt genau eine Richtung; alle Roboter versuchen sich ein Feld
        zu bewegen. Ein Roboter bleibt stehen, wenn vor ihm eine Wand oder ein
        anderer Roboter steht. A* priorisiert Zustände mit `f = g + h`: `g` ist die
        Zahl bereits ausgeführter Befehle und `h` die Matching-Heuristik.
        """
    )
    st.write(
        "Die Heuristik ist eine Untergrenze: Für jeden Zustand wird die kleinste "
        "Distanzschwelle gesucht, bei der alle Roboter unterschiedlichen Sheltern "
        "zugeordnet werden können."
    )
    if result.limit_reached:
        st.warning(
            f"Die Suche hat das eingestellte Limit nach {len(result.expansions)} "
            "expandierten Zuständen erreicht. Verkleinere die Karte oder erhöhe "
            "das Limit in der Seitenleiste."
        )
    elif not result.solved:
        st.error("Für diese Karte wurde keine vollständige Lösung gefunden.")
        return
    else:
        st.success(
            f"Lösung gefunden: **{result.cost} gemeinsame Befehle** "
            f"({len(result.expansions)} Zustände expandiert)."
        )

    if result.solved:
        path_step = st.slider(
            "Lösungsschritt anzeigen",
            min_value=0,
            max_value=len(result.states) - 1,
            value=0,
            format="Zug %d",
            key="solution_step",
        )
        render_map(st, region, result.states[path_step])
        if path_step == 0:
            st.caption("Startzustand")
        else:
            st.caption(
                f"Nach Zug {path_step}: **{result.directions[path_step - 1]}**"
            )
        st.code(" → ".join(result.directions) if result.directions else "(keine Züge nötig)")

    if result.expansions:
        st.subheader("A*-Suchverlauf")
        expansion_index = st.slider(
            "Expandierten Zustand auswählen",
            min_value=1,
            max_value=len(result.expansions),
            value=min(1, len(result.expansions)),
            key="expansion_step",
        )
        event = result.expansions[expansion_index - 1]
        first, second, third = st.columns(3)
        first.metric("g · bisherige Züge", event["g (bisherige Züge)"])
        second.metric("h · Heuristik", event["h (Heuristik)"])
        third.metric("f = g + h", event["f = g + h"])
        st.write(
            "Positionen: "
            + ", ".join(_position_label(region, position) for position in event["Zustand"])
        )
        heuristic, robot_rows, threshold_rows = heuristic_details(
            event["Zustand"],
            distances,
        )
        st.subheader("So wird die Heuristik h berechnet")
        st.markdown(
            "Für jeden Roboter werden die BFS-Distanzen zu allen Sheltern betrachtet. "
            "Anschließend steigt die Distanzschwelle, bis ein vollständiges Matching "
            "gefunden wird. Diese kleinste mögliche Schwelle ist `h`."
        )
        st.dataframe(
            [
                {
                    key: (
                        _format_distance(value)
                        if isinstance(value, int) and key != "Roboter"
                        else value
                    )
                    for key, value in row.items()
                }
                for row in robot_rows
            ],
            hide_index=True,
            width="stretch",
        )
        if heuristic < INF:
            st.caption(
                f"Startschwelle: {threshold_rows[0]['Schwelle']} · "
                f"kleinste vollständige Matching-Schwelle: **h = {heuristic}**"
            )
            st.dataframe(threshold_rows, hide_index=True, width="stretch")
        else:
            st.warning("Für diesen Zustand lässt sich kein vollständiges Shelter-Matching bilden.")
        if event["Ziel erreicht"]:
            st.success("Dieser Zustand ist das Ziel.")
        elif event["Nachfolger"]:
            st.caption("Die vier möglichen Richtungen und der jeweilige Suchstatus:")
            st.dataframe(event["Nachfolger"], hide_index=True, width="stretch")

    if result.solved:
        st.subheader("Kürzester Bewegungsplan")
        st.dataframe(
            [
                {
                    "Zug": index,
                    "Befehl": direction,
                    "Roboterpositionen": ", ".join(
                        _position_label(region, position)
                        for position in result.states[index]
                    ),
                }
                for index, direction in enumerate(result.directions, start=1)
            ],
            hide_index=True,
            width="stretch",
        )


def main() -> None:
    import streamlit as st  # pyright: ignore[reportMissingImports]

    st.set_page_config(page_title="Tag 10 – Warehouse Robots", page_icon="🤖", layout="wide")

    st.sidebar.header("Karte")
    map_text = st.sidebar.text_area(
        "Karte bearbeiten",
        value=DEFAULT_MAP,
        height=180,
        help="Zeichen: # Wand, . Weg, @ Roboter, S Shelter. Außenränder müssen Wände sein.",
    )
    expansion_limit = st.sidebar.slider(
        "Maximale A*-Expansionen",
        min_value=1_000,
        max_value=50_000,
        value=20_000,
        step=1_000,
    )

    @st.cache_data(show_spinner="Berechne Distanzen und Suchpfade …")
    def analyze(
        text: str,
        limit: int,
    ) -> tuple[
        Region,
        tuple[tuple[int, ...], ...],
        int,
        tuple[tuple[int, int, int], ...],
        tuple[dict[str, Any], ...],
        SearchResult,
    ]:
        region = parse_map(text)
        distances = distances_from_shelters(region)
        costs = cost_matrix(region, distances)
        total, assignments, trace = hungarian(costs)
        search = astar(region, distances, limit)
        return region, distances, total, assignments, trace, search

    try:
        region, distances, total, assignments, trace, search = analyze(
            map_text,
            expansion_limit,
        )
    except MapValidationError as error:
        st.error(str(error))
        st.info("Passe die Karte in der Seitenleiste an. Das Beispiel lässt sich jederzeit wiederherstellen.")
        return

    overview, part_one, part_two = st.tabs(
        ["Übersicht", "Teil 1 · Zuordnung", "Teil 2 · A*"]
    )
    with overview:
        _render_overview(st, region, total, search)
    with part_one:
        _render_part_one(st, region, distances, total, assignments, trace)
    with part_two:
        _render_part_two(st, region, distances, search)


if __name__ == "__main__":
    main()
