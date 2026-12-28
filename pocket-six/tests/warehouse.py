"""Replay one solution per warehouse using only the Python standard library."""

import ast
from pathlib import Path


solutions = [
    "RR",
    "DD",
    "LULULLDDRDRUU",
    "RURDDULLDDRR",
    "LUURDDRUU",
    "LDURDLDURD",
    "DLLULULLDDRRDRUULDLD",
    "UURRDRRLLUURDLDRUURRDDUULLDDR",
    "LULDUULLDDRRURURRDDLDLLUURDLLDRRURD",
    "LULUURDRURDLLLDRURDRRDRULLLLDRRR",
    "RDDRDLRDRRUUDDLLUUURRDRU",
    "LDLLLDDRDRUUURULDDDRDRRUULLDLUU",
    "RRDDURRDDLDLLLUUUDRRUULLRRDDDULLDDRR",
    "LLDLLDDRRUDLLUURRRRDRU",
    "LLULLUURRURDLDDDRRUURLDDLLUURRLUURRDRDDUULULLDDRRURD",
    "LULLDLURULDDDDRUUURRDDLLDLUUU",
    "RDDRRURUULULLRDRRDDLLRRUULLDLLDDRUDRRURUULLDLDLURRDD",
    "URLDDDRRURRUUULDRDDLLDLLUURURRLLLDDDRRURRUUDDLUDLDLLUURURRDDLLULDD",
    "LDDDLDLLUUURLDDDRRURUUURRDDLLDLDLLUUURRLLDDDRRURRURUULLDLLLDDDRRUUDRRURUULLDDLDDLLUUURRDRRRUULLDLDDRLUURURRDDD",
    "RDDDLLULURDDRRUURLDDLLUURLDDRRURURLDLDLLUURURURRDRDDUULULLLDDLDDRRURURUULLLDDRRLUURRDRDULULLDDRR",
    "LLUUULURRLDDDDRUDRRUULLDLUULURDDRRRDDRUUURUL",
    "URRDRDRRUULDLLULLDDDRLDDRRURUUDDLDLLUUUUURRDRRLDDDRRUUULLDRLULULLDDRDRDRUUDLLLUUURRDRR",
    "UURULDDRRLDDRRRUUULDDULLLDLLDDRULURRURRRDDLLULURRR",
    "UUULLULLDRRRURDDRDDLLLUUDRDRRUULULULLDRRURRDDLULLLLDRURRRRDDDLLLUUURRDDRDL",
    "LLDRURRDRLULLDRURRDRRLLULLDRRRLUURRRDDUULLLDLDDLDLUURULDLURRRRURRRDDDLDLLUURR",
    "LDDRRDDLDLLULLUURURLDLDDRRDRRULLRRRUULLDURRUULLDDRRDDLDLLULRDRRRUUULLULLDLDDRRRRLLLLUURURRDDLDRDRRUUULLDDR",
    "LLUURUULLDRRURDDLLDLLDLULUURRRURRDDLURULDLURULDDLLDD",
    "LLUUDDRRUULULLLDDRRURULLRRDRDDRULDLLDLDRRR",
    "RUUURLDDDLLUUULLDDRDRRRURRLLDLLLULUURRDDLDRRDRRRRUULLLULRDRRRDDLLLLULLULUURRDRRDRRRULDLLULLDURRDRRRDDLLLLULULDRUURRDDLDRRR",
    "URRDRURDLDRRLUURRDDLLLULULLDDDRLUUURRRRDDRDDLLUURUULLDRURDLDRLULULLDDRDRLLUUURRRRRRDDDUUULLDDRDDLLDLLLUUDDRRRURRUULLDD",
    "RUULLULLLDDRRURULLRDDLLDDRDRRUURRDRDRUUUUDLLDLLDDRRR",
    "ULLULDRRRRURRDDDLLUURLDDRRUULLLLDDLLDDRRURRUULLULLDDUURRRRDDDLLUURULLRDDLLUUDDDURRURRDRRD",
    "RRDDDRRRDRUUULLDDDDLURUUULLDDRRRDRUULLULLDLLLDDRRRRDRULURRDRU",
    "UUDLLULULLDDDRRULDLUUUURDRDRDLLRUULLDDRRRRRDRRUUUULULLDDRRURDDD",
    "LDURRDDRRDDLLLULRDRRRUULLUULLDDUURRDRRDDDLLLDLLUURUUURRDDDUUULLDDDRDRRLLULUUURRDDDLDRUURRRRDDLDLUUDRRUUUULLDLDRRLDDRRUULLLLDDRLUURRDDLDR",
    "LLULLULLDRRRLLLDDRRDRRDRRUULULDRRUUULLDDULLLLDDDURRUURRDRRDDDLUURUUULLDDRDRULLULLDDDRRLLUUURRDDRRDDLURUULLDRLUULLDDDRRURDLDR",
    "UURRRURLDLLLDDRRURULLRDDLLLULUURRDDLDDDRRRUUURULLRDDDDLLLUUULUURRDRRDDLLRRUULLDLDDUURURRDDLLULDRRRDRRDRULLLDLLLRRRUULLLD",
    "DLLRRDRRDDDLLURLLLUUURRDDUULLDDDDLLUUUURRRLDDLRUULLDDDURRDRRUURRRUULLLDDULLDDDRRDRRUURUUULLLDDRRDRULDDDLLURLLLUUURRDDUULLDDDRRDRRUUDDLLUUURRLLDDRLUURRDD",
    "UURRDULLDDRRURRRDDLLULURRLDDRRDDRRUUUUULLDDDLLULLLDDRRLLUURRRURRURRDDDDDLLLLULLLUURRRURRDRLUURRDDLLULLLDLLDDRRRUULURRLDDRRURRUULLDLLDDDDRRRRUUUDDDLLLLUURRDRDRULLULLUURRDDLLDDRRRLLLUURRD",
    "LUULLDRRRDRULLLDDLLDDLLUURUURRRRURDLDRLLULLLDDRLUURRRRRDDRDLUUURDLDDLDLUUURUULLDRRRLLLLLDDRRLLUURRRRRDDDLLUURUULLDRRURDLDR",
]


def load_boards():
    header = Path(__file__).resolve().parents[1] / "levels" / "warehouse.hpp"
    source = header.read_text(encoding="utf-8")
    body = source.split("warehouses{", 1)[1].split("};", 1)[0]
    return [ast.literal_eval(item.strip()) for item in body.split(",") if item.strip()]


def replay(board, solution):
    rows = board.split("\n")
    width, height = len(rows[0]), len(rows)
    assert 6 <= width <= 10 and 5 <= height <= 8
    assert all(len(row) == width for row in rows)
    assert rows[0] == rows[-1] == "#" * width
    assert all(row[0] == row[-1] == "#" for row in rows)
    cells = "".join(rows)
    assert set(cells) <= set("# .$@*+")

    floor = {i for i, cell in enumerate(cells) if cell != "#"}
    goals = {i for i, cell in enumerate(cells) if cell in ".*+"}
    boxes = {i for i, cell in enumerate(cells) if cell in "$*"}
    player, = [i for i, cell in enumerate(cells) if cell in "@+"]
    assert 1 <= len(boxes) == len(goals) <= 4
    assert boxes != goals

    offsets = {"U": -width, "D": width, "L": -1, "R": 1}
    reached = {player}
    pending = [player]
    while pending:
        cell = pending.pop()
        for delta in offsets.values():
            neighbor = cell + delta
            if neighbor in floor and neighbor not in reached:
                pending.append(neighbor)
                reached.add(neighbor)
    assert floor == reached, "Isolated floor tiles"

    pushes = 0
    for step, move in enumerate(solution, 1):
        delta = offsets[move]
        dest = player + delta
        assert dest in floor, f"Walk into wall at step {step}"
        if dest in boxes:
            target = dest + delta
            assert target in floor and target not in boxes, f"Blocked push at step {step}"
            boxes.remove(dest)
            boxes.add(target)
            pushes += 1
        player = dest
        if boxes == goals:
            assert step == len(solution), "Extra moves after completion"
    assert boxes == goals, "Unfilled targets"
    return pushes


def main():
    boards = load_boards()
    assert len(boards) == len(set(boards)) == len(solutions) == 40
    for number, (board, solution) in enumerate(zip(boards, solutions), 1):
        try:
            pushes = replay(board, solution)
        except (AssertionError, KeyError, ValueError) as error:
            raise AssertionError(f"Warehouse {number}: {error}\n{board}") from error
        print(f"{number:02}  {len(solution):3} moves  {pushes:2} pushes")
    print("Solved all 40 warehouses.")


if __name__ == "__main__":
    main()
