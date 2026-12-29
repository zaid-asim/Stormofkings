VISUAL CRAFTSMANSHIP, PIXEL-BY-PIXEL ANIMATION & WORLD DESIGN DIRECTIVE (docs/06_VISUAL_CRAFTSMANSHIP.md)
Document Status: v1.0 — Binding Quality Gate for All Sprites, Animations, Tiles, Dungeons & Village Layouts
Zero-Tolerance Mandate: Do NOT generate crude geometric placeholder boxes, circles, noisy random-pixel textures, or stiff 2-frame bouncing animations. Every sprite and tile in **Zaid Asim** must reflect genuine classic 16-bit/GBA Legend of Zelda (*The Minish Cap* / *A Link to the Past*) pixel craftsmanship.

## 1. The Hand-Plotted Pixel Matrix Law (Banning "Code-Box Rubbish")

AI-written Python/C sprite generators fail whenever they use abstract drawing primitives (`draw_rectangle`, `draw_ellipse`, `random.randint` noise). That always produces ugly, unreadable programmer art.

### Strict Authoring Standard

* **BANNED:** Drawing characters, swords, trees, or walls using basic geometric primitives (rect, circle, line) or random speckled pixel noise.
* **REQUIRED:** Every base sprite, animation keyframe, modular hair/cloak layer, tool overlay, and tile MUST be authored as an **explicit pixel-by-pixel indexed matrix** (clean ASCII/hex character grids inside `assets_src/sprites/` and `assets_src/tiles/` where every character maps directly to Palette Indices `0..15`), compiled by `tools/rpak_packer` into `.rpak`.
* **Why This Works:** Writing explicit pixel grids forces exact anatomical proportions, deliberate silhouette curves, clean 1-pixel lighting rims, and true pixel-by-pixel animation deltas—just like classic Nintendo and Capcom pixel artists worked on graph paper.

### Classic Pixel Craft Rules (Every Single Pixel Must Earn Its Place)

* **Top-Left Lighting Law:** All sprites and tiles share one consistent light source from the upper-left (~11 o'clock). Top and left edges receive warm hue-shifted highlights; bottom and right edges receive cool hue-shifted shadows.
* **Cluster Shading (Zero Pillow Shading, Zero Static Noise):** Group colors into clean, readable pixel clusters (2×2 to 4×3 blocks of shared tone). Never outline every shape equally on all four sides (pillow shading), and never scatter isolated 1-pixel "salt-and-pepper" dots across grass or stone.
* **Clean Curves & Anti-Jaggies:** Every curved silhouette (helmets, shields, arches, sword arcs, trees) must step smoothly in monotonic pixel segments (e.g., `3 px → 2 px → 1 px → 2 px → 3 px`, never broken `2 → 1 → 3 → 1` jaggies).
* **Locked 16-Color Hue-Shifted Slots (Tier 1 4bpp):**
  * `0`: Transparent (hard binary alpha—zero fuzzy edges).
  * `1`: Deep hue-shifted outline (`#1A1423` deep indigo or `#241612` dark umber—NEVER pure `#000000` black, and NEVER used on walkable floor tiles).
  * `2–4`: Skin / Neutral Base Ramp (cool shadow → midtone → warm highlight).
  * `5–8`: Primary Swappable Tunic/Armor Ramp (4 smooth hue-shifted steps).
  * `9–11`: Secondary Leather / Wood / Boots Ramp.
  * `12–14`: Metal / Steel / Gem Accent Ramp.
  * `15`: Crisp Specular Highlight / Blade Edge Glint.

## 2. True Retro Animator 32-to-64-Frame Pixel Animation Spec

Because `mod_assets` streams **one compressed RLE4 frame at a time** into the 64 KB LRU Sprite Cache, storing 32 to 64 rich animation frames in `.rpak` costs **0 extra active RAM** while delivering liquid-smooth classic Zelda motion mapped cleanly via normalized `anim_phase` (`0..255`).

> **Critical Rule:** Never create "fake" 32-frame animations by repeating identical frames 8 times or sliding a static sprite block up and down. Use the four authentic techniques of master 2D pixel animators:

* **Sub-Pixel Shading Shifts (Half-Pixel Illusion):** Before a shoulder, chest, or blade edge moves a full 1 pixel upward, shift the top highlight pixel 1 shade brighter and the bottom shadow pixel 1 shade darker on the intermediate frames. To the human eye at 60 FPS, the pixel appears to glide smoothly by half a pixel!
* **Staggered Secondary Motion (Follow-Through & Drag):** Never move the head, torso, hair, cloak, and hands on the exact same frame. When the chest rises on Frame 4, the hair/hat lags 2–3 frames behind (rising on Frame 6–7) and the cloak hem ripples 3 frames later—making sprites feel genuinely alive.
* **Strict Foot-Anchor Lock:** The character's planted soles MUST remain locked to `(anchor_x, anchor_y)` (`8, 22` on Tier 1 `16×24`). Never let the whole sprite drift or vibrate vertically during idle or swings.
* **Directional Smear Arcs & Edge Progression:** Fast weapon swings advance the bright Index `15` cutting edge pixel-by-pixel along a true circular arc while leaving a tapering crescent smear trail behind it.

### Exact Frame-by-Frame Breakdown by Animation

#### A. Idle Breathing Loop (`ANIM_IDLE` — 32 to 48 Frames per Direction)
* **Frames 0–7 (Inhale Rise):** Torso chest pixels shift subtly using sub-pixel highlight lift (Frames 2–4), then step +1 pixel upward (Frames 5–7); belt stays planted; arms widen 1 pixel naturally.
* **Frames 8–15 (Breath Crest & Secondary Lag):** Shoulders hold softly at peak; hair overlay and cloak tail lift +1 pixel (2–3 frames after torso) and sway 1 pixel east with village breeze.
* **Frames 16–23 (Exhale Settle):** Torso sub-pixel shades downward (Frames 16–18), returns to resting height (Frames 19–22); cloak and hair settle 2 frames later (Frames 21–24).
* **Frames 24–31 (Living Micro-Details):**
  * **Natural Eye Blink:** Eyes close cleanly for 2 frames (Frames 26–27) and reopen smoothly (Frame 28).
  * **Belt / Buckle / Blade Glint:** A 1-pixel Index `15` highlight travels pixel-by-pixel across the sword hilt or tunic clasp across Frames 28–31.
  * *(On 48-frame loops: include a second calmer breath cycle without blinking so blinks feel natural rather than robotic.)*

#### B. Grid-Locked Walk & Dash Cycles (`ANIM_WALK` — 32 Frames across 2 full left/right strides; `ANIM_DASH` — 16 Frames)
* Break every 2-tile stride into classic 8-pose animation phases smoothed with sub-pixel intermediate frames:
  * **Right Contact → Down Squash (-1 px head bob, boot heel plants) → Passing (legs cross, arms aligned) → Up Lift (+1 px spring, back toe pushes off) → Left Contact → Down Squash → Passing → Up Lift.**
* **Pixel-by-Pixel Cloth & Hair Motion:** Tunic hem swings opposite the forward leg by 1–2 pixels; cloak trails behind movement direction; hair bounces 1 pixel on the Down/Up transitions with 2-frame drag.
* **Dash (16 Frames):** Character leans sharply 2 pixels forward into a low sprint silhouette, trailing a separate crisp 3-pixel-to-1-pixel dust cloud sprite behind the rear boot.

#### C. 3-Hit Sword Combo (`ANIM_SWORD_1`, `ANIM_SWORD_2`, `ANIM_SWORD_3` — 32 Frames per Attack)
Every sword swing MUST animate both the **Character Body Lunge** AND the **Separate Sword/Smear Overlay (`32×32` on Tier 1)** pixel-by-pixel:
* **Phase 1 — Anticipation Coil (Frames 0–5):** Character twists torso back 1–2 pixels; sword draws back to shoulder/hip with a single bright Index `15` spark at the pommel/tip signaling the strike.
* **Phase 2 — Pixel-by-Pixel Cutting Edge Progression (Frames 6–17, matches hitbox `anim_phase 48..144`):**
  * On every single frame, the razor leading edge (Index `15` crisp white) advances ~12–15 degrees along a smooth circular arc around the hero.
  * Directly behind the leading edge sit 2–4 pixels of cool steel mid-smear (Index `14 → 13`) tapering into a thin fading tail (Index `12`).
  * **Hit 1 (Quick Slash):** Clean 135° left-to-right white-steel crescent sweep.
  * **Hit 2 (Cross Cut):** Faster reverse right-to-left sweep with warm golden-white edge tint and 1-pixel forward torso step.
  * **Hit 3 (Tiered Finisher):**
    * **Tier 1–2 Swords (2-Tile Forward Thrust):** Deep crouch anticipation → razor straight 2-tile horizontal/vertical piercing spear of Index `15/14` energy lines tapering pixel-by-pixel as it retracts.
    * **Tier 3–4 Swords (3×3 Spin Finish):** Full 360° circular ring smear sweeping pixel-by-pixel around all 8 surrounding tiles with flying specular sparks (Tier 4 launches a crisp 2-tile crescent wave at full Hearts).
* **Phase 3 — Follow-Through & Edge Glint Settle (Frames 18–31):** Smear dissolves tail-first pixel-by-pixel over 4 frames; blade decelerates smoothly at the end of the arc with a slight 1-pixel overshoot rebound, then draws smoothly back into guard stance as a 1-pixel shine runs from hilt to tip.

#### D. Pickaxe Digging (`ANIM_PICKAXE_DIG` — 32 Frames)
* **Frames 0–10 (Heavy Overhead Lift):** Character raises the pickaxe pixel-by-pixel behind the head with both hands, body stretching +1 px upward to show real tool weight.
* **Frames 11–16 (Snap Strike):** Rapid 6-frame downward arc with tight vertical motion-smear streaks on the steel head.
* **Frames 17–21 (Impact & Recoil):** Pickaxe tip bites into the exact rock tile boundary; arms compress 1 px downward; triggers 3-frame hitstop and bursts 6–10 material-colored pixel shards (dirt, sandstone, basalt, or obsidian+gold) outward along parabolic pixel paths.
* **Frames 22–31 (Pull-Out Recovery):** Smooth tug back out of the rock into ready stance.

#### E. Stalkers, Mobs & Gym Guardians (32–48 Frames Each)
* **Stalker 1 (The Hunter):** Tall crimson-hooded cloak ripples downward in continuous 32-frame wave motion; lantern-staff swings gently; glowing amber eyes leave subtle 1-pixel trailing embers in `HUNT`.
* **Stalker 2 (The Trapper):** Twin curved sickles rotate and gleam pixel-by-pixel along their edges while its shadow cloak whips low to the floor.
* **Stalker 3 (The Lurker):** Smooth 32-frame awakening sequence where hairline violet-rune pixels crack open across its stone chest armor before stepping off its pedestal.
* **Village Gym Guardians (All 5 Bosses):** Clear 16-frame animated wind-up telegraph (bright gold/crimson pixel charge gathering at weapon/core) before every heavy slam or rush so players can read and Dodge Roll cleanly.

## 3. Dungeon Floors, Village Tiles & 3/4 Oblique Wall Architecture

Bad AI-generated tilemaps look flat, boxy, and noisy. Every tile set in **Zaid Asim** must follow classic *Legend of Zelda* architectural rules.

### 3.1 The 70 / 20 / 10 Floor Composition Rule (Zero Visual Noise)

Walkable floors MUST stay calm and low-contrast so players, gems, traps, and Stalkers pop instantly:

* **70% Calm Base Tiles:** Smooth, harmonious stone flagstones (Dungeon/Temple) or soft sunlit meadow grass (Village) using only 2 to 3 closely spaced muted palette tones. Flagstones must have subtle 1-pixel top-left bevels and soft muted grout lines—NEVER high-contrast black grid lines!
* **20% Subtle Weathered Variants:** Minor hairline crack, slightly recessed corner stone, faint blade of grass, or worn cobblestone edge—breaks repetition cleanly without drawing the eye away from combat.
* **10% Storytelling Accent Tiles:** Small emerald moss tuck near damp dungeon walls, tiny scattered pebbles near diggable seams, subtle weathered temple floor mosaic, or tiny wildflowers in the village meadow.

### 3.2 Mandatory 3/4 Oblique Wall Anatomy & Cast Floor Shadows

Never draw a wall as a single flat `16×16` square brick texture! Every wall in the Village Temple, Cottages, Gym, and Endless Dungeons consists of **4 distinct depth layers**:

* **Bright Top Cap (`elevation_z` roof/rim):** Lit cleanly from above (warm sandstone or mossy temple limestone) with a crisp 1-pixel bright southern lip separating roof from cliff face.
* **Shaded Vertical Front Face:** Cooler, darker masonry bricks staggered in authentic running-bond patterns with deep carved mortar seams (clearly communicating vertical thickness).
* **Wall Base Trim:** A 2-pixel darkened footing where wall meets floor (occasionally kissed by moss or subtle rubble).
* **MANDATORY Cast Drop-Shadow Strip on Adjacent Floor Tiles:** Every floor tile immediately **south** (and 2–3 pixels **east**) of any solid wall, pillar, or cliff MUST automatically render a 3-to-4-pixel darkened shadow strip (using a darker palette ramp, never harsh black). This single trick turns flat 2D grids into breathtaking, grounded 3D-feeling Zelda temples.

### 3.3 Seamless Terrain Borders (16-State Cardinal Auto-Tiling)

All transitions between Grass ↔ Cobblestone Road, Grass ↔ Riverbank, Temple Floor ↔ Pit/Drop-off, and Intact Floor ↔ Dug Rubble MUST use smooth 16-state auto-tiled rounded border tiles—never abrupt hard square edges meeting each other.

* **Riverbanks & Water:** Deep azure center → teal shallow edge → animated 3-frame white shore foam synced directly to `AudioVisSync.water_swell` → mossy earthen embankment lip.
* **Stairs & Bridges (`z = 0..3`):**
  * Front stairs show alternating crisp light top treads and dark risers with carved side stone banisters.
  * Elevated bridges (`BridgeSpan`) cast a clear shadow across the `z = 0` floor or water directly underneath so players immediately read depth.

### 3.4 Destructible Dungeon Walls & Dug Floor Readability

Each of the 4 diggable wall materials must be readable in 0.1 seconds with zero floating text:

* **Soft Ruin Earth:** Warm ochre packed soil with tiny root strands and embedded pebbles (looks clearly diggable).
* **Cracked Sandstone:** Matches temple sandstone blocks, marked by unmistakable diagonal dark fracture lines that widen cleanly across damage variants (`hp_variant 0 → 1 → 2`).
* **Dense Basalt:** Heavy blue-charcoal volcanic masonry reinforced with dark iron rivets; chips glow bright orange-white on pickaxe impact.
* **Ancient Obsidian Vault:** Glossy deep violet-black blocks inlaid with faint golden ancient runes that pulse brighter with every valid Tier 3/4 strike.
* **Excavated Floor (`TILE_FLAG_DUG_OPEN`):** Breaking any wall transforms it into a recessed dug rubble floor bordered by small broken stone crumbs along its edges so dug tunnels visually pop against original temple halls.

## 4. Intentional World & Dungeon Placement Laws (Anti-Confetti Rule)

Never scatter trees, chests, torches, or pillars randomly across a grid. Every room in `assets_src/maps/` (JSON ASCII-grid + metadata) must follow strict classic Zelda level-design composition:

### 4.1 Dungeon Room Composition Rules

* **Architectural Framing:** Every dungeon entrance, staircase (`TILE_STAIRS_UP/DOWN`), and Relic Vault doorway MUST be framed symmetrically by twin carved pillars and wall-mounted flickering torches/braziers.
* **Pac-Man / Zelda Loop Connectivity:** Every hand-crafted `48×48` dungeon floor MUST be designed with interconnected chase loops and side alleys—never single dead-end linear hallways where a Stalker traps a player with zero counterplay.
* **Corridor Width Law:**
  * Primary temple hallways & sanctuaries: **2 to 4 tiles wide** (clean room for 3-hit combos, Stalker jukes, and Y-sorted pillars).
  * Secret passages & diggable shortcuts: **1 tile wide** (crisp Pokémon grid tension).
* **Visual Foreshadowing (Zelda Secret Room Craft):** Never hide a secret gem chamber behind a completely unmarked wall. Always place subtle environmental clues adjacent to breakable secret walls—2 tiny fallen pebbles on the floor, an asymmetrical unlit torch sconce, a faint crack in the mortar, or a floor tile pattern pointing directly at the seam.
* **Torch Rhythm & Darkness Framing:** Space permanent dungeon torches roughly **8–10 tiles apart** along major hubs and intersections so the 7-tile player torch radius creates dramatic pools of warm golden light separated by tense shadowy stretches where Stalkers prowl.

### 4.2 Village Overworld Composition Rules

* **Spacious Sightlines (Zero Congestion):** Main cobblestone roads are **3 tiles wide** connecting the Central Plaza to the 5 landmarks: Ancient Temple (North Cliff, multi-elevation stairs), Village Gym (East Arena), Blacksmith Forge & Soup Pavilion (Central Market), Lina's Tailor & Oren's Carpenter (West Lane), and the 4 Player Cottage Plots (South Meadow).
* **Natural Organic Grouping:** Group trees, bushes, and flower patches in cohesive clusters framing property borders, cliff edges, and the riverbank—never drop random solitary trees in the middle of walking paths.
* **Living Landmark Dressing:** Every shop has unmistakable visual props right outside its door—glowing anvil & weapon rack outside Bram's Forge, steaming clay soup cauldron & wooden stools at Nani Tara's Pavilion, colorful hanging tunic banners outside Lina's Tailor, and crossed stone shields flanking the Village Gym entrance.

## 5. Mandatory Visual Self-Audit & Inspection Gate (Before Every `builds/vN/` Publish)

You are strictly forbidden from shipping `builds/v1/` (or any visual update) blindly without inspecting actual rendered output. Every asset build MUST run a headless visual verification pass outputting zoomed PNG inspection sheets into `build/visual_audit/` (gitignored):

* **`audit_anim_strips_8x.png`:** Renders 8× nearest-neighbor zoomed horizontal strips of every frame of `ANIM_IDLE`, `ANIM_WALK`, `ANIM_SWORD_1/2/3`, `ANIM_PICKAXE_DIG`, and all Stalkers over a neutral checkerboard background with a red 1-pixel crosshair marking `(anchor_x, anchor_y)`.
* **`audit_tileset_8x.png`:** Renders all ground tiles, 16-state auto-tiles, walls with cast shadows, stairs, bridges, and destructible crack tiers tiled together in a 4×4 test patch to prove zero seams and zero noisy tiling artifacts.
* **`audit_village_4x.png` & `audit_dungeon_4x.png`:** Renders full actual in-engine `320×240` frames (scaled 4× nearest-neighbor) of the Village Plaza, Temple Stairs, Dungeon Floor 1 (with torches, cracked walls, Stalker, and dimmed explored memory), and 4-way split-screen (`audit_split4_4x.png`).

### Mandatory Automated + Visual Rejection Checks

Before committing or building `builds/vN/` for GitHub Pages, verify ALL SIX:

* [ ] **Zero Mixels / Zero AA / Palette Cap:** `rpak_packer` confirms at most 16 unique colors per Tier 1 sprite, binary alpha, even width, and zero orphan noise.
* [ ] **True Frame-by-Frame Deltas:** Automated pixel-diff check verifies consecutive animation frames actually contain intentional pixel/sub-pixel movement (catches lazy duplicate frames!) while keeping feet locked to `(anchor_x, anchor_y)`.
* [ ] **Silhouette Readability Test:** Viewing `audit_anim_strips_8x.png` at 1× scale (actual size), the Hero, Sword edge arc, Pickaxe, Villagers, and all 3 Stalkers are instantly recognizable by silhouette alone.
* [ ] **Layer 1 vs. Layer 3 Contrast Separation:** Walkable floor tiles stay noticeably calmer and softer than characters, chests, gems, and cracked walls—zero visual soup on `160×120` 4-way split-screen quadrants.
* [ ] **Cast Wall Shadows & Y-Sorting Verified:** Characters visibly walk behind temple pillars and roofs and in front of walls below them; every wall casts its 3–4 pixel southern shadow onto the floor cleanly.
* [ ] **Title & Dialogue Compliance:** Title screen displays **`Zaid Asim`** cleanly with zero slogans; dialogue boxes are pure Pokémon-style bottom stone/classic boxes with zero portraits and zero speech blips.
