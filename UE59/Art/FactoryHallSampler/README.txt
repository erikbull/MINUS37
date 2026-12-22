SKC Shop Free Factory Hall Sampler (MILL FLOOR) - version 1
===========================================================

Five free pieces from the MILL FLOOR kit, in two finishes: Clean and Derelict. Real-world metres, LOD0 meshes,
2K textures in the FBX and GLB files, and a 1K set for lower-memory targets.

About the full kit
  MILL FLOOR is the paid kit these pieces come from: 16 modules x 4 finishes (Clean, Maintained, Weathered,
  Derelict), with LOD meshes, collision boxes and native Blender files.
  Full kit (paid): https://skc-shop.itch.io/abandoned-factory-hall-kit-mill-floor
  The pieces work with LOADING DOCK, our 18-module loading-dock kit: https://www.fab.com/listings/21669ea9-48b7-49ba-a037-210694d8b3b5

The five pieces
  Triangle counts are LOD0 per finish; collision boxes (UCX_) are not counted. Sizes in metres, W x D x H.

  Kit  Piece                   Size                           LOD0 tris  Collision  Pivot
  001  Solid wall              3.60 x 0.30 x 6.00             54         1 box      exterior face centre, floor level
  005  Convex corner           3.60 x 3.60 x 6.00 (L)         116        2 boxes    outer vertex, floor level
  008  Floor slab, plain       3.60 x 3.60 x 0.20             20         1 box      top-face centre
  010  Catwalk 3.60            3.60 x 1.00, rail top 1.10 up  1,196      3 boxes    deck top
  016  Control cabinet         0.80 x 0.40 x 2.10             1,096      2 boxes    floor level, centred

  Total LOD0: 2,482 triangles per finish. LOD1 and LOD2 files exist for 010 (626 and 383 triangles) and

What is inside
  GLB/                    one .glb per finish, the five pieces as nodes at their kit positions, LOD0 only, 2K textures embedded, no collision.
  Textures_1K/<Finish>/   the same maps at 1024 x 1024: base colour, normal, roughness, metallic.
  MANIFEST.json           the files in this download, with size in bytes and SHA-256.
  README.txt              this file.

Good to know
  - Units are metres. Z is up in the Blender and FBX files; the glTF files follow glTF's Y-up convention.
  - Normal maps are OpenGL (Y+, green up). In Unreal, tick Flip Green Channel on the normal textures.
  - The GLB files embed their 2K maps: base colour, normal, and one packed map (green roughness, blue metallic).
  - In the GLB the five modules keep their kit positions along X: 001 at 0 m, 005 at 32 m, 008 slab at 52 m (its node is
    at 56 m and the slab sits 4 m inside it, at -4 m), 010 at 72 m, 016 at 120 m. Move the nodes to place them; to put
    the 008 slab at a position, clear the location of its Plain node (Alt+G in Blender) as well as the module node.

Tested
  Blender 5.2.2: every sampler FBX (LOD0 to LOD2) and both GLB files were re-imported, and their triangle counts match
  the kit. The native files were reopened with no missing or external files. Not tested in Unreal, Unity or Godot.

Licence
  Free to use in personal and commercial projects, with no credit required. Do not resell or redistribute the raw
  files, and do not use them to train generative AI models. On Fab the Fab Standard License applies.

How it was made
  AI-assisted production: modelled, textured and checked by Claude (an AI model, Anthropic) working in Blender, reviewed and packaged by SKC Shop.
