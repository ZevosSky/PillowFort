"""Chapter 64, A Script Moves A Node: authored figures.

@author Gary Yang
@brief Figures for 64-A-Script-Moves-A-Node.md and ScriptsOnManyNodes.md
@copyright (C) Gary 2026
"""
from figure_kit import *


def value_slots(f, x, bottom, w, values, slots=2, h=30):
    """One stack: slot 1 at the bottom, the last value on top, and dashed places where nothing lies."""
    for i in range(slots):
        y = bottom - (i + 1) * h
        filled = i < len(values)
        f.rect(x, y, w, h - 4, GOLD_FILL if filled else WHITE, GOLD if filled else LINE, 1.4, 6, None if filled else "4 4")
        if filled:
            f.text(x - 9, y + (h - 4) / 2, str(i + 1), 13, "bold", anchor="end")
            f.text(x + w / 2, y + (h - 4) / 2, values[i], 13, "mono", anchor="middle")


def one_call_on_the_stack():
    seconds = 1 / 60
    dt, angle = f"{seconds:.4f}", f"{2 * seconds:.4f}"
    assert (dt, angle) == ("0.0167", "0.0333")

    f = Figure("one-call-on-the-stack", 880, 394,
               "One call from C++ into Lua and out again. Before it, the stack of Update is empty. lua_getglobal puts "
               "the function update in place 1, and lua_pushnumber puts 0.0167 in place 2. lua_call takes both and runs "
               "update, where dt is 0.0167. Its line calls turn, and our function scriptTurn gets a fresh stack: "
               "“PlanetOrbit” in place 1 and 0.0333 in place 2. After its return 0 both are gone, with no answer. After "
               "lua_call the stack of Update is empty again.",
               source="64-A-Script-Moves-A-Node.md, Checkpoint 2 (one call on paper)",
               parameters={"framesPerSecond": 60, "dt": 0.0167, "angle": 0.0333, "valuesInUpdate": [0, 1, 2, 0],
                           "valuesInScriptTurn": [2, 0]})
    # Three lanes, from the outer call to the inner one. Each inner call lies within the span of the one that made it.
    lane_1, lane_2, lane_3 = 106, 198, 318      # where a stack of the lane stands (1 and 3), or its middle (2)
    for y, name, language in ((lane_1 - 32, "Update", "C++"), (lane_2, "update", "Lua"), (lane_3 - 32, "scriptTurn", "C++")):
        f.text(20, y - 10, name, 13.5, "mono-bold")
        f.text(20, y + 10, language, 13.5, fill=GRAY)
    for y in (146, 241):
        f.line([(20, y), (860, y)], HAIR, 1.2)

    call_x, call_w = 528, 250
    columns = [(140, 56, "before", "regular", [], "empty"),
               (234, 118, "lua_getglobal", "mono", ["update"], "1 value: a function"),
               (386, 118, "lua_pushnumber", "mono", ["update", dt], "2 values"),
               (804, 56, "after", "regular", [], "empty")]
    for x, w, title, font, values, note in columns:
        f.text(x + w / 2, 24, title, 13, font, INK if font == "mono" else GRAY, "middle")
        value_slots(f, x, lane_1, w, values)
        f.text(x + w / 2, lane_1 + 14, note, 13, fill=GRAY, anchor="middle")

    # Update waits in lua_call while everything below happens.
    f.text(call_x + call_w / 2, 24, "lua_call", 13, "mono", anchor="middle")
    f.rect(call_x, lane_1 - 60, call_w, 56, BLUE_FILL, BLUE, 1.4, 8)
    f.text(call_x + call_w / 2, lane_1 - 43, "lua_call(m_state, 1, 0)", 13, "mono", anchor="middle")
    f.text(call_x + call_w / 2, lane_1 - 21, "takes both, leaves nothing", 13.5, anchor="middle")
    f.text(call_x + call_w / 2, lane_1 + 14, "1 argument, 0 answers", 13, fill=GRAY, anchor="middle")

    f.rect(call_x, lane_2 - 28, call_w, 56, TEAL_FILL, TEAL, 1.4, 8)
    f.text(call_x + call_w / 2, lane_2 - 12, f"dt is {dt}", 13.5, anchor="middle")
    f.text(call_x + call_w / 2, lane_2 + 11, "turn(\"PlanetOrbit\", 2 * dt)", 13, "mono", anchor="middle")

    # The fresh stack, and who reads which place of it.
    stack_x, stack_w = call_x + 18, 120
    value_slots(f, stack_x, lane_3, stack_w, ["\"PlanetOrbit\"", angle])
    f.text(stack_x + stack_w / 2, lane_3 + 14, "2 values", 13, fill=GRAY, anchor="middle")
    for slot, reader in ((1, "luaL_checkstring(L, 1)"), (2, "luaL_checknumber(L, 2)")):
        y = lane_3 - slot * 30 + 13
        f.text(484, y, reader, 13, "mono", anchor="end")
        f.arrow([(526, y), (490, y)], GOLD, 1.6, 9)
    f.text(484, lane_3 + 14, "a fresh stack: it begins at 1 again", 13.5, "italic", GRAY, "end")
    end_x = call_x + call_w - 56
    value_slots(f, end_x, lane_3, 56, [])
    f.text(end_x + 28, lane_3 + 14, "empty", 13, fill=GRAY, anchor="middle")
    f.arrow([(stack_x + stack_w + 5, lane_3 - 32), (end_x - 5, lane_3 - 32)])
    f.text(end_x + 28, lane_3 + 34, "return 0;", 13, "mono", anchor="middle")

    # Down into the calls on the left of the span, up again on the right.
    inner, outer = call_x + 78, call_x + call_w - 28
    for top, bottom in ((lane_1 + 27, lane_2 - 30), (lane_2 + 30, lane_3 - 62)):
        f.arrow([(inner, top), (inner, bottom)], BLUE, 1.8, 10)
        f.arrow([(outer, bottom), (outer, top)], BLUE, 1.8, 10)
    f.arrow([(20, 367), (860, 367)], LINE)
    f.text(440, 381, "time", 13, fill=GRAY, anchor="middle")
    return f


def one_file_many_scripts():
    # Lua's registry gives the next free number (lauxlib.c, luaL_ref). 1 to 3 are its own (lua.h, LUA_RIDX_LAST).
    # A fresh start: Planet.lua and Moon.lua are read (no start: no number), get a self each, and then Hop.lua comes.
    following = iter(range(4, 100))
    _planet, _moon, _planet_self, _moon_self = (next(following) for _ in range(4))
    start, update = next(following), next(following)
    selves = [next(following) for _ in range(16)]
    assert (start, update, selves[:3], selves[-1]) == (8, 9, [10, 11, 12], 25)
    first_place = 1 + 7 + 1                      # the root, seven nodes, "Boxes": as in Chapter 63's drawing
    assert first_place + 2 == 11
    times = [math.atan2(12 * math.sin(math.radians(22.5 * i)), 12 * math.cos(math.radians(22.5 * i))) for i in range(3)]
    times = [f"{t:.2f}" for t in times]
    assert times == ["0.00", "0.39", "0.79"]

    f = Figure("one-file-many-scripts", 880, 508,
               "One file and three of its sixteen scripts. Above, once for the file: its entry in m_files keeps the numbers "
               "8 and 9. Under them Lua’s registry keeps the functions start and update, which stand among the file’s "
               "names beside height = 1.0. A save that Lua accepts replaces the names, both functions and both numbers. "
               "Below, once for each node: three entries of m_scripts keep a handle and the numbers 10, 11 and 12. Under "
               "each, the registry keeps a table self of its own, with node, ground and time. Its node is the handle of "
               "Box 1, Box 2 or Box 3 in the scene. A save leaves all of this alone.",
               source="ScriptsOnManyNodes.md, Checkpoint 5 (Attempt CH64-self: what belongs to the file, what to the node?)",
               parameters={"registryNumbers": {"start": start, "update": update, "self": selves[:3]},
                           "places": [first_place + i for i in range(3)], "ground": 0.5, "time": [0.0, 0.39, 0.79]})
    list_x, list_w = 24, 184
    number_x, number_w = 262, 62
    table_x, table_w = 384, 254
    node_x, node_w = 716, 140

    for x, w, title, note in ((list_x, list_w, "C++", "the host’s two lists"),
                              (number_x, number_w, "Lua’s registry", "number: value"),
                              (table_x, table_w, "Lua", "what is kept there"), (node_x, node_w, "C++", "the scene")):
        f.text(x + w / 2, 20, title, 14.5, "bold", anchor="middle")
        f.text(x + w / 2, 39, note, 13, fill=GRAY, anchor="middle")

    # The file: what a save replaces lies on the tinted band.
    band, band_h = 56, 132
    f.rect(12, band, 856, band_h, "#fdf7ea", GOLD_SOFT, 1.2, 10)
    f.text(24, band + 17, "once, for the file", 14, "italic", GOLD_TEXT)
    top = band + 32
    rows = [top + 19 + i * 23 for i in range(3)]
    f.rect(list_x, top, list_w, 86, BLUE_FILL, BLUE, 1.4, 8)
    f.text(list_x + 12, rows[0], "m_files[2]", 13.5, "mono-bold")
    f.text(list_x + list_w - 12, rows[0], "Hop.lua", 13.5, anchor="end")
    f.rect(table_x, top, table_w, 86, TEAL_FILL, TEAL, 1.4, 8)
    f.text(table_x + 12, rows[0], "height = 1.0", 13, "mono")
    f.text(table_x + table_w - 12, rows[0], "the file’s names", 13.5, "italic", TEAL, "end")
    for y, name, ref in ((rows[1], "start", start), (rows[2], "update", update)):
        f.text(list_x + 12, y, f"{name} = {ref}", 13, "mono")
        f.rect(number_x, y - 10.5, number_w, 21, WHITE, TEAL, 1.3, 4)
        f.text(number_x + number_w / 2, y, str(ref), 13.5, "mono-bold", anchor="middle")
        f.text(table_x + 12, y, f"{name} = a function", 13, "mono")
        f.arrow([(list_x + list_w + 4, y), (number_x - 4, y)], width=1.5, head=9)
        f.arrow([(number_x + number_w + 4, y), (table_x - 4, y)], width=1.5, head=9)
    f.text(node_x - 52, rows[0], "A save replaces", 14, "bold", GOLD_TEXT)
    f.lines(node_x - 52, rows[0] + 21, ["the names, both functions", "and both numbers, if Lua", "accepts the new text."], 13.5,
            fill=GOLD_TEXT, spacing=19)

    # The scripts: one row each, and nothing of it is touched by a save.
    f.text(24, 210, "once for each node: here three of the sixteen boxes, as start has left them", 14, "italic", GRAY)
    f.text(856, 210, "A save leaves all this alone", 14, "bold", anchor="end")
    row_h, pitch = 74, 84
    for i, (ref, seconds) in enumerate(zip(selves, times)):
        y = 226 + i * pitch
        lines = [y + 15 + k * 22 for k in range(3)]
        handle = f"{{{first_place + i}, 0}}"
        f.rect(list_x, y, list_w, row_h, BLUE_FILL, BLUE, 1.4, 8)
        f.text(list_x + 12, lines[0], f"m_scripts[{2 + i}]", 13.5, "mono-bold")
        f.text(list_x + 12, lines[1], "file = 2", 13, "mono")
        f.text(list_x + list_w - 12, lines[1], f"self = {ref}", 13, "mono", anchor="end")
        f.rect(number_x, lines[1] - 10.5, number_w, 21, WHITE, TEAL, 1.3, 4)
        f.text(number_x + number_w / 2, lines[1], str(ref), 13.5, "mono-bold", anchor="middle")
        f.arrow([(list_x + list_w + 4, lines[1]), (number_x - 4, lines[1])], width=1.5, head=9)
        f.arrow([(number_x + number_w + 4, lines[1]), (table_x - 4, lines[1])], width=1.5, head=9)
        f.rect(table_x, y, table_w, row_h, TEAL_FILL, TEAL, 1.4, 8)
        f.text(table_x + table_w - 12, lines[0], "self", 13.5, "italic", TEAL, "end")
        f.text(table_x + 12, lines[1], "ground = 0.5", 13, "mono")
        f.text(table_x + 12, lines[2], f"time = {seconds}", 13, "mono")
        for x, line in ((list_x, lines[2]), (table_x, lines[0])):      # the same handle, kept twice
            name = f.text(x + 12, line, "node = ", 13, "mono")
            f.text(name[2] + 9, line, handle, 13, "mono", BLUE)
        f.arrow([(table_x + table_w + 4, lines[0]), (node_x - 4, lines[0])], BLUE, 1.5, 9)
        f.rect(node_x, y, node_w, row_h, FILL, LINE, 1.4, 8)
        f.text(node_x + node_w / 2, y + 25, f"Box {i + 1}", 15, "bold", anchor="middle")
        f.text(node_x + node_w / 2, y + 50, f"place {first_place + i}", 13.5, fill=GRAY, anchor="middle")
    f.text(440, 226 + 3 * pitch + 10, f"… and so on, to Box 16 with number {selves[-1]}", 13.5, "italic", GRAY, "middle")
    return f


FIGURES = [one_call_on_the_stack, one_file_many_scripts]
