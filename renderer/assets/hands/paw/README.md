# paw

The "Paw" hand colour (`HANDS_VIEW_COLOUR=paw`, the last swatch in the dashboard's Hand Colour row; `HANDS_VIEW_MODEL=paw` picks the same model alone).

- Source: the paw mesh of ZzzDevXR's [Steam-Frame-Hand-Tracking](https://github.com/ZzzDevXR/Steam-Frame-Hand-Tracking), `panel/assets/hand_meshes_data.h` (`kPawVertices`, `kPawIndices`, `kRestJointPos`), commit `088fa757c1d84d8913d7269e1f96051440c3d12c` (2026-12-09).
- Licence: MIT, Copyright (c) 2026 ZzzDevXR: [LICENSE](LICENSE).
- `paw.json` is what `renderer/tools/paw-import.py` makes from it: the right hand (the left is its mirror, made by `tools/hand-asset.py`), with the source's 17 bones' weights moved onto WebXR's 25 joints, the OpenXR rest joints as the bind pose, and a material per vertex (0 fur, 1 bean). The source's own colours and the claws are not kept (the claws' triangles are dropped; `--keep-claws` keeps them in the data).
- The mesh is 1854 vertices and 3680 triangles a hand, with an arm that runs on past the wrist.
- Painting: `renderer/handview.cpp` (`kPawFs`) colours it per pixel, from a reference design: blue fur (`#3c79a5`) down to the wrist, pink beans (`#f3b0e0`), a light grey arm (`#999594`) with a dark grey band (`#555a60`), the arm fading out at its end. Unlike the other colours it ignores `HANDS_VIEW_STYLE`.
