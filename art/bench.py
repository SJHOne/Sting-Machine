"""The tape bench: a shelf of pegs, a dark glass, two loop decks and aluminium panels. Original work, of no maker's design.
Spools, tape and sliding pulleys are apart, since they move. blender -b --factory-startup -P art/bench.py -- output_folder [quick]"""
import os, sys; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from tools import *
import random
# The window's own measure: 1100 x 866, y downwards. A unit here is 100 of those. plugin/Editor.cpp uses the same places.
W, H = 1100, 866
X = lambda x: (x - W / 2) / 100
Y = lambda y: (H / 2 - y) / 100
at = lambda x, y, z=0: (X(x), Y(y), z)
def box(x, y, w, h, r=2): return rounded(X(x), Y(y + h), X(x + w), Y(y), r / 100)
def ring(x, y, r, n=96): return [(X(x) + a, Y(y) + b) for a, b in circle(r / 100, n)]
SIDES = (12, 554)

def wood(name, dark, light, scale, coat=0, rough=.4):
    m = material(name, light, rough, coat=coat); t = m.node_tree; b = next(n for n in t.nodes if n.type == "BSDF_PRINCIPLED"); c = t.nodes.new("ShaderNodeTexCoord")
    q = t.nodes.new("ShaderNodeMapping"); q.inputs["Scale"].default_value = (*scale, 1); t.links.new(c.outputs["Object"], q.inputs["Vector"])
    v = t.nodes.new("ShaderNodeTexNoise"); v.inputs["Scale"].default_value = 2.2; v.inputs["Detail"].default_value = 8; v.inputs["Distortion"].default_value = .8; t.links.new(q.outputs[0], v.inputs["Vector"])
    r = t.nodes.new("ShaderNodeValToRGB"); e = r.color_ramp.elements; e[0].position = .32; e[0].color = (*dark, 1); e[1].position = .7; e[1].color = (*light, 1); t.links.new(v.outputs[0], r.inputs[0]); t.links.new(r.outputs[0], b.inputs["Base Color"]); b.inputs["Specular IOR Level"].default_value = .25; return m

def peg(mat, where, high=.36): lathe("peg", [(.055, 0, 0), (.055, .02, 0), (.028, .03, 0), (.028, high - .06, 0), (.05, high - .04, 0), (.05, high - .015, 0), (.035, high, 0), (.004, high + .002, 0)], mat, where, 48)

def pulley(mat, dark, slot, where, r=.22):
    lathe("pulley", [(r, 0, 0), (r, .05, 0), (r * .93, .07, 0), (r * .93, .15, 0), (r, .17, 0), (r, .2, 0), (r * .94, .215, 0), (r * .6, .215, 0), (r * .56, .19, 0), (r * .3, .19, 0), (r * .27, .24, 0), (r * .1, .25, 0), (.004, .25, 0)], mat, where, 96)
    for k in range(3): a = TAU * k / 3 + .4; pin(r * .1, .012, dark, (where[0] + r * .44 * math.cos(a), where[1] + r * .44 * math.sin(a), where[2] + .185), .3)
    o = block((r * .4, .02, .012), (where[0], where[1], where[2] + .25), slot, .002); o.rotation_euler.z = .6

def scene(samples):
    reset(W / 100, H / 100, W * 2, samples); rnd = random.Random(1970)
    case = wood("case", (.045, .016, .009), (.12, .042, .022), (.45, 5), .2, .35); board = worn(wood("board", (.105, .06, .03), (.24, .145, .075), (.35, 5.5), 0, .55), .2, 1.2, .72); alu = worn(material("alu", ALU, .34, 1, grain=(1.4, 60)), .14, 1.6, .82); deck = worn(material("deck", (.155, .175, .17), .45, .2), .2, 2.0, .75)
    brass = worn(material("brass", (.62, .43, .17), .26, 1), .2, 4, .6); steel = material("steel", (.62, .63, .64), .2, 1); slot = material("slot", (.008, .007, .006), .8); rubber = material("rubber", (.018, .017, .016), .75); ivory = worn(material("ivory", (.78, .70, .52), .35, coat=.3), .15, 2, .86); mu = worn(material("mu", (.56, .56, .54), .28, 1), .2, 6, .7); glass = material("glass", (.007, .0065, .006), .22, coat=.4)
    def screw(x, y, z, r=.045, mat=None):
        lathe("cup", [(r * 1.25, z - .002, 0), (r * 1.2, z + .012, 0), (r, z + .02, 0), (r * .8, z + .034, 0), (.004, z + .04, 0)], mat or steel, at(x, y), 48); o = block((r * 1.7, r * .24, .016), at(x, y, z + .036), slot, .002); o.rotation_euler.z = rnd.uniform(0, 3)
    def frame(x, y, w, h, z, r=3, m=2, inside=None): flat("frame", [box(x - m, y - m, w + 2 * m, h + 2 * m, r + m), box(x, y, w, h, r)], z + .012, .03, .008, brass); flat("dark", [box(x, y, w, h, r)], z + .002, .006, .001, inside or slot)
    # Above, a strip with the names. Under it the shelf's back board, with a lip under each row. Then the case.
    block((11.4, .43, .5), at(550, 21, .05), case, .04); block((11.4, 1.74, .2), at(550, 130, -.12), board, .01); block((11.4, 6.52, .5), at(550, 541.5, 0), case, .04)
    for y in (131.5, 212): block((11.4, .055, .26), at(550, y, .08), case, .02)
    for row in range(2):
        for k in range(8): peg(brass, at(12 + 135 * k + 25, 87 + 82 * row, -.02))
    F = .25; frame(14, 226, 1072, 186, F + .03, 4, 4, glass)
    for x in SIDES:
        flat("deck", [box(x, 424, 534, 112, 3)], F + .03, .06, .012, deck); flat("panel", [box(x, 544, 534, 206, 3)], F + .03, .06, .012, alu)
        for a, b, w, h in ((x, 424, 534, 112), (x, 544, 534, 206)):
            for u in (a + 9, a + w - 9):
                for v in (b + 9, b + h - 9): screw(u, v, F + .06)
        T = F + .06
        for y in (450, 490): frame(x + 24, y, 126, 32, T, 2, 2)                                      # where the labels of loops A and B go
        frame(x + 372, 476, 136, 8, T, 4, 2)                                                         # the rail of the sliding pulley
        pulley(steel, slot, slot, at(x + 186, 480, T))
        for k, dx in enumerate((232, 272, 312)):                                                     # erase, record, playback: covers with a face to the tape
            block((.27, .30, .24), at(x + dx, 479, T + .12), mu, .035); block((.13, .05, .2), at(x + dx, 462.5, T + .11), steel, .015); block((.012, .02, .205), at(x + dx, 460.6, T + .11), slot, .001)
            pin(.022, .02, slot, at(x + dx, 484, T + .235), .4)
        pin(.045, .3, steel, at(x + 346, 462.5, T), .3)                                              # capstan inside, rubber roller outside
        lathe("roller", [(.105, 0, 0), (.105, .2, 0), (.095, .215, 0), (.05, .215, 0), (.045, .24, 0), (.004, .245, 0)], rubber, at(x + 346, 447, T), 64); pin(.035, .27, steel, at(x + 346, 447, T), .3); block((.09, .5, .05), at(x + 366, 447, T + .03), mu, .015).rotation_euler.z = math.radians(90)
        frame(x + 446, 666, 72, 40, T, 3)                                                            # the size of the swell
        flat("key", [box(x + 16, 702, 116, 30, 3)], T - .015, .09, .018, ivory)
    flat("panel", [box(12, 758, 676, 98, 3)], F + .03, .06, .012, alu)
    for u in (21, 679):
        for v in (767, 847): screw(u, v, F + .06)
    frame(190, 9, 220, 24, .30); frame(424, 9, 104, 24, .30); frame(962, 17, 100, 9, .30)
    for x, w in ((542, 62), (610, 62), (678, 112)): flat("key", [box(x, 7, w, 28, 3)], .345, .09, .018, ivory)
    flat("key", [box(990, 822, 96, 30, 3)], F + .045, .09, .018, ivory)
    for x in (14, 1086): screw(x, 21, .30, .055, brass)

def spool(own):
    """A small spool of tape on its peg, seen from the front: three windows in the flange, tape wound inside, a white leader at the end."""
    reset(.8, .8, 256, 160); tape = material("tape", (.23, .075, .03) if own else (.075, .035, .02), .32, coat=.4, rings=.35); white = material("leader", (.82, .80, .74), .5); side = material("side", (.74, .66, .48) if own else (.42, .44, .44), .38, coat=.3) ; dark = material("dark", (.02, .018, .016), .7); brass = material("brass", (.62, .43, .17), .26, 1); floor()
    lathe("back", [(.21, 0, 0), (.21, .015, 0), (.004, .016, 0)], side, n=128); lathe("tape", [(.178, .016, 0), (.178, .075, 0), (.085, .076, 0)], tape, n=128, lid=False); lathe("end", [(.1825, .02, 0), (.1825, .078, 0), (.176, .079, 0)], white, n=128, lid=False)
    window = [[((.095 if i > 24 else .165) * math.cos(a), (.095 if i > 24 else .165) * math.sin(a)) for i in range(50) for a in [TAU * k / 3 + .5 + (.78 * (i / 24) if i <= 24 else .78 * (1 - (i - 25) / 24)) * 1.75]] for k in range(3)]
    flat("front", [circle(.21, 128)] + window + [circle(.035, 48)], .092, .016, .004, side); lathe("hub", [(.07, .098, 0), (.066, .106, 0), (.036, .106, 0), (.034, .09, 0)], side, n=96, lid=False)
    for k in range(3): a = TAU * k / 3 + .1; block((.012, .03, .006), (.052 * math.cos(a), .052 * math.sin(a), .106), dark, .001).rotation_euler.z = a + TAU / 4
    peg(brass, (0, 0, 0), .24)

if __name__ == "__main__":
    quick = "quick" in only; scene(24 if quick else 160); shoot("window", True)
    for own in (False, True): spool(own); shoot("own" if own else "ours", True)
    reset(.8, .8, 256, 160); steel = material("steel", (.62, .63, .64), .2, 1); slot = material("slot", (.008, .007, .006), .8); floor(); pulley(steel, slot, slot, (0, 0, 0)); shoot("pulley", True)
