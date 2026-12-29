PROJECT RELIC — Multi-Tier Pixel Art, 60 FPS Animation & .rpak Asset Pipeline Specification (docs/04_ART_AND_ANIM.md)
Document Status: v1.0 — Standalone Master Visual & Animation Specification
Visual Mandate: 100% Hand-Crafted 2D Pixel Art (Zero 3D Pre-Renders, Zero Generic Flat Shapes)
Aesthetic Pillar: Pure Classic Legend of Zelda Ancient Adventure — Crisp GBA/64-Bit-Grade 2D Detail at Locked 60 FPS
Cross-Device Law: Identical Logical Silhouette & Readability Across Smartwatch (Tier 0), JioPhone/STB (Tier 1), Android (Tier 2), and PC HD (Tier 3)

## 1. Visual Direction & The Anti-Congestion Law

### 1.1 Aesthetic Identity

Project Relic looks and feels like a lost flagship 2D Legend of Zelda adventure pushed to its absolute artistic peak: weathered limestone temples overgrown with emerald moss, sun-dappled riverbanks with foaming stones, warm lantern-lit village cottages, hammered steel blades, and subterranean vaults carved from sandstone, basalt, and obsidian.

* **Zero Pre-Rendered 3D Models:** Every tile, temple column, villager, Stalker, and weapon arc is hand-crafted 2D pixel art with crisp pixel clusters, deliberate silhouettes, and clean shading.
* **Zero "Cozy Pastel" Fluff & Zero Neon Slop:** Colors are rich, earthy, ancient, and grounded—deep forest greens, warm terracotta roofs, sunlit sandstone, cool slate shadows, and vibrant gemstone accents (ruby, sapphire, gold) that pop instantly against dungeon stone.

### 1.2 The Three-Tier Contrast Rule (Zero Screen Congestion)

The single biggest reason 2D pixel games look ugly or unreadable on a 160×120 4-way split-screen TV quadrant, a JioPhone, or a smartwatch is background noise fighting the foreground. Every single asset in Project Relic obeys a strict visual hierarchy:

| Visual Layer | Saturation & Value Range | Outline Rule | Purpose |
|---|---|---|---|
| Layer 1: Walkable Ground & Distant Floors | Low-to-mid contrast, harmonious earthy values (never pure white or pure black). | No dark outlines. Soft internal texture clusters only. | Lets the player's eye glide effortlessly without visual fatigue. |
| Layer 2: Architecture, Walls, Trees & Stairs | Medium-high contrast with clear top-down lighting (bright top caps, cool shaded front faces). | Soft colored outlines (20–30% darker than base hue) separating wall tops from vertical cliff faces. | Clearly defines walkable boundaries, elevation jumps, and diggable cracks at a glance. |
| Layer 3: Interactive Entities (Players, 20 Villagers, Stalkers, Mobs, Gems, Chests, Cracked Seams) | High contrast, rich saturated accents, bright specular highlights. | Crisp dark hue-shifted outlines + a soft grounding drop shadow directly underneath. | Guarantees 0.1-second target recognition even in chaotic 4-player split-screen combat. |

### 1.3 Perspective Geometry (Classic 3/4 Oblique Top-Down)

Like *The Legend of Zelda: The Minish Cap* and *Pokémon Emerald*, the world uses a crisp 3/4 oblique top-down projection:

* Every logical floor tile is a perfect 1 : 1 square (16×16 on Tier 0/1, 32×32 on Tier 2, 64×64 on Tier 3).
* Vertical walls, temple pillars, and characters project upward above their base ground tile (1.5× to 2.0× tile height), creating rich architectural volume and allowing characters to physically walk behind pillars, temple arches, and rooftops via Y-sorting.

## 2. Multi-Tier Resolution & Anchor Scaling Matrix

Because `mod_sim` operates exclusively in 8.8 fixed-point Logical World Units (1 Tile = 256 Units), artists can craft ultra-detailed HD sprites for PC/Android while weak devices render crisp 16×16 GBA-grade sprites—with 100% identical hitboxes and alignment.

### 2.1 Asset Dimension Table by Hardware Tier

| Asset Category | Logical Footprint | Tier 0 & Tier 1 (Watch / JioPhone / STB) | Tier 2 (Android / Mid TV) | Tier 3 (PC HD / Flagship) |
|---|---|---|---|---|
| Standard Floor / Wall Tile | 1 × 1 tile | 16 × 16 px (4bpp) | 32 × 32 px (8bpp/RGBA) | 64 × 64 px (RGBA + Normal) |
| Player / Villager Sprite | 1 × 1 tile | 16 × 24 px (head overlaps tile above) | 32 × 48 px | 64 × 96 px |
| Weapon / Pickaxe Overlay | 2 × 2 arc box | 32 × 32 px | 64 × 64 px | 128 × 128 px |
| Stalker Sentinel | 1 × 1 tile | 24 × 32 px (imposing silhouette) | 48 × 64 px | 96 × 128 px |
| Village Gym Guardian (Boss) | 2 × 2 or 3 × 3 tiles | 48 × 48 px to 64 × 64 px | 96 × 96 px to 128 × 128 px | 192 × 192 px to 256 × 256 px |
| Temple Pillar / Tree Canopy | 1 × 1 base, 1 × 3 tall | 16 × 48 px | 32 × 96 px | 64 × 192 px |

### 2.2 Universal Foot-Center Anchor Law

Every entity sprite—regardless of tier or canvas size—defines its Origin Anchor at the exact center-bottom of its logical ground tile (`foot_x = sprite_w / 2`, `foot_y = sprite_h - foot_pad`).

* On Tier 1 (16×24 character): Anchor is `(8, 22)` — leaving 2 pixels below the soles for the grounding shadow.
* On Tier 3 (64×96 character): Anchor is `(32, 88)` — exact 4× scale.
* When `mod_gfx` draws an entity at logical position `(world_x, world_y)`, it converts `(world_x, world_y)` to tier pixels and subtracts `(anchor_x, anchor_y)`. A character standing directly in front of a cracked wall touches that wall to the exact pixel on every device on Earth.

## 3. Color Palette Architecture, Hue-Shifting & Dynamic Lighting

### 3.1 The 16-Color (4bpp) Palette Standard (Tier 0 & Tier 1)

To match and surpass classic GBA visuals in kilobytes of RAM, Tier 0 and Tier 1 sprites use 4 bits per pixel (2 pixels packed per byte), indexing into 64 shared RGB565 Palette Banks (`64 × 16 × 2 bytes = 2 KB` total RAM).

Every 16-color sprite palette follows a strict slot layout so runtime outfit swaps and hit-flashes work identically on every sprite:

| Palette Index | Role | Artistic & Technical Rule |
|---|---|---|
| 0 | Transparent | Skipped by blitter (`if (idx != 0)`). Never drawn. |
| 1 | Deep Hue-Shifted Outline | Never pure `#000000` black—use rich deep indigo (`#1A1423`) or warm umber (`#241612`). |
| 2 – 4 | Skin / Neutral Base Ramp | 3-step ramp (cool shadow → midtone → warm highlight). |
| 5 – 8 | Primary Tunic / Armor Ramp | 4-step swappable ramp! Changing just these 4 colors turns a Hero tunic from Forest Green to Crimson, Royal Cobalt, or Obsidian Gold for 0 extra sprite bytes. |
| 9 – 11 | Secondary Trim / Leather / Wood | Boots, belts, shields, and pack straps. |
| 12 – 14 | Metallic / Accent / Gem Ramp | Bright steel highlights, gold buckles, glowing Stalker eyes. |
| 15 | Pure Specular / Impact White | Crisp blade glints, sparkle centers, and shield gleams. |

### 3.2 Mandatory Hue-Shifting Discipline

Amateur pixel art shades colors by sliding brightness straight down toward gray/black, making sprites look muddy and lifeless. Project Relic enforces strict Hue-Shifting across all tiers:

* **Toward Shadows:** Shift hue cooler (toward deep blue, teal, or violet) while slightly raising saturation.
* **Toward Highlights:** Shift hue warmer (toward golden yellow or ivory) while gently lowering saturation.
* This single rule gives even a 16×16 Tier 1 stone block rich, sunlit three-dimensional warmth.

### 3.3 Dynamic Time-of-Day Palette Interpolation (Zero Extra Art!)

Rather than authoring 4 separate village tilesets for Morning, Afternoon, Dusk, and Night, the engine stores 4 Master Palette Tables in ROM (2 KB each) and smoothly interpolates RGB565 channels every few seconds as `world_minute` advances:

* **06:00 – 08:30 (Dawn):** Crisp rose-gold highlights, cool misty blue shadows.
* **08:30 – 17:30 (Sunlit Day):** Vibrant emeralds, warm sunlit limestone, clear azure river water.
* **17:30 – 20:30 (Golden Dusk):** Rich amber highlights, lengthening purple shadows; village lantern indices (13–15) crossfade from muted brass to glowing warm orange.
* **20:30 – 00:00 (Deep Night):** Cool moonlit indigo wash across outdoor tiles while lantern halos and dungeon torch palettes stay blazing warm—creating dramatic classic Zelda contrast.

### 3.4 Zero-RAM Palette Cycling & `AudioVisSync` Integration

Animated environmental textures cost 0 extra tile frames on Tier 0/1 by rotating 3–4 consecutive indices inside a palette bank:

* **River Flow:** Indices 12 → 13 → 14 → 15 cycle every 10 frames (6 Hz) to animate shimmering river currents.
* **River Shore Foam:** Driven directly by `AudioVisSync.water_swell` from `docs/03_SYNTH_SPEC.md`—as the procedural shore wave LFO crests, white foam indices roll cleanly onto the riverbank grass in exact audiovisual lockstep.
* **Dungeon Torches & Blacksmith Forge:** Indices 13–15 flicker subtly using `AudioVisSync.bass_energy`, making firelight breathe with the dungeon drone.
* **Gem Veins & Relic Chests:** A single glint index sweeps diagonally across ruby/sapphire pixels every 2.5 seconds so hidden treasure catches the eye cleanly.

### 3.5 Tier 2 & Tier 3 Hardware Lighting (Fairness-Locked)

On Android (Tier 2) and PC (Tier 3), the hardware renderer layers real-time GPU atmosphere directly over the crisp pixel art:

* **Tier 2:** Additive alpha light halos around torches, player lanterns, gems, and Stalker eyes + soft dynamic drop shadows.
* **Tier 3 (PC HD):** Optional 2D Normal Map pass (stored in `assets_tier3.rpak`) so directional torchlight catches individual carved bricks on temple walls and gleams across sword steel, plus real-time 2D shadow casting behind temple pillars and floating atmospheric dust motes.
* **Crossplay Fairness Lock:** Regardless of GPU shaders, dungeon darkness outside the player's logical visibility radius (7 tiles, expanded to 9 tiles with Companion Sera's lantern) remains strictly occluded on all 4 tiers.

## 4. Tilemap Architecture, Elevation, Stairs & Y-Sorting

### 4.1 Multi-Elevation (z = 0..3) & Temple Architecture

To deliver genuine verticality—like climbing the terraces of the Ancient Village Temple or crossing a stone bridge while a friend walks beneath it—tilesets include dedicated Elevation Blocks:

* **Vertical Cliff / Wall Faces (height = 1 tile per z step):** Distinct top rim (walkable lip), carved stone masonry face, and base shadow line meeting the ground below.
* **North/South Front Stairs:** Render receding horizontal stone steps with alternating highlight/shadow treads; stepping onto `TILE_STAIRS_UP` smoothly increments `elevation_z` while shifting the character's vertical render offset seamlessly.
* **East/West Side Stairs:** Render diagonal stepped stone profiles with low stone banisters so side-climbing temple towers looks crisp and sculptural.
* **Bridges & Archways:** The bridge deck lives on `elevation_z = 1` (Pass 3 Overhead when viewed by a player on `z = 0`), while pillars supporting it live on `z = 0` (Pass 2 Y-Sorted).

### 4.2 16-State Bitmask Auto-Tiling

To eliminate repetitive "grid-box" ground textures, terrain edges (grass-to-dirt road, riverbank shore, temple wall caps) use a 4-neighbor cardinal bitmask (`N=1, E=2, S=4, W=8` → 16 clean variants) pre-baked into the map compiler so every cobblestone curve, grassy edge, and subterranean tunnel looks hand-sculpted.

### 4.3 Destructible Dungeon Tile Visual States

Players must read wall material and damage state instantaneously without floating health bars cluttering the maze:

| Material Tier | Visual Identity | Damage Visual Feedback | Break Burst FX |
|---|---|---|---|
| Soft Ruin Earth | Warm packed ochre soil with small roots & pebbles | Breaks in 1 hit | 6 brown dirt clods + soft dust puff |
| Cracked Sandstone | Tan carved blocks with subtle diagonal seam lines | 2 progressive dark fracture overlays (`hp_variant`) | 8 sandstone chips + golden dust cloud |
| Dense Basalt | Dark blue-gray volcanic brick with iron rivets | Deep jagged cracks + bright glowing impact sparks on strike | 10 heavy dark shards + 2-px viewport micro-shake |
| Ancient Obsidian Vault | Glossy violet-black stone inlaid with faint gold runes | Runes flare bright gold on each valid Tier 3/4 strike | Shimmering purple-gold shard burst + brief light flash |
| Structural Temple Wall | Massive beveled pillar-stone with moss trim | Zero cracks; dull gray spark bounce on pickaxe hit | None (unbreakable) |

* **Dug Floor Persistence:** Once broken, a tile flips `TILE_FLAG_DUG_OPEN` and switches to a recessed excavated rubble floor variant bordered by scattered pebbles, making player-dug shortcuts immediately distinguishable from original temple corridors.

### 4.4 Exact 3-Pass Render Order & Y-Sorting Key

Inside every active viewport (1 full-screen or 4 split-screen quadrants), `mod_gfx` renders in exact deterministic order:

* **Pass 1 — Ground & Lower Floors:** Draws all floor tiles, animated river tiles, stair treads, dug rubble floors, and vertical wall faces at or below the camera's active elevation.
* **Pass 2 — Y-Sorted Entities & Tall Props:** Collects every visible Player, Villager, Stalker, Dungeon Mob, Gym Guardian, Chest, Loot Gem, Temple Pillar, and Tree Trunk into `FrameScratchArena` and sorts by:

```c
uint32_t sort_key = ((uint32_t)obj.elevation_z << 16) | (uint16_t)(obj.world_y & 0xFFFF);
```

  * **Draw Stack per Actor:** (a) Grounding drop shadow → (b) Base body sprite → (c) Hair/hat overlay → (d) Active sword/pickaxe overlay (drawn behind body when facing North, in front when facing South/East/West) → (e) Smear arc / hit sparks.
* **Pass 3 — Overhead Canopies, Darkness & Per-Viewport HUD:** Draws upper roof eaves, treetop crowns, bridge decks above `z = 0`, dungeon fog-of-war / torchlight, Stalker dread vignette, and crisp viewport UI.

## 5. Modular Character, Villager & Stalker Silhouette Design

### 5.1 Modular Sprite Layering (Zero Clone Villagers, Minimal Memory)

Instead of drawing 20 full 80-frame spritesheets for every villager and 16 separate player sheets for every weapon/armor upgrade, characters assemble cleanly at draw time from 4 lightweight modular layers:

```text
[ Layer 4: Tool / Smear Overlay ]   <-- Swapped per Sword/Pickaxe Tier (4 tiers each)
[ Layer 3: Hair / Hat / Beard   ]   <-- Unique per Villager / Player customization (16x16)
[ Layer 2: Base Body + Tunic    ]   <-- Shared agile archetypes (Standard, Tall, Heavy, Child) + 16-color Palette Swap
[ Layer 1: Soft Ground Shadow   ]   <-- Single 16x8 oval sprite reused by every grounded entity
```

* **Horizontal Flip Savings:** Left-facing (`DIR_WEST`) animations mirror Right-facing (`DIR_EAST`) pixels directly in the blitter (`src_x = width - 1 - x`), immediately cutting directional art storage by 25% with zero visual compromise.

### 5.2 Unmistakable Threat Silhouettes (Stalkers & Gym Guardians)

Even on a tiny 128×128 smartwatch screen or dim dungeon corner, players must recognize every threat within a split second by shape and color accent alone:

* **Stalker 1 — The Hunter:** Tall, hunched crimson-hooded silhouette (24×32 on Tier 1) with twin piercing amber eyes and a jagged lantern-staff. Leaves faint fading ember footprints when in `HUNT` state.
* **Stalker 2 — The Trapper:** Lean, predatory charcoal-and-teal cloaked figure holding twin curved silver sickles held wide at its sides—instantly readable as an ambush flanker.
* **Stalker 3 — The Lurker:** Broad, ancient moss-covered stone-armored sentinel with a glowing violet rune core in its chest. Appears nearly identical to an ancient temple statue when dormant, then cracks open with glowing seams when awakened!
* **The 5 Village Gym Guardians:** Each occupies a commanding 2×2 or 3×3 tile presence with distinct telegraph animations (a crisp 0.5-second bright gold/red wind-up glow before heavy slam or charge attacks so players can time their B Dodge Roll cleanly).

## 6. Liquid 60 FPS Animation System & Combat Juice

### 6.1 Normalized Phase Mapping (0..255 Across All Tiers)

Every animation in `mod_sim` advances a normalized `uint8_t anim_phase` from 0 to 255 at locked 60 Hz. Each client maps `anim_phase` to its local `.rpak` tier frame count:

```c
uint8_t frame_idx = (uint8_t)(((uint16_t)actor->anim_phase * sheet->frame_count) >> 8);
```

### 6.2 Master Animation Catalog & Tier Frame Densities

| Animation State (`anim_id`) | Sim Duration (60 Hz Ticks) | Tier 0 (Watch) | Tier 1 (JioPhone/STB) | Tier 2 (Android) | Tier 3 (PC HD) | Key Visual Details |
|---|---|---|---|---|---|---|
| `ANIM_IDLE` | 72 ticks (loop) | 2 frames | 4 frames | 6 frames | 8 frames | Gentle chest breath, subtle tunic/cloak sway, occasional eye blink. |
| `ANIM_WALK_N/S/E` | 12 ticks / tile | 4 frames | 6 frames | 8 frames | 12 frames | Smooth stride + 1-px (Tier 1) / 4-px (Tier 3) rhythmic shoulder bob; crisp foot placement. |
| `ANIM_DASH` | 6 ticks / tile | 2 frames | 4 frames | 6 frames | 8 frames | Forward lean + trailing dust cloud + brief 1-frame motion afterimage on Tier 2/3. |
| `ANIM_SWORD_1` (Quick Slash) | 12 ticks | 3 frames | 5 frames | 8 frames | 12 frames | 2-tick windup → 2-tick crisp white smear arc → lunge follow-through. |
| `ANIM_SWORD_2` (Cross Cut) | 13 ticks | 3 frames | 5 frames | 8 frames | 12 frames | Reverse torso twist → golden-tinted sweeping smear arc → blade recovery. |
| `ANIM_SWORD_3` (Relic Finisher) | 20 ticks | 4 frames | 7 frames | 10 frames | 16 frames | Deep crouch anticipation → explosive 2-tile thrust or 360° spin arc + spark burst. |
| `ANIM_PICKAXE_DIG` | 16 ticks | 3 frames | 6 frames | 8 frames | 12 frames | High overhead raise (anticipation) → rapid snap downward strike → recoil bounce. |
| `ANIM_STAIRS_CLIMB` | 16 ticks / tile | 2 frames | 4 frames | 6 frames | 8 frames | Elevated knee-lift cycle matching slower stair climb cadence. |
| `ANIM_DRINK_SOUP` | 90 ticks | 2 frames | 4 frames | 6 frames | 8 frames | Raising warm steaming clay bowl, rising steam particles, satisfied wipe + buff aura flash. |
| `ANIM_DOWNED` | 60 ticks (loop) | 2 frames | 3 frames | 4 frames | 6 frames | Kneeling/collapsed pose with slow pulsing beacon ring visible through darkness. |
| `ANIM_REVIVE_CHANNEL` | 120 ticks | 2 frames | 4 frames | 6 frames | 8 frames | Kneeling beside teammate with rising emerald healing motes circling both players. |

### 6.3 Combat Weight & "Liquid Feel" Micro-Polish

Even more than raw frame counts, four micro-techniques make 60 FPS pixel combat feel truly AAA:

* **Smear Frames (Zero Stiff Sticking):** A sword never teleports from pose A to pose B. During active hitbox frames (`anim_phase` 48..144), the tool overlay renders a wide, tapering crescent smear arc (white core, steel-blue or gold trailing edge) spanning 140° across the strike zone.
* **3-Frame Hitstop (`hitstop_ticks = 3`):** On landing a blade hit or shattering a rock, both attacker and target freeze animation for 50 ms while particles continue moving—giving every strike physical crunch.
* **2-Frame Impact Flash & Micro-Shake:** Struck enemies flash pure Palette Index 15 (crisp white) for 2 frames (33 ms), emit 4–8 directional spark pixels, and nudge the local viewport camera by ±2 logical pixels for 4 frames synced to `AudioVisSync.impact_flash`.
* **Grid-Turn Dust & Grass Rustle:** Executing a buffered 90° turn while sprinting kicks up a tiny 3-frame ground dust puff; stepping onto tall village grass tiles triggers a 4-frame blade-parting rustle animation directly under the feet.

## 7. UI, HUD, Dialogue & Multi-Screen Ergonomics

### 7.1 Zero-Clutter HUD Adaptation Across Screens

HUD widgets sit strictly inside the outer corners using crisp, high-contrast framed pixel icons so the center playfield always stays completely open:

| Screen Mode | Viewport Size | Visible HUD Elements |
|---|---|---|
| Full-Screen (Tier 1 / 2 / 3) | 320×240 to 4K | **Top-Left:** Classic segmented Hearts (6–12 half-heart precision) + Active Soup Buff icon. **Top-Right:** Compact Stone Clock Dial (06:00–00:00 sun/moon arc) + Gem Counter. **Bottom-Right:** Minimal A [Sword] / B [Pickaxe] context badges. |
| 4-Way Split-Screen | 4 × (160×120) (or 4× 960×540 on PC) | **Minimalist Per-Quadrant HUD:** Compact Hearts bar (top-left of each quadrant), small Soup/Tool icon (bottom-left), and one shared central Stone Clock Emblem placed directly at the intersection of the 4 viewport divider lines (`x=160, y=120`)—saving huge screen real estate! |
| Smartwatch (Tier 0) | 128×128 (7×7 tiles) | Ultra-clean curved/top-edge mini Hearts strip + single pulsing corner indicator when Midnight approaches or a Stalker enters `HUNT`. All menus open as clean full-screen 3-row lists. |

### 7.2 Classic Zelda Dialogue Box (Clean, Zero Chatter)

* Framed in dark carved stone with thin gold corner filigree (80% opacity background box anchored cleanly at the bottom of the active viewport).
* **Optional Bust Portrait:** On full-screen viewports (Tier 1–3), a crisp, static expressive 32×32 (Tier 1) or 128×128 (Tier 3) pixel portrait of the speaking villager (Neutral, Smiling, Urgent, Thinking) sits cleanly in the left frame—zero artificial mouth-flapping (consistent with `docs/03_SYNTH_SPEC.md` v2.0).
* **Typewriter Reveal:** Prints smoothly at 45 characters/second (pressing A finishes the line instantly; pressing A again advances with a single soft harp/woodblock confirm and a gently bobbing golden diamond cursor).
* **Pixel Typography:**
  * Tier 0 & Tier 1: Hand-tuned 5×7 crisp pixel bitmap font (with 1-px dark drop shadow for instant legibility over bright grass or dark stone; entire ASCII set fits in 640 bytes of ROM).
  * Tier 2 & Tier 3: Crisp 12×16 / 24×32 ancient serif pixel font keeping classic adventure character.

### 7.3 `AudioVisSync` Reactive Visual Hooks

During Pass 3, `mod_gfx` reads the 8-byte `AudioVisSync` struct published by `mod_audio`:

* `water_swell` (0..255): Advances riverbank shore foam palette cycling in exact lockstep with rolling water audio.
* `stalker_heartbeat` (0..255): Pulses a subtle, semi-transparent dark-crimson vignette strictly in the four outer corners of any viewport where a Stalker is actively in `HUNT` state—never obstructing center visibility.
* `beat_pulse` & `bass_energy`: Gently modulates dungeon torch glow intensity and ancient temple rune shimmer.
* `impact_flash`: Triggers directional camera micro-shake and Hit 3 white rim-flash.

## 8. The `.rpak` Asset Pipeline & Compiler Tool (`tools/rpak_packer`)

Artists never hand-convert PNGs into C byte arrays. A lightweight, deterministic command-line compiler (`tools/rpak_packer`, written in portable C99) builds all 4 tier packs automatically during `make assets`.

### 8.1 Source-to-Binary Workflow

```text
assets_src/
├── manifest.json             # Maps semantic_id -> file paths, anchor, frame_count, fallback_id
├── palettes/                 # Master .pal / .png 16-color palettes (Day, Dusk, Night, Tunics)
├── tier1_16px/               # Hand-crafted 16x16 / 16x24 master GBA-grade PNGs (strict <=16 colors)
├── tier2_32px/               # Hand-crafted 32x32 / 32x48 enhanced Android PNGs
└── tier3_64px/               # Hand-crafted 64x64 / 64x96 PC HD PNGs + optional _normal.png maps
        │
        ▼  [ tools/rpak_packer --tier 0..3 ]
        ├──> build/assets_tier0.rpak   (~180 KB total — Watch)
        ├──> build/assets_tier1.rpak   (~450 KB total — JioPhone / Weak TV / STB)
        ├──> build/assets_tier2.rpak   (~4.5 MB total — Android / Mid TV)
        ├──> build/assets_tier3.rpak   (~18 MB total — PC Master Edition)
        └──> src/assets/asset_ids.h    (Auto-generated C99 enum of every semantic_id!)
```

### 8.2 Exact `.rpak` Binary Container Structs (Little-Endian)

```c
#define RPAK_MAGIC 0x4B415052U // "RPAK"

typedef enum {
    PIXFMT_4BPP_INDEXED = 0,   // Tier 0 & Tier 1 (2 pixels per byte; color 0 transparent)
    PIXFMT_8BPP_INDEXED = 1,   // Tier 2 (1 byte per pixel; 256-color palette)
    PIXFMT_RGBA8888     = 2,   // Tier 2 / Tier 3 full-color HD
    PIXFMT_RGBA_NORMAL  = 3    // Tier 3 HD albedo + tangent-space normal map pair
} RpakPixelFormat;

// 32-byte File Header
typedef struct __attribute__((packed)) {
    uint32_t magic;            // RPAK_MAGIC
    uint16_t format_version;   // 1
    uint8_t  quality_tier;     // 0, 1, 2, or 3
    uint8_t  base_tile_px;     // 16, 32, or 64
    uint16_t asset_count;      // Total semantic entries sorted ascending by semantic_id
    uint16_t palette_count;    // Total 16-color/256-color palette banks included
    uint32_t palette_offset;   // Byte offset to Palette Table
    uint32_t payload_offset;   // Byte offset to compressed sprite/tile frames
    uint32_t payload_size;
    uint32_t header_crc32;
    uint32_t payload_crc32;
} RpakHeader;

// 24-byte Asset Directory Entry (Supports O(log N) binary lookup + frame-level streaming)
typedef struct __attribute__((packed)) {
    uint16_t semantic_id;      // Matches enum in asset_ids.h
    uint16_t fallback_id;      // Guaranteed present ID if optional cosmetic omitted on Tier 0
    uint16_t width_px;         // Single frame width
    uint16_t height_px;        // Single frame height
    uint8_t  anchor_x;         // Foot-center anchor X
    uint8_t  anchor_y;         // Foot-center anchor Y
    uint8_t  frame_count;      // 1..32 frames for this tier (mapped via anim_phase 0..255)
    uint8_t  pixel_format;     // RpakPixelFormat
    uint8_t  default_palette;  // Default palette index
    uint8_t  compression;      // 0=Raw, 1=RLE4 (ultra-fast on Tier 0/1), 2=LZ4 (Tier 2/3)
    uint16_t flags;            // bit 0: has_palette_cycle, bit 1: y_sort_tall, bit 2: flip_east_to_west
    uint32_t frame_table_off;  // Offset to array of uint32_t frame_offsets[frame_count]
    uint32_t unpacked_frame_sz;// Exact byte size of ONE decompressed frame (for LRU cache slot sizing)
} RpakEntry;
```

### 8.3 On-Demand Frame-Level Compression & Automated Build Validation

* **Per-Frame Independent Compression:** Each animation frame inside an `RpakEntry` is compressed independently using RLE4 (a 25-line C99 decoder achieving 40–65% compression on 4bpp pixel art with zero scratch RAM) on Tier 0/1, or LZ4 on Tier 2/3. When `mod_assets` suffers a cache miss on Frame 5 of a 12-frame sword slash, it seeks directly to `frame_offsets[5]` and unpacks only Frame 5 (192 bytes) into the 64 KB LRU Sprite Cache—never decompressing the whole sheet!
* **Hard Compile-Time Guardrails in `rpak_packer`:** The build immediately fails with a clear error message if:
  * Any Tier 0 or Tier 1 PNG contains more than 16 unique colors (including transparency).
  * Any sprite violates its tier's even-width requirement (`width_px % 2 == 0` for clean 4bpp byte packing).
  * Any `semantic_id` referenced in `manifest.json` lacks a valid `fallback_id` on Tier 0/1.
  * Any single decompressed Tier 1 frame exceeds the LRU cache slot limit.

All four Phase 0 master specifications (`01_GDD.md`, `02_ENGINE_SPEC.md`, `03_SYNTH_SPEC.md` v2.0, and `04_ART_AND_ANIM.md`) are now complete and cross-checked. Every gameplay mechanic, memory byte, networking edge case, musical fade, and pixel pipeline rule is locked in and ready to translate directly into pure ISO C99 code.


---

## v1.1 Locked Spec Patches (2026-12-29 — Overrides Above)

See [`PHASE0_LOCKED_DECISIONS.md`](PHASE0_LOCKED_DECISIONS.md):
- **Official Title:** `Zaid Asim` (zero slogans on title screen, window title, or launcher).
- **NO Dialogue Portraits:** Pure Pokémon GBA-style full-width bottom text box, crisp silent text reveal, zero portraits, zero talking blips.
- **Character Customization Layers:** Modular overlays for `body_archetype` (`0..1`), `skin_tone` (`0..5`, indices 2–4), `hair_style` (`0..11`), `hair_color` (`0..7`), `tunic_palette` (`0..15`, indices 5–8), `boots_accent` (`0..7`, indices 9–11), `cloak_style` (`0..5`).
- **Tier 1 Art Method (Path C):** Deterministic Python/C99 pixel-art generator producing genuine `16×16` / `16×24` 4bpp sprites matching final `.rpak` anchors and ≤16 hue-shifted palettes; cleanly swappable with Aseprite PNGs later. Lock Tier 1 completely before Tier 2/3.
- **Maps & Font:** JSON (ASCII-grid + metadata) compiled at build time to `const` ROM C arrays; English ASCII `5×7` bitmap font (`640 B` ROM).
- **`.rpak` Container:** `RpakEntry = 24 B`, parsed via explicit Little-Endian readers (zero `__attribute__((packed))`).
- **Dimmed Explored Fog:** Outside the `7`-tile (`9` with Sera) logical torch radius, previously explored tiles render dimmed static architecture ONLY (no Stalkers/mobs visible outside light radius).
