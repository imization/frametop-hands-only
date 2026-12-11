#!/usr/bin/env python3
"""The paw hand model (renderer/assets/hands/paw/paw.json) from Steam-Frame-Hand-Tracking's mesh.

    renderer/tools/paw-import.py PATH/TO/panel/assets/hand_meshes_data.h [--keep-claws]

Reads kPawVertices / kPawIndices (the right hand, 17 bones, OpenXR rest joints in kRestJointPos)
from ZzzDevXR's Steam-Frame-Hand-Tracking (MIT, see assets/hands/paw/LICENSE) and writes paw.json,
which hand-asset.py then turns into one more model (HANDS_VIEW_COLOUR=paw draws it).

Only what FrameHands needs is kept:
  - the 17 bones' weights are moved onto WebXR's 25 joints (the joint a bone starts at; the arm
    and palm bones both go to the wrist), and the bind pose is the paw's OpenXR rest joints
    without the palm joint (WebXR's order is OpenXR's from the wrist on);
  - each vertex gets a class (CLASSES below) from the source's region value; the source's own
    colours aren't kept: the renderer paints the paw's palette (handview.cpp, from the
    reference design) and splits fur from the arm at the wrist by the vertex's height;
  - the claws' triangles are dropped (retracted claws) unless --keep-claws.
Standard library only.
"""
import json
import os
import re
import sys

OUT = os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), "assets", "hands", "paw", "paw.json")
CLASSES = {"fur": 0, "bean": 1, "claw": 2}   # the arm is told from fur by height, in the shader


def bone_to_webxr():
    """The paw's 17 bones -> WebXR joints (hand-asset.py's JOINTS order: wrist, thumb 4, then 5 a finger)."""
    m = {0: 0, 1: 0}
    starts = [1, 6, 11, 16, 21]   # the joint each finger's first bone starts at: thumb metacarpal,
    for f in range(5):            # then index, middle, ring, little proximal
        for s in range(3):
            m[2 + 3 * f + s] = starts[f] + s
    return m


def parse(path):
    t = open(path).read()
    a, b = t.index("inline const SkinnedVertex kPawVertices"), t.index("inline const uint16_t kPawIndices")
    blk = t[a:b].replace("\n", "").replace(" ", "")
    rows = re.findall(r"\{\{+([^}]*)\},([^,{]*),\{([^}]*)\},([^,{]*),\{([^}]*)\},\{([^}]*)\},\{([^}]*)\}\}", blk)
    num = lambda s: [float(x.rstrip("f")) for x in s.split(",") if x]
    verts = [dict(p=num(r[0]), n=num(r[2]), col=num(r[4]), j=[int(x) for x in r[5].split(",")],
                  w=[int(x) for x in r[6].split(",")]) for r in rows]
    c = t[t.index("kPawIndices"):]
    idx = [int(x) for x in re.findall(r"\d+", c[c.index("{"):c.index("}")])]
    r = t[t.index("kRestJointPos"):]
    rest = num(re.sub(r"[{}\s]", "", r[r.index("= {") + 3:r.index("};")]))
    rest = [rest[i:i + 3] for i in range(0, len(rest), 3)]
    return verts, idx, rest


def main():
    args = [a for a in sys.argv[1:] if not a.startswith("--")]
    keep_claws = "--keep-claws" in sys.argv
    if len(args) != 1:
        sys.exit(__doc__)
    verts, idx, rest = parse(args[0])
    if len(verts) != 2024 or len(idx) != 12000 or len(rest) != 26:
        sys.exit("unexpected paw data: %d vertices, %d indices, %d rest joints" % (len(verts), len(idx), len(rest)))
    to = bone_to_webxr()
    cls = []
    for v in verts:
        reg = v["col"][3]
        cls.append(CLASSES["claw"] if reg >= 1.5 else CLASSES["bean"] if reg >= 0.6 else CLASSES["fur"])
    if not keep_claws:
        tris = [idx[k:k + 3] for k in range(0, len(idx), 3)]
        idx = [i for t in tris if all(cls[j] != CLASSES["claw"] for j in t) for i in t]
    # drop vertices no triangle uses
    used = sorted(set(idx))
    remap = {o: n for n, o in enumerate(used)}
    out = {"source": "ZzzDevXR/Steam-Frame-Hand-Tracking panel/assets/hand_meshes_data.h (MIT)", "classes": CLASSES,
           "pos": [], "nrm": [], "cls": [], "joints": [], "weights": [], "idx": [remap[i] for i in idx]}
    for o in used:
        v = verts[o]
        acc = {}
        for j, w in zip(v["j"], v["w"]):
            if w:
                acc[to[j]] = acc.get(to[j], 0) + w
        top = sorted(acc.items(), key=lambda kv: -kv[1])[:4]
        top += [(0, 0)] * (4 - len(top))
        out["pos"].append([round(c, 5) for c in v["p"]])
        out["nrm"].append([round(c, 4) for c in v["n"]])
        out["cls"].append(cls[o])
        out["joints"].append([j for j, _ in top])
        out["weights"].append([w for _, w in top])
    out["bind"] = [[round(c, 5) for c in p] for p in rest[1:]]   # no palm joint: WebXR's 25
    os.makedirs(os.path.dirname(OUT), exist_ok=True)
    with open(OUT, "w") as f:
        json.dump(out, f, separators=(",", ":"))
    print("%s: %d vertices, %d triangles (claws %s)" % (OUT, len(used), len(idx) // 3, "kept" if keep_claws else "dropped"))


if __name__ == "__main__":
    main()
