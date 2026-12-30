"""Chapter 63, Things That End: authored figures.

@author Gary Yang
@brief Figures for 63-Things-That-End.md and ThingsThatEndOnTheCard.md
@copyright (C) Gary 2026
"""
from figure_kit import *


def one_place_used_again():
    # Box 3's place in the Scene graph demo: the root, seven nodes, "Boxes", and Box 1 and Box 2 come before it.
    place = 1 + 7 + 1 + 2
    assert place == 11

    f = Figure("one-place-used-again", 880, 316,
               "One place in the list of nodes, at three moments. First Box 3 is in place 11, with generation 0. "
               "RemoveNode leaves the place empty, with generation 1. Then AddNode puts New box 1 there, and the "
               "generation stays 1. The index 11, kept since Box 3 was there, finds Box 3, then nobody, then New box 1, "
               "which is not the same one. The handle of place 11 and generation 0 finds Box 3, and after that nothing.",
               source="63-Things-That-End.md, section 4 (Attempt CH63-find: ask for the same one)",
               parameters={"place": place, "generations": [0, 1, 1]})
    w, gap = 164, 88   # the last box ends where the rule does
    xs = [192 + i * (w + gap) for i in range(3)]
    top, h = 46, 76
    states = [("Box 3", "bold", INK, 0, BLUE_FILL, BLUE, None),
              ("empty", "italic", GRAY, 1, WHITE, LINE, "5 5"),
              ("New box 1", "bold", INK, 1, GOLD_FILL, GOLD, None)]
    for x, (name, font, ink, generation, fill, stroke, dash) in zip(xs, states):
        f.text(x + w / 2, top - 16, f"place {place}", 14, fill=GRAY, anchor="middle")
        f.rect(x, top, w, h, fill, stroke, 1.5, 10, dash)
        f.text(x + w / 2, top + 25, name, 16, font, ink, "middle")
        f.text(x + w / 2, top + 52, f"generation {generation}", 14, anchor="middle")
    for x, function in zip(xs, ("RemoveNode", "AddNode")):
        f.arrow([(x + w + 4, top + h / 2), (x + w + gap - 4, top + h / 2)])
        f.text(x + w + gap / 2, top + h / 2 - 16, function, 12.5, "mono", GRAY, "middle")

    f.line([(24, 146), (860, 146)], HAIR, 1.2)
    f.text(24, 166, "Two names, both kept since Box 3 was there:", 13.5, "italic", GRAY)
    rows = [("an index", str(place), "Is somebody there?",
             [("yes: Box 3", "", False), ("no", "", False), ("yes: New box 1", "not the same one", True)]),
            ("a handle", f"{{{place}, 0}}", "Is it still the same?",
             [("yes: Box 3", "0 is 0", False), ("no", "nobody is there", False), ("no", "0 is not 1", False)])]
    for y, (title, value, question, cells) in zip((210, 272), rows):
        name = f.text(24, y - 11, title, 15, "bold")
        f.text(name[2] + 10, y - 11, value, 14, "mono")
        f.text(24, y + 12, question, 13.5, "italic", GRAY)
        for x, (answer, note, wrong) in zip(xs, cells):
            f.rect(x, y - 25, w, 50, WHITE if wrong else FILL, RED if wrong else HAIR, 1.8 if wrong else 1.2, 8)
            ink = RED if wrong else INK
            f.text(x + w / 2, y - 10 if note else y, answer, 15, "bold" if wrong else "regular", ink, "middle")
            if note:
                f.text(x + w / 2, y + 12, note, 13, fill=RED if wrong else GRAY, anchor="middle")
    return f


def a_buffer_between_its_two_ends():
    f = Figure("a-buffer-between-its-two-ends", 880, 400,
               "Time line of frames 10 to 12 with two frames in flight. In Update of frame 10 the rock hits, and its "
               "buffers are handed to Later, while the graphics card runs frame 8. Frames 8 and 9 may read them. After "
               "the wait for the fence of frame 8, Collect moves them to the list of slot 0. After the wait for the "
               "fence of frame 9, in frame 11, no frame reads them any more, but Collect looks only at the list of "
               "slot 1. After the wait for the fence of frame 10, in frame 12, Collect empties the list of slot 0 and "
               "destroys them.",
               source="ThingsThatEndOnTheCard.md, section 6 (Attempt CH63-queue: when may a buffer go?)",
               parameters={"framesInFlight": 2, "handedInDuringFrame": 10, "destroyedInFrame": 12})
    slots, hit = 2, 10
    x0, inset, gap = 106, 6, 4
    steps = [("Update", 64), ("wait", 40), ("Collect", 62), ("record", 58)]
    frame_w = sum(w for _, w in steps) + 3 * gap + 2 * inset
    pitch = frame_w + gap
    waited = inset + 64 + gap + 40            # where a frame's wait ends, from its left edge
    collect = waited + gap + 62 / 2           # the middle of its Collect

    # Lanes: the graphics card, the CPU, and where the buffers are.
    gpu_y, gpu_h = 20, 46
    cpu_y, cpu_h = 114, 72
    lane_y, lane_h = 254, 34
    f.lines(90, gpu_y + gpu_h / 2 - 9, ["graphics", "card"], 14, "bold", anchor="end", spacing=18)
    f.text(90, cpu_y + cpu_h / 2, "CPU", 15, "bold", anchor="end")
    f.lines(90, lane_y + lane_h / 2 - 9, ["the rock’s", "buffers"], 14, "bold", anchor="end", spacing=18)

    # Each frame's fence is what the CPU waits for `slots` frames later, so a frame on the card ends where that wait does.
    left = x0
    for i in range(slots + 2):
        frame = hit - slots + i
        right = x0 + i * pitch + waited if i <= slots else x0 + slots * pitch + frame_w + 3
        reads = frame < hit
        f.rect(left, gpu_y, right - left - 3, gpu_h, GOLD_SOFT if reads else WHITE, GOLD if reads else LINE, 1.4, 7)
        middle = (left + right - 3) / 2
        f.text(middle, gpu_y + 15, f"frame {frame}", 14, "bold", INK if reads else GRAY, "middle")
        f.text(middle, gpu_y + 33, "may read them" if reads else "does not read them", 12.5, fill=INK if reads else GRAY,
               anchor="middle")
        left = right

    looks = {"Update": (BLUE, BLUE, WHITE, "bold", None), "wait": (WHITE, LINE, GRAY, "italic", "4 4"),
             "Collect": (TEAL, TEAL, WHITE, "bold", None), "record": (BLUE, BLUE, WHITE, "bold", None)}
    for i in range(slots + 1):
        frame, left = hit + i, x0 + i * pitch
        f.rect(left, cpu_y, frame_w, cpu_h, FILL, LINE, 1.2, 9)
        f.text(left + 10, cpu_y + 16, f"frame {frame}", 14, "bold")
        f.text(left + frame_w - 10, cpu_y + 16, f"slot {frame % slots}", 14, fill=GRAY, anchor="end")
        x = left + inset
        for title, w in steps:
            fill, stroke, ink, font, dash = looks[title]
            f.rect(x, cpu_y + 30, w, 34, fill, stroke, 1.3, 6, dash)
            f.text(x + w / 2, cpu_y + 47, title, 13.5, font, ink, "middle")
            x += w + gap
        fence = left + waited
        f.arrow([(fence, gpu_y + gpu_h + 2), (fence, cpu_y + 30)], TEAL, 1.8, 10)
        f.text(fence + 10, (gpu_y + gpu_h + cpu_y) / 2, f"fence of frame {frame - slots}", 13.5, "italic", TEAL)

    given_up = x0 + inset + 64 / 2
    moved, unread, gone = x0 + collect, x0 + pitch + waited + gap / 2, x0 + slots * pitch + collect
    f.rect(given_up, lane_y, moved - given_up, lane_h, TEAL_FILL, TEAL, 1.4, 6)
    f.text((given_up + moved) / 2, lane_y + lane_h / 2, "m_new", 13.5, "mono", anchor="middle")
    f.rect(moved, lane_y, gone - moved, lane_h, TEAL_FILL, TEAL, 1.4, 6)
    f.text((moved + gone) / 2, lane_y + lane_h / 2, "m_waiting[0]", 13.5, "mono", anchor="middle")

    # What reaches down into that lane.
    note_y = (cpu_y + cpu_h + lane_y) / 2
    for x, words, font in ((given_up, ["the rock hits:", "Later"], "mono"),
                           (moved, ["moves them to", "slot 0’s list"], "regular"), (gone, ["destroys", "them"], "regular")):
        f.arrow([(x, cpu_y + cpu_h - 6), (x, lane_y - 1)], TEAL, 1.8, 10)
        f.text(x + 10, note_y - 9, words[0], 13.5)
        f.text(x + 10, note_y + 9, words[1], 13.5, font)
    other = x0 + pitch + collect   # frame 11's Collect reaches only the other slot's list, so its line stops short
    f.line([(other, cpu_y + cpu_h - 6), (other, note_y - 19)], LINE, 1.6)
    f.lines(other, note_y - 7, ["looks only at", "slot 1’s list"], 13.5, "italic", GRAY, "middle", 18)

    rule = lane_y + lane_h + 22
    for left, right, color, words in ((given_up, unread - 4, GOLD, ["a frame may still read them"]),
                                      (unread + 4, gone, LINE, ["nobody reads them any more:", "they wait for slot 0’s turn"])):
        f.line([(left, rule - 7), (left, rule), (right, rule), (right, rule - 7)], color, 1.6)
        f.lines((left + right) / 2, rule + 18, words, 14, fill=GOLD_TEXT if color == GOLD else GRAY, anchor="middle",
                spacing=19)
    f.arrow([(x0, 366), (x0 + slots * pitch + frame_w, 366)], LINE)
    f.text(x0 + (slots * pitch + frame_w) / 2, 382, "time", 13.5, fill=GRAY, anchor="middle")
    return f


FIGURES = [one_place_used_again, a_buffer_between_its_two_ends]
