"""Check every orientation and expose optimal row-major moves for the game tests."""

import json
from pathlib import Path


solutions = [
    [13],
    [11],
    [6, 21],
    [0, 16],
    [16, 18],
    [12, 13],
    [1, 15],
    [6, 22, 23],
    [0, 12, 16],
    [5, 11, 26],

    [8, 21, 32],
    [1, 12, 23],
    [16, 36, 39],
    [8, 21, 26],
    [7, 8, 25, 35],
    [2, 7, 10, 23],
    [0, 7, 12, 40],
    [10, 20, 22, 29],
    [25, 27, 40, 46],
    [2, 33, 41, 42],

    [4, 17, 19, 29],
    [4, 25, 27, 42],
    [14, 38, 43, 44],
    [2, 3, 16, 42, 46],
    [0, 3, 20, 23, 27],
    [1, 2, 9, 16, 40],
    [6, 8, 11, 20, 39, 41],
    [0, 1, 27, 37, 41, 59],
    [12, 18, 32, 34, 48, 49],
    [0, 5, 40, 41, 55, 58],

    [13, 19, 27, 31, 39, 53],
    [4, 10, 31, 38, 44, 61],
    [11, 22, 28, 30, 39, 49],
    [3, 5, 31, 33, 46, 59, 60],
    [3, 5, 10, 27, 28, 48, 51],
    [9, 23, 30, 32, 40, 46, 53],
    [1, 2, 18, 22, 23, 28, 40, 52],
    [13, 29, 38, 43, 50, 53, 69, 70],
    [4, 22, 31, 40, 44, 52, 66, 67],
    [13, 16, 27, 28, 40, 46, 49, 60, 62],
]


def trace(grid, source, toggled):
    """Follow the beam to the last receiver, a wall, an edge or a cycle."""
    row, column = source
    dr, dc = {">": (0, 1), "<": (0, -1), "^": (-1, 0), "v": (1, 0)}[grid[row][column]]
    seen = set()
    lit = set()
    mirrors = set()
    required = sum(line.count("x") for line in grid)
    width = len(grid[0])
    while True:
        row += dr
        column += dc
        if not (0 <= row < len(grid) and 0 <= column < width):
            return None
        tile = grid[row][column]
        state = row, column, dr, dc
        if tile == "#" or state in seen:
            return None
        seen.add(state)
        cell = row * width + column
        if tile == "x":
            lit.add(cell)
            if len(lit) == required:
                return mirrors, len(seen)
        if tile in "/\\":
            mirrors.add(cell)
            if (tile == "/") != (cell in toggled):
                dr, dc = -dc, -dr
            else:
                dr, dc = dc, dr


def check(level, grid, moves):
    width = len(grid[0])
    assert 5 <= width <= 10 and 4 <= len(grid) <= 8
    assert all(len(row) == width for row in grid)
    cells = "".join(grid)
    assert set(cells) <= set(".#><^vx/\\")
    sources = [i for i, tile in enumerate(cells) if tile in "><^v"]
    assert len(sources) == 1
    source = divmod(sources[0], width)
    mirrors = [i for i, tile in enumerate(cells) if tile in "/\\"]
    group = (level - 1) // 10
    assert (1, 7, 10, 13)[group] <= len(mirrors) <= (6, 10, 13, 14)[group]
    assert (1, 2, 2, 3)[group] <= cells.count("x") <= (2, 3, 3, 3)[group]
    assert len(moves) == len(set(moves)) and set(moves) <= set(mirrors)
    assert trace(grid, source, set()) is None
    answer = trace(grid, source, set(moves))
    assert answer is not None, f"Unsolved level {level}"
    used, distance = answer
    assert len(used) >= (1, 5, 7, 9)[group]

    # A different orientation off the illuminated path leaves the same solution.
    count = 0
    for mask in range(1 << len(mirrors)):
        turned = {cell for bit, cell in enumerate(mirrors) if mask & (1 << bit)}
        if trace(grid, source, turned):
            count += 1
            assert turned & used == set(moves), f"Alternate route on level {level}"
    assert count == 1 << (len(mirrors) - len(used))
    return len(moves), len(used), distance, 1 << len(mirrors)


def main():
    header = Path(__file__).resolve().parents[1] / "levels" / "mirror.hpp"
    boards = [json.loads(line.strip().rstrip(",")) for line in header.read_text().splitlines()
              if line.lstrip().startswith('"')]
    assert len(set(boards)) == len(boards) == len(solutions) == 40
    assert len(solutions[0]) == 1
    stats = [check(i, board.split("\n"), moves)
             for i, (board, moves) in enumerate(zip(boards, solutions), start=1)]
    turns, reflections, _, configurations = zip(*stats)
    assert list(turns) == sorted(turns)
    assert list(reflections) == sorted(reflections)
    for start in range(0, 40, 10):
        print(f"Levels {start + 1}-{start + 10}")
        for label, values in zip(("turns", "reflections", "distance"), zip(*stats[start:start + 10])):
            print(f"  {label}: {min(values)}-{max(values)} (mean {sum(values) / 10:.1f})")
    print(f"Verified 40 unique puzzles and {sum(configurations)} configurations")


if __name__ == "__main__":
    main()
