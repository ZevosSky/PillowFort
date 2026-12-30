"""Chapters 65 and 66, Who Owns It and Cleaning Up: authored figures.

@author Gary Yang
@brief Figures for 65-Who-Owns-It-Who-Copies-It.md and 66-Cleaning-Up.md
@copyright (C) Gary 2026
"""
from figure_kit import *


def one_height_two_writers():
    # Box 3 of the ring: 45 degrees round, 12 m out, 0.5 m up. Hop.lua of Chapter 64, called 100 times when frame 1 is drawn.
    calls, dt, speed, drag = 100, 1 / 60, 3, 10 * 0.05        # 10 pixels, 0.05 m each: the inspector's dragFloat3
    x, ground = 12 * math.cos(math.radians(45)), 0.5
    hops = [abs(math.sin(math.radians(45) + speed * dt * n)) for n in (calls - 1, calls, calls + 1)]
    three = "{:.3f}".format
    old_y, y_1, y_2 = (three(ground + hop) for hop in hops)
    x_1, x_2 = three(x), three(x + drag)
    y_drag = three(ground + hops[1] + drag)
    assert (x_1, x_2) == ("8.485", "8.985")
    assert (old_y, y_1, y_drag, y_2) == ("1.021", "0.977", "1.477", "0.933")
    assert (three(hops[1]), three(hops[2])) == ("0.477", "0.433")

    f = Figure("one-height-two-writers", 880, 362,
               "One frame while you drag Box 3, and the next one. For x, the script reads 8.485 and writes 8.485 back. The "
               "inspector adds 0.500, and the picture shows 8.985. In the next frame the script reads 8.985 and writes that "
               "back: x stays. For y, the script drops what it reads and writes self.ground, 0.500, plus the hop, 0.477: "
               "0.977. The inspector adds 0.500, and the picture shows 1.477. In the next frame the script drops 1.477 and "
               "writes 0.500 plus 0.433: 0.933. So y jumps back. self.ground lies in Lua and was copied from y only once, in "
               "start.",
               source="65-Who-Owns-It-Who-Copies-It.md, Checkpoint 1 (who writes y in a frame, in which order?)",
               parameters={"node": "Box 3", "callsOfUpdate": [calls, calls + 1], "framesPerSecond": 60, "drag": drag,
                           "x": [8.485, 8.985, 8.985], "y": [0.977, 1.477, 0.933], "selfGround": ground})
    script, first, inspector, second = (78, 128), (222, 60), (298, 100), (414, 144)
    again, third = (574, 128), (718, 138)
    for left, right, title in ((66, 540, "one frame: you drag"), (552, 868, "the next frame: the mouse rests")):
        f.rect(left, 12, right - left, 240, FILL, HAIR, 1.2, 10)
        f.text(left + 12, 29, title, 14, "italic", GRAY)

    def actor(left, w, title, note):
        f.rect(left, 44, w, 42, BLUE_FILL, BLUE, 1.4, 8)
        f.text(left + w / 2, 57, title, 13.5 if w < 138 else 12.5, "bold", anchor="middle")
        f.text(left + w / 2, 75, note, 13, fill=GRAY, anchor="middle")
    actor(*script, "Hop.lua", "step 2")
    actor(*inspector, "inspector", "step 3")
    actor(second[0], 116, "picture", "step 4")
    actor(*again, "Hop.lua", "step 2")
    actor(*third, "inspector, picture", "steps 3 and 4")

    def step(column, y, *rows):
        left, w = column
        f.rect(left, y - 25, w, 50, WHITE, BLUE, 1.3, 7)
        for row, line in zip(rows, (y - 10, y + 11)):
            f.text(left + w / 2, line, row, 13.5, anchor="middle")

    def value(column, y, number_text, wrong=False):
        left, w = column
        f.rect(left, y - 15, w, 30, WHITE if wrong else GOLD_FILL, RED if wrong else GOLD, 1.8 if wrong else 1.4, 6)
        f.text(left + w / 2, y, number_text, 14, "mono-bold", RED if wrong else INK, "middle")

    def lane(y, name, texts, numbers, wrong):
        f.text(38, y, name, 20, "mono-bold", anchor="middle")
        columns = (script, first, inspector, second, again, third)
        for (left, w), (right, _) in zip(columns, columns[1:]):
            f.arrow([(left + w + 2, y), (right - 2, y)], width=1.5, head=8)
        for column, rows in zip((script, inspector, again), texts):
            step(column, y, *rows)
        for column, text, bad in zip((first, second, third), numbers, (False, False, wrong)):
            value(column, y, text, bad)

    x_lane, y_lane = 124, 204
    lane(x_lane, "x", ((f"reads {x_1},", "writes it back"), (f"reads {x_1},", "adds 0.500"), (f"reads {x_2},", "writes it back")),
         (x_1, x_2, x_2), False)
    lane(y_lane, "y", ((f"drops {old_y},",), (f"reads {y_1},", "adds 0.500"), (f"drops {y_drag},",)),
         (y_1, y_drag, y_2), True)
    f.text(third[0] + third[1] / 2, x_lane + 28, "x stays", 14, "bold", anchor="middle")
    f.text(second[0] + 58, y_lane + 28, "for one frame", 13.5, fill=GRAY, anchor="middle")
    f.text(third[0] + third[1] / 2, y_lane + 28, "y jumps back", 14, "bold", RED, "middle")

    # What the script writes into y comes from below, out of its own table.
    bar, bar_h = 290, 32
    f.lines(38, bar + bar_h / 2 - 9, ["self,", "in Lua"], 13.5, "bold", anchor="middle", spacing=18)
    f.rect(script[0], bar, third[0] + third[1] - script[0], bar_h, TEAL_FILL, TEAL, 1.4, 7)
    f.text(script[0] + 14, bar + bar_h / 2, "self.ground = 0.500", 13.5, "mono-bold", TEAL)
    f.text(third[0] + third[1] - 14, bar + bar_h / 2, "copied from y once, in start. Nobody renews it", 13.5, anchor="end")
    for (left, w), hop in ((script, hops[1]), (again, hops[2])):
        sum_w = measure("0.500 + 0.000", 13.5, "mono")[0]
        begin = left + (w - sum_w) / 2
        copy = f.text(begin, y_lane + 11, "0.500", 13.5, "mono-bold", TEAL)
        f.text(begin + sum_w, y_lane + 11, f"+ {three(hop)}", 13.5, "mono", anchor="end")
        middle = (copy[0] + copy[2]) / 2
        f.arrow([(middle, bar - 1), (middle, y_lane + 26)], TEAL, 1.8, 10)
        f.text(middle + 12, 270, "writes the old copy plus the hop", 13.5, "italic", TEAL)
    f.text(78, 344, "Box 3, in metres. Each row is a drag of its own, 10 pixels to the right.", 13, "italic", GRAY)
    return f


def what_ends_with_the_level():
    # The moment: the ring has Hop.lua, Box 3 is picked, and Rock 1 flies to it. Then "The level again".
    solar = ["Sun", "PlanetOrbit", "Planet", "MoonOrbit", "Moon", "PlanetCamera"]
    nodes = 1 + len(solar) + 1 + 16 + 2 + 1       # Level, the solar system, Boxes, the ring, two groups, Rock 1
    scripts, lives = 2 + 16, 16
    meshes, materials, files = 4 + 3, 1 + 8, 3    # ground, sun, planet, moon, three boxes; the default and eight; Planet, Moon, Hop
    assert (nodes, scripts, meshes, materials) == (27, 18, 7, 9)

    f = Figure("what-ends-with-the-level", 880, 552,
               "The tree, and who has a name of something in it, in the order in which they find out that the level is gone. "
               "Level and all below it end together: 27 nodes. Then m_scripts asks, and lets 18 entries go. Their tables self "
               "in Lua go later, when the collector comes. m_lives asks, and lets 16 go. m_rocks asks, and lets Rock 1 go with "
               "its own mesh. The picked row keeps only an index, so EndThings tells it. The controlled camera is "
               "MainCamera, and stays. Then EndThings asks for m_level, finds nothing, and opens the next level. There "
               "groupNode asks for the two groups and makes new ones. Root, Ground, MainCamera, 7 meshes, 9 materials, the "
               "lenses and 3 files stay.",
               source="66-Cleaning-Up.md, Checkpoint 3 (Attempt CH66-level: what hangs on it, what does not?)",
               parameters={"nodes": nodes, "scripts": scripts, "lives": lives, "rocks": 1, "meshes": meshes,
                           "materials": materials, "files": files})
    kinds = {"goes": (BLUE, "goes with it"), "asks": (TEAL, "asks"), "ask": (TEAL, "ask"), "told": (GOLD_TEXT, "is told"),
             "later": (GRAY, "later")}
    colors = {1: BLUE, 2: TEAL, 3: TEAL, 4: TEAL, 5: GOLD_TEXT, 6: TEAL, 7: TEAL}

    def badge(x, y, n):
        f.circle(x, y, 9.5, colors[n])
        f.text(x, y, str(n), 12.5, "bold", WHITE, "middle")

    # The tree. What ends lies on the tinted ground; a number says who has a name of that row.
    rows = [(0, "Root", ()), (1, "Ground", ()), (1, "Level", (6,)), (2, "Sun", ()), (3, "PlanetOrbit", (2,)), (4, "Planet", ()),
            (5, "MoonOrbit", (2,)), (6, "Moon", ()), (5, "PlanetCamera", ()), (2, "Boxes", ()), (3, "Box 1, Box 2", (2, 3)),
            (3, "Box 3", (2, 3, 4, 5)), (3, "Box 4 … Box 16", (2, 3)), (2, "New boxes", (7,)), (2, "Rocks", (7,)),
            (3, "Rock 1", (4,)), (1, "MainCamera", (5,))]
    top, pitch, left, indent = 30, 25, 26, 17
    line = [top + i * pitch for i in range(len(rows))]
    level, last = 2, len(rows) - 2
    f.rect(14, line[level] - 13, 318, line[last] - line[level] + 26, BLUE_FILL, BLUE, 1.4, 9)
    badge(316, line[level + 1], 1)
    f.text(300, line[level + 1], f"{nodes} nodes", 13.5, "bold", BLUE, "end")
    for i, (depth, name, _) in enumerate(rows):       # a line down from each node to its last child
        children = [k for k in range(i + 1, len(rows)) if rows[k][0] == depth + 1
                    and all(rows[m][0] > depth for m in range(i + 1, k))]
        x = left + depth * indent + 5
        if children:
            f.line([(x, line[i] + 9), (x, line[children[-1]])], LINE, 1.2)
            for k in children:
                f.line([(x, line[k]), (x + indent - 8, line[k])], LINE, 1.2)
    for y, (depth, name, names) in zip(line, rows):
        ends = level <= rows.index((depth, name, names)) <= last
        f.text(left + depth * indent, y, name, 14, "bold" if name == "Level" else "regular", INK if ends else GRAY)
        for k, n in enumerate(names):
            badge(316 - (len(names) - 1 - k) * 23, y, n)

    # Who has a name, in the order of EndThings.
    x, right = 352, 866
    f.text(x, 20, "They find out in this order. The moment: the ring has Hop.lua,", 13.5, "italic", GRAY)
    f.text(x, 39, "Box 3 is picked, and Rock 1 is on its way to it.", 13.5, "italic", GRAY)
    holders = [(1, "the nodes", "", "RemoveNode walks down from Level", "goes"),
               (2, "m_scripts", f"{scripts} handles", "the entry goes, and gives the number of its self back", "asks"),
               (0, "tables self, in Lua", "a handle each: self.node", "nobody has their number now: the collector takes them", "later"),
               (3, "m_lives", f"{lives} handles", "the entry goes", "asks"),
               (4, "m_rocks", "2 handles: Rock 1, Box 3", "the entry goes, and the rock’s own mesh with it", "asks"),
               (5, "m_editor.selected", "an index", "now nobody is picked, before the place is used again", "told"),
               (5, "m_controlledCamera", "an index", "the same. But here it is MainCamera, and that one stays", "told"),
               (6, "m_level", "a handle", "finds nothing: only now OpenLevel makes the next one", "asks"),
               (7, "m_newBoxesNode, m_rocksNode", "handles", "in OpenLevel: groupNode finds nothing, and makes new ones", "ask")]
    y, h = 54, 41
    for n, who, keeps, how, kind in holders:
        inset = 0 if n else 30
        f.rect(x + inset, y, right - x - inset, h - 4, TEAL_FILL if not n else FILL, TEAL if not n else HAIR, 1.2, 7,
               None if n else "4 4")
        if n:
            badge(x + 16, y + (h - 4) / 2, n)
        name = f.text(x + 34 + inset / 3, y + 11, who, 13, "mono-bold" if who.startswith("m_") else "bold")
        if keeps:
            f.text(name[2] + 10, y + 11, keeps, 13, fill=GRAY)
        f.text(x + 34 + inset / 3, y + 27, how, 13)
        color, word = kinds[kind]
        f.text(right - 10, y + 11, word, 13.5, "bold", color, "end")
        y += h

    # What stays.
    base = 466
    title = f.text(20, base + 3, "What stays:", 14, "bold", INK)
    f.text(title[2] + 8, base + 3, "Root, Ground and MainCamera in the tree, and beside it:", 13.5, fill=GRAY)
    boxes = [(f"{meshes} meshes", "ground, sun, planet, moon, 3 boxes"), (f"{materials} materials", "the colors"),
             ("lenses", "in the scene’s list"), (f"{files} files", "Planet, Moon, Hop: functions, names")]
    widths, gap, at = (268, 120, 146, 294), 8, 14
    for (title, note), w in zip(boxes, widths):
        f.rect(at, base + 20, w, 52, GOLD_FILL, GOLD, 1.4, 8)
        f.text(at + w / 2, base + 36, title, 14, "bold", anchor="middle")
        f.text(at + w / 2, base + 56, note, 13, fill=GRAY, anchor="middle")
        at += w + gap
    return f


FIGURES = [one_height_two_writers, what_ends_with_the_level]
