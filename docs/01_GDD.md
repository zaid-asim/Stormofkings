PROJECT RELIC — Master Game Design & Technical Architecture Document (docs/01_GDD.md)
Document Status: v1.0 — Standalone Master Specification
Target Architecture: Pure Scratch C99 (Zero Engine Bloat)
Target Platforms: PC (Windows/Linux/macOS), Linux Smart TVs & Set-Top Boxes, JioPhone (KaiOS / WebAssembly), Smartwatches
Core Runtime Targets: Locked 60 FPS | Kilobyte-Scale Simulation RAM | 100% Procedural C Audio | 1–4 Local Split-Screen + Universal Online/LAN Crossplay

## 1. Executive Overview & Core Pillars

### 1.1 What This Game Is

Project Relic (working title) is a classic top-down 2D ancient-world action-adventure and dungeon-heist RPG inspired by the craftsmanship of The Legend of Zelda (GBA era), the crisp grid precision of Pokémon (GBA), the subterranean treasure-hunting thrill of Diamond Rush, and the tense predator evasion of Pac-Man—all anchored by a living, breathing village with Stardew Valley-depth NPCs who actually enter dungeons alongside you.

There are no passive "idle money generators," no generic neon aesthetics, and no stripped-down mobile compromises. Every device—from a high-end PC to a ₹1,500 JioPhone or a living-room set-top box—runs the exact same core C99 simulation and connects to the exact same multiplayer sessions.

### 1.2 The Five Non-Negotiable Pillars

* **Classic Zelda Adventure Atmosphere:** Ancient stone temples, mossy ruins, climbable stair elevations, hidden gem chambers, forged blades, and genuine danger.
* **Ultra-Detailed 2D Pixel Art at Locked 60 FPS:** Rich, hand-crafted 16-bit/64-bit-grade 2D sprites using 4-bit indexed color palettes, Y-sorted elevation depth, palette-cycled water/torches, and liquid-smooth animations with smear frames and hitstop.
* **100% Procedural Code-Generated Music:** Zero MP3 or WAV files. All melodies, harmonies, plucked strings, flutes, percussion, and dynamic chase cues are synthesized in real time through fixed-point C99 DSP math.
* **Universal Controls & 4-Way Split-Screen Anywhere:** Every mechanic fits cleanly onto D-Pad + A + B + Start. Up to 4 players can share a single PC keyboard or TV screen in true 4-way split-screen—and take their entire split-screen couch party online together.
* **Kilobyte-Level Bare-Metal Engineering:** A strict separation between the pure C99 game simulation and tiny platform Hardware Abstraction Layers (`hal.h`) lets weak devices run full multiplayer at 60 FPS while PCs can optionally enhance visuals without breaking crossplay.

## 2. Core Gameplay Loop & The In-Game Day Cycle

The entire game operates on a crisp, tension-building Day Cycle that eliminates endless-grinding fatigue and solves multiplayer dungeon resets cleanly.

### 2.1 The Four-Stage Loop

* **Morning — Village Preparation:** Players wake in their customizable village homes. They check the village notice board, eat hot soup at the stall for temporary delving buffs, forge or upgrade swords/pickaxes at the smithy, spar in the Village Gym, or invite a qualified villager to join their expedition.
* **Midday — The Dungeon Heist:** Players descend into static, hand-crafted ancient temples and subterranean ruin floors. Using Sword (A) and Pickaxe (B), they fight minor ruin creatures, break cracked walls to uncover hidden treasure rooms, collect gems and ancient relics, and evade 2 to 3 relentless Stalkers.
* **Dusk — Greed vs. Survival:** As the sun drops, dungeon lighting shifts via palette tinting and Stalkers grow bolder. Players must decide whether to push one room deeper for a rare vault or sprint back to the exit staircase with their unbanked haul.
* **Midnight — Return Home or Faint:** Players who reach the village and enter their home (or safely exit the dungeon before midnight) bank all loot and advance cleanly to the next day. Anyone still inside a dungeon at 00:00 Midnight faints from exhaustion, wakes up in their village bed the next morning, and drops their unbanked loot from that run.

### 2.2 Clock Mathematics

* **1 In-Game Day:** 12 real-world minutes (from 06:00 Dawn to 00:00 Midnight = 18 in-game hours).
* **Clock Rate:** 1 in-game minute = 0.666 real seconds (40 simulation frames at 60 FPS).
* **Time Phases (Visual & Mechanical Shifts):**
  * **06:00 – 11:59 (Morning):** Bright sunlit palette; shops open; villagers walk to morning stations.
  * **12:00 – 17:59 (Afternoon):** Peak warmth; Gym tournaments active; village companions available at town square.
  * **18:00 – 21:59 (Dusk):** Warm amber palette swap; village lanterns illuminate (palette cycling); villagers gather at the soup stall and temple steps.
  * **22:00 – 23:59 (Late Night Warning):** Deep indigo palette; urgent low-pulse audio motif in dungeons; 2-minute warning indicator on HUD.
  * **00:00 (Midnight Reset):** Dungeon faint trigger; all freshly entered dungeon instances reset/refill for Day N + 1.

## 3. World Architecture, Elevation & Multi-Room Simulation

### 3.1 The Five Core Zones

* **The Village Overworld (64×64 Tiles):** A handcrafted, spacious, non-congested town with wide cobblestone roads, a central river with animated water tiles, a market plaza, residential cottages, a soup pavilion, a blacksmith forge, and terraced hills.
* **The Ancient Village Temple (Multi-Elevation Interior + Exterior):** Positioned on the northern cliff. Players climb stone staircases across 3 elevation levels (Z = 0, 1, 2), walk behind towering carved pillars (Y-sorting), and enter an interior sanctuary housing lore tablets, relic vaults, and the main descent gate into the Endless Ruins.
* **Player Houses (16×12 Tile Interiors):** Each player owns a customizable cottage. Furniture is placed on a strict tile grid (beds, wallpapers, floor rugs, weapon racks, relic pedestals, lanterns). Every key fixture grants a tangible morning bonus (e.g., upgraded bed grants +2 Temporary Stamina/Speed charges; relic pedestal unlocks special villager dialogue and Gym invitations).
* **The Village Gym (24×20 Tile Arena):** Because the dungeons are endless, boss-free heists, the Village Gym delivers structured Boss Combat with zero loot-loss risk. Players (solo, 4-player split-screen, online squads, or with recruited villagers) challenge multi-phase Ancient Guardians for mastery ranks, gold, and cosmetic gear.
* **The Endless Hand-Crafted Dungeons (Floor 1 to Floor ∞ via Modular Hand-Crafted Wing Library):**
  * Rather than messy random noise mazes, the game ships with a rich library of hand-crafted 48×48 Zelda-style Temple Floors designed by hand for maximum architectural beauty, secret wall placements, loop-around corridors (crucial for Pac-Man-style chases), and elevation staircases.
  * **Daily Refill:** Every floor has a deterministic base layout in ROM/Flash. Diggable dirt seams, cracked secret walls, trapped boulders, and treasure chests refill cleanly every new in-game day.
  * **Endless Depth:** Deeper floors remix hand-crafted temple wings with higher-tier stone hardness, richer relic tables, faster Stalkers, and tighter light radii.

### 3.2 Elevation & Stairs System (True 2D Depth)

Every tile stores a 2-bit Elevation Layer (`z = 0, 1, 2, 3`) and a Tile Flag:

* Characters can only collide with walls, entities, or Stalkers on their same elevation `z` (allowing bridges where one player walks under an archway at `z = 0` while another sprints across the bridge at `z = 1`).
* Stepping onto a `TILE_STAIRS_UP` or `TILE_STAIRS_DOWN` smoothly transitions the entity's `z` value while slightly slowing vertical movement speed (from 12 frames/tile to 16 frames/tile) so climbing temple stairs physically feels weighty.
* **3-Pass Renderer per Viewport:**
  * **Ground & Lower Elevation Pass:** Floor tiles, water, shadows, elevation walls.
  * **Y-Sorted Entity & Architecture Pass:** Players, villagers, Stalkers, chests, pillars, and temple facades sorted by `(elevation_z * 1024) + pixel_y`.
  * **Overhead Canopy Pass:** Roof eaves, upper bridge undersides, temple archways, floating dust motes, and light beams.

## 4. Movement, Controls & Combat Specification

### 4.1 Grid-Locked Smooth Movement (Pokémon GBA Precision)

Every actor occupies an authoritative integer tile `(tile_x, tile_y)` and smoothly interpolates across the 16×16 pixel grid at 60 FPS using 8.8 fixed-point math (zero floating-point CPU cost).

* **Standard Walk:** Crosses 1 tile (16 pixels) in 12 frames (0.20 seconds = 5.0 tiles/sec).
* **Dash / Sprint (Village or Stamina Burst):** Crosses 1 tile in 6 frames (0.10 seconds = 10.0 tiles/sec).
* **Input Buffering (Zero Clunkiness):** If a player presses a new direction during the last 4 frames of their current tile step, the engine buffers that turn and immediately chains the next step on the exact arrival frame—producing silky, responsive movement with zero stutter.
* **Tap-to-Turn:** Tapping a direction for fewer than 3 frames pivots the character's facing direction without stepping off the tile, allowing precise sword aiming and wall digging in narrow corridors.

### 4.2 Universal Context-Sensitive Controls (NES / GBA Pattern)

To guarantee identical mastery on a JioPhone keypad, a TV remote (where Back is often hijacked by the OS), a smartwatch, and a PC keyboard, every game action maps to D-Pad + A + B + Start.

| Context | D-Pad | Button A | Button B | Start / Select |
|---|---|---|---|---|
| Dungeon | Smooth Grid Move | Sword (Tap: 3-Hit Combo / Open Chest / Revive Ally) | Pickaxe (Dig soft earth / Break cracked stone) | Pause / Floor Map |
| Village | Smooth Grid Move | Interact (Talk, Drink Soup, Enter Door, Recruit) | Dash / Sprint | Inventory / Sync / House Mode |
| Village Gym | Smooth Grid Move | Sword Combo | Dodge Roll (1-Tile I-Frame Dash) | Arena Menu |
| Menus / Shops | Move Cursor | Confirm / Buy | Back / Cancel | Close All Menus |

#### Device-Specific Input Mapping

* **PC 4-Player Split-Screen Keyboard (Zero Controllers Required):**
  * P1: WASD + F (A) / G (B) + Tab (Start)
  * P2: IJKL + U (A) / O (B) + P (Start)
  * P3: Arrow Keys + RCtrl (A) / RShift (B) + Enter (Start)
  * P4: Numpad 8456 + Numpad 7 (A) / Numpad 9 (B) + Numpad 0 (Start)
  * USB/Bluetooth Gamepads automatically bind to any active player slot.
* **JioPhone (KaiOS):** Physical D-Pad (or 2/4/6/8), OK/5 = A, #/Soft-Right = B, */Soft-Left = Start.
* **TV / Set-Top Box:** Remote D-Pad, OK/Enter = A, Play/Pause or Info (or mapped secondary key) = B, Menu = Start.
* **Smartwatch:** Tight 7×7 tile zoomed camera (no cluttered on-screen D-pad). Tap/hold invisible screen edges (or swipe) to step; tap center = A (Sword/Interact); physical side button or double-tap = B (Pickaxe/Dash).

### 4.3 Combat Feel: 3-Hit Sword Combo, Hitstop & Smear Frames

Because characters stay crisp on the grid, combat feels explosive through frame-accurate timing and visual weight:

| Combo Step | Input Window | Startup | Active Hitbox | Recovery | Visual & Feel |
|---|---|---|---|---|---|
| Hit 1: Quick Slash | Press A | 2 frames | 4 frames (1×3 tile arc in front) | 6 frames | Crisp white 2-frame smear arc; 1.0× weapon damage. |
| Hit 2: Cross Cut | Press A during frames 4–12 | 2 frames | 4 frames (reverse 1×3 arc) | 7 frames | Golden-tinted smear; slight forward lunge animation; 1.2× damage. |
| Hit 3: Relic Thrust / Spin | Press A during frames 4–13 | 4 frames | 6 frames (2-tile reach or 3×3 spin) | 10 frames | High-impact flash + directional sparks + knockback; 1.8× damage. |

* **Hitstop:** Whenever a sword strikes an enemy or a pickaxe shatters a gem vein, the attacker and target freeze for 3 frames (50 ms) while the viewport triggers a 2-pixel micro-shake. This gives 2D pixel combat unmistakable AAA weight.
* **Tool Overlay Architecture:** Swords and pickaxes render as separate animated overlay sprites on top of the character's lunge pose, meaning upgrading from an Iron Sword to an Ancient Relic Blade updates all combat animations using just a few hundred bytes of sprite data.

### 4.4 Pickaxe Digging & Destructible Tile Tiers

Swinging B strikes the tile directly in front of the player:

| Tile Material | Hits Needed (Tier 1 / 2 / 3 / 4 Pickaxe) | Noise Radius | Notes |
|---|---|---|---|
| Soft Ruin Earth | 1 / 1 / 1 / 1 | 4 tiles | Fast tunneling; hides coins and minor traps. |
| Cracked Sandstone | 3 / 2 / 1 / 1 | 7 tiles | Frequently hides secret gem chambers. |
| Dense Basalt | Unbreakable / 4 / 2 / 1 | 10 tiles | Loudest to break—draws Stalkers quickly. |
| Ancient Obsidian Vault | Unbreakable / Unbreakable / 4 / 2 | 12 tiles | Guards rare Relic Chests; encourages veteran + beginner teamwork. |
| Structural Temple Wall | Unbreakable | — | Preserves floor architecture and elevation stability. |

### 4.5 Downed State, Revives & 5-Second Forfeit

When a player's Hearts reach 0:

* **Downed State:** The player collapses onto their current tile, emitting a pulsing distress beacon visible on teammate HUDs and minimaps. Stalkers immediately lose aggro on downed players and resume patrolling (preventing cheap spawn-camping).
* **Rescue & Revive:** Any human teammate (local split-screen or online) or any recruited dungeon-going villager can walk adjacent to the downed player and hold A for 2.0 seconds (120 frames) to revive them at 3 Hearts.
* **5-Second Forfeit Option:** Starting the instant the player goes down, a 5-second timer counts down (5... 4... 3... 2... 1). Once it reaches 0, a prompt unlocks: `Hold B to Forfeit & Return to Village`.
  * Choosing Forfeit drops all unbanked loot from the current dungeon run onto the dungeon floor (where living teammates can still pick it up!) and wakes the player up at their village home.

## 5. Progression, Village Activities & The Village Gym

### 5.1 Bounded Zelda-Style Progression (Anti-Inflation Design)

To prevent high-level players from breaking co-op balance with beginners, progression is bounded and tactile, never inflated to thousands of HP:

* **Health:** Starts at 6 Hearts (12 HP). Maximum 12 Hearts (24 HP) earned by finding Ancient Heart Shards in deep ruins and clearing Village Gym milestones.
* **Swords (4 Tiers):**
  * Bronze Blade (2 DMG)
  * Forged Iron Sword (3 DMG)
  * Temple Knight Blade (4 DMG, wider Hit 3 arc)
  * Sun-Forged Relic Blade (5 DMG, fires a short 2-tile shockwave at full Hearts)
* **Pickaxes (4 Tiers):** Copper, Steel, Ruin-Breaker, Obsidian Cleaver (unlocks harder wall tiers and faster dig swing recovery).
* **Armor / Tunics (4 Tiers + Cosmetics):** Reduces minor mob damage and trims Stalker damage slightly (never making a player invincible to Stalkers). Visual outfits swap via 32-byte 16-color palettes—allowing dozens of unlockable tunics and cloaks at almost zero RAM cost.

### 5.2 Village Activities (Tangible Pre-Run Rituals)

Instead of a complex village economy simulation, the village offers quick, rewarding rituals before every dive:

* **The Soup Pavilion:** Buy and drink freshly cooked bowls with friends (with an animated slurping scene). Each soup grants a 1-Day Buff:
  * Spiced Root Soup: +25% Pickaxe speed.
  * Whisper-Herb Broth: -35% digging/combat noise radius (stealth runs).
  * Iron-Bone Stew: +2 Temporary Shield Hearts.
  * Swift-Ginger Tea: Faster Dash recharge.
* **House Customization:** Spend banked gems to buy wallpapers, tiled floors, beds, lanterns, trophy pedestals, and gear racks. Visiting friends can physically walk inside your house and admire your relic collection.
* **Temple Shrine:** Donate duplicate ancient relics to unlock permanent lore entries and reveal secret wall hints on dungeon maps.

### 5.3 The Village Gym (Co-op Boss Arena)

Located on the eastern side of the village, the Gym hosts 5 Multi-Phase Ancient Guardians (e.g., The Stone Warden, Twin Sand Serpents, The Clockwork Automaton, The Hollow Sentinel, The Obsidian Champion).

* **Zero Loot Risk:** Fainting in the Gym simply resets you to the Gym lobby with zero dropped items.
* **Solo, Couch, Online, or Villager Squads:** Bring up to 3 recruited villagers or human friends into the arena.
* **Dynamic Scaling:** Players select a Challenge Rank (Bronze / Silver / Gold / Master). Guardian HP scales cleanly by `Base_HP * (1.0 + 0.45 * (Party_Size - 1))`, ensuring 4-player split-screen fights stay intense and tactical.

## 6. Living Village: NPC Roster, Deterministic Schedules & Companion AI

### 6.1 Exact NPC Roster (20 Named Villagers)

Twenty distinct villagers give the town rich life while consuming only 1,280 bytes of active RAM (20 × 64 bytes). Each villager has a unique modular sprite + hair/hat overlay + 16-color palette, a personal home, a daily schedule, and reactive dialogue flags.

| Category | Count | Named Roster & Role |
|---|---|---|
| Village Services | 6 | Bram (Blacksmith), Nani Tara (Soup Pavilion Chef), Oren (House Carpenter & Wallpapers), Elder Vael (Village Temple Keeper), Master Kael (Village Gym Director), Lina (Tailor & Tunic Dyer) |
| Recruitable Dungeon Companions | 6 | Rohan (Shield Knight — tanks mobs, prioritizes revives), Mira (Tunnel Scout — fast pickaxe, spots hidden cracked walls), Dax (Relic Hunter — aggressive 3-hit sword combos), Sera (Lantern Bearer — widens light radius & quiets footsteps), Tovin (Trapper — places stun caltrops to slow Stalkers), Yuki (Temple Duelist — high agility, excels in Village Gym bosses) |
| Townsfolk & Story Villagers | 8 | Old Jorin (Retired miner who hints at secret rooms), Kavi & Meera (Village kids chasing frogs near the river), Scribe Arin (Catalogs donated relics), Fenn (Fisherman by the bridge), Garrick (Gate watchman who tracks the midnight bell), Hana (Herbalist supplying soup ingredients), Milo (Traveling rumor-monger) |

### 6.2 Deterministic Schedule Engine

Every villager has a compact ROM schedule table of 4 to 6 daily waypoints. Their position is a pure deterministic function of the Authoritative World Clock, meaning zero network bandwidth is wasted constantly syncing idle villagers.

```c
typedef struct {
    uint16_t start_minute;   // Minutes since 06:00 (0 to 1080)
    uint8_t  room_id;        // Village, Temple, Soup Stall, Home, Gym
    uint8_t  target_x;
    uint8_t  target_y;
    uint8_t  facing_dir;     // 0=N, 1=E, 2=S, 3=W
    uint8_t  activity_anim;  // IDLE, HAMMERING, COOKING, SWEEPING, READING, SPARRING
} ScheduleEntry;

typedef struct {
    uint8_t  npc_id;
    uint8_t  room_id;
    int16_t  tile_x, tile_y;
    uint8_t  move_progress;  // 0..15 sub-pixel step interpolation
    uint8_t  ai_state;       // SCHEDULE, DIALOGUE, FOLLOW_PLAYER, COMBAT, MINE, REVIVE
    uint8_t  assigned_owner; // Player ID if recruited into a dungeon (0xFF = free)
    uint8_t  hp, max_hp;
    uint8_t  friendship_lvl; // 0..10 (loaded per player interaction)
} NpcRuntime; // ~24-64 bytes total
```

* **World-Aware Dialogue:** Instead of one static sentence, dialogue selection checks a 32-bit bitmask of recent events (`FLAG_ESCAPED_STALKER_TODAY`, `FLAG_FOUND_RUBY_VAULT`, `FLAG_CLEARED_GYM_SILVER`, `FLAG_FAINTED_LAST_NIGHT`). Walking past Bram the morning after you barely escaped a Stalker makes him comment on the dents in your blade.

### 6.3 Dungeon-Going Villager Companion AI

When a player recruits one of the 6 Recruitable Companions (requiring Friendship Level 1+, or simply talking to them at the Village Square), they physically follow the player through the Temple Gate into the Dungeon and run a compact Priority Utility State Machine:

* **Priority 1 — Emergency Revive:** If any allied player within 10 tiles enters the Downed State and no Stalker is within 2 tiles, the companion navigates via flow-field to the downed player and performs the 2-second revive.
* **Priority 2 — Stalker Evasion:** If a Stalker enters HUNT within 5 tiles, the companion drops mining, shouts a short speech-bubble warning ("! STALKER!"), and retreats toward the player or nearest pillar (Tovin drops a stun trap to buy 3 seconds).
* **Priority 3 — Combat Assist:** If a minor dungeon mob is within 3 tiles, the companion engages using their role's sword combo.
* **Priority 4 — Smart Mining & Looting:** Mira automatically highlights and digs nearby cracked sandstone walls; other companions follow 2 tiles behind their recruiting player in clean grid-step formation.

## 7. The Stalkers: Sensory Stealth & Flow-Field AI

Stalkers are what elevate the dungeon from a standard tile-crawler into a heart-pounding Pac-Man-meets-Zelda heist. Every dungeon floor spawns 2 Stalkers (Floors 1–3) or 3 Stalkers (Floor 4+).

### 7.1 The Three Stalker Archetypes

| Archetype | Visual Identity | Target Selection Rule | Behavioral Signature |
|---|---|---|---|
| 1. The Hunter | Tall crimson-robed sentinel with glowing eyes | Always pursues the strongest noise source or closest visible player via shortest path. | Relentless direct pursuer; accelerates slightly when in straight corridors. |
| 2. The Trapper | Lean shadow-masked stalker with dual sickles | Computes a target 4 tiles ahead of the pursued player's facing vector (classic Pac-Man Pinky ambush math). | Actively loops around side tunnels to cut off exits and trap greedy miners. |
| 3. The Lurker | Ancient stone-armored phantom | Patrols a tight circuit around the highest-value Relic Vault on the floor. | Dormant/silent until a player breaks a vault wall or crosses its 5-tile cone of vision. |

### 7.2 Three-State Sensory Machine

Each Stalker transitions cleanly across three states, triggering immediate audio shifts in the C99 procedural synthesizer:

* **`STATE_PATROL`:** Moves at 16 frames/tile (slower than the player's 12 frames/tile) along floor waypoints. Music stays atmospheric and tense.
* **`STATE_INVESTIGATE`:** Triggered whenever a player swings a pickaxe or clashes swords within the tile's Noise Radius (sound travels through walls via fast Manhattan distance + wall attenuation). The Stalker moves at 13 frames/tile directly to the noise coordinate, pauses for 1.5 seconds, and scans 4 directions. Freezing behind a pillar lets you survive undetected.
* **`STATE_HUNT`:** Triggered by direct Line-of-Sight (Bresenham grid raycast within 7 tiles) or touching a player. Speed jumps to 10 frames/tile (slightly faster than base walk, forcing players to use Dash, corners, traps, or newly dug shortcuts). The C synth dynamically fades in heavy tribal percussion and bass ostinato. If Line-of-Sight is broken for 6 full seconds, the Stalker drops back to `INVESTIGATE` at the player's last seen tile.

### 7.3 Shared Flow-Field (Dijkstra Grid) for Destructible Mazes

Running individual A* pathfinding for 3 Stalkers while 4 players are actively digging new tunnels every second wastes CPU cycles on weak set-top boxes and JioPhones. Instead, each active Dungeon Room computes a Shared Flow Field:

* A single `uint8_t dist_map[48 * 48]` (2,304 bytes of RAM!) stores the exact shortest step distance from every walkable tile to the active target (loudest player or noise coordinate).
* Whenever a tile is dug open or a target moves to a new tile, a fast C99 Breadth-First Search (BFS) using a fixed integer ring buffer (`uint16_t queue[2304]`) refreshes the flow field in less than 0.2 milliseconds.
* Every Stalker (and reviving villager) simply checks its 4 neighboring tiles (N, E, S, W) and steps onto the lowest `dist_map` number—meaning Stalkers immediately adapt to freshly dug shortcuts with zero lag.

## 8. Multiplayer Asymmetry & State Authority Architecture

(How the engine resolves every conflict when players have different unlocks, levels, gear, scenes, and villager positions.)

This is where most multiplayer RPGs break. Project Relic solves every single edge case cleanly through Four Strict Architectural Laws.

### Law 1: Strict Split Between `SessionWorldState` and `PlayerProfile`

Every piece of data in the game belongs strictly to ONE of two buckets—never blurred:

| Bucket | Who Owns It? | What Lives Inside It? |
|---|---|---|
| `SessionWorldState` (Shared Truth) | The Session Authority (Host device in LAN/Room Code, or Dedicated Server) | Current `day_number`, `world_minute` clock, physical Village buildings/bridges unlocked, exact positions and states of all 20 NPCs, active Dungeon Room tile deltas (which walls are dug, which chests are opened), Stalker states. |
| `PlayerProfile` (Personal Truth) | Each Individual Player (saved to their own `save.bin`) | Player's Max Hearts, owned Swords/Pickaxes/Armor/Outfits, personal Gems & Banked Relics, personal House furniture layout, personal Villager Friendship levels, unlocked Shop Tiers, personal Gym Mastery Ranks. |

### Law 2: How Villager X Is NEVER at Two Places at Once

* **The Problem:** What if Player A's single-player save had Villager Mira in the dungeon, while Player B's save had Mira at the Soup Stall?
* **The Exact Solution:** The moment players connect to a multiplayer session, every client switches to the Session Authority's `world_minute` clock and `NpcRuntime` table.
  * Because all 20 villagers follow deterministic schedules driven by the Authority's clock, Mira is at the exact same `(room_id, tile_x, tile_y)` for every player in the session.
  * If Player A walks up to Mira and recruits her into Dungeon Floor 2, the Authority sets `mira.assigned_owner = Player_A` and moves her out of the Village. If Player B walks into the Village Square looking for Mira, she isn't there—and another villager (or the village notice board) tells Player B: "Mira descended to Floor 2 with Player A."
  * When Player B disconnects and returns to offline solo play, Player B's own solo world clock resumes seamlessly.

### Law 3: Handling Different Unlocks, Open Stores & Rendered Scenes

* **Physical Unlocks (Bridges, Temple Gates, Building Construction):**
  * The physical overworld layout always reflects the Host's `SessionWorldState`. This guarantees zero "invisible wall" desyncs where Player A walks across a repaired bridge that doesn't exist on Player B's screen.
  * **Guest Protection Rule:** Even if a brand-new Level 1 Guest visits a Veteran Host's fully unlocked village, the Guest can freely explore the Temple, enter the Village Gym, and dive into deep floors with the Host. Every gem, relic, and XP/rank the Guest earns saves directly to the Guest's own `PlayerProfile` (`save.bin`).
* **Personal Store Inventory (Why Stores Can Differ Safely):**
  * The Blacksmith's physical door is open based on the Host's `world_minute` (08:00–20:00).
  * However, when Player A and Player B both talk to Bram the Blacksmith, the Shop UI menu is evaluated locally against each player's own `PlayerProfile`. Player A (who already unlocked the Steel Blueprint) sees Tier 3 upgrades; Player B sees Tier 1–2 upgrades and universal consumables (Soups, Torches). Neither player's screen breaks the other's world.
* **Player Houses in Multiplayer:**
  * The Village has 4 designated Player Cottage plots (Plot 0–3). When up to 4 players (split-screen or online) join a session, the Host loads each player's tiny 256-byte `HouseLayout` packet into their assigned cottage plot—so everyone can physically walk into each other's customized houses in the exact same village!
* **Simultaneous Different Scenes (Multi-Room Active Simulation):**
  * What if in 4-way split-screen (or online), P1 is in the Village, P2 is inside the Temple, P3 is in Dungeon Floor 1, and P4 is in the Village Gym?
  * The C99 engine maintains a fixed Active Room Pool (`RoomInstance active_rooms[4]` on local/split-screen devices; up to 16 on dedicated servers).
  * Each player's viewport camera holds a pointer to their current `room_id`. Every frame (60 Hz), the simulation loops only over the currently occupied `active_rooms` (max 4 on a TV/PC, max 1 on a solo JioPhone). Each room occupies just ~6 KB of RAM, so simulating 4 completely different scenes simultaneously takes ~24 KB of RAM total.
  * **Online Midnight Instance Rule:** If the clock hits 00:00 while P1 is still on Dungeon Floor 2 and P2 is entering Floor 2 from the Village, the server marks P1's Floor 2 instance as `EXPIRING` (P1 faints cleanly) and allocates a fresh, refilled Floor 2 (Day N+1) instance for P2. Zero forced kicks, zero corrupted tile states.

### Law 4: Balancing High-Level Gear vs. Basic Gear in Co-Op

When a veteran with a Tier 4 Relic Sword & Obsidian Pickaxe plays beside a beginner with a Tier 1 Bronze Sword & Copper Pickaxe:

* **Bounded Damage Curve:** Starter Sword deals 2 DMG; Max Relic Sword deals 5 DMG (2.5× difference, not 500×). Both players meaningfully contribute to fights and combos.
* **The Stalker Equalizer:** Stalkers deal heavy flat damage (4 Hearts) and trigger stealth panic regardless of gear tier. A veteran cannot mindlessly steamroll a Stalker—both players rely on each other for callouts, baiting, traps, and revives.
* **Complementary Digging Roles:** On deep floors, the veteran's Obsidian Pickaxe breaks tough vault walls while the beginner digs soft earth shortcuts, collects scattered gems, scouts Stalker sightlines, and stays ready to revive.
* **Optional "Fair Play" Toggle:** In the Village Gym or Room Host settings, hosts can toggle Normalize Gear, temporarily equalizing all players to the same Sword/Heart tier for pure skill-based boss runs or friendly speedruns.

## 9. Universal Networking, Save Files & Cross-Device Sync

### 9.1 Transport-Agnostic C99 Packet Protocol

The game engine (`src/net/`) never contains Wi-Fi, Bluetooth, or WebSocket code. It strictly produces and consumes compact binary frames (16 to 32 bytes), handed off to whichever transport layer the platform HAL supports.

```c
// 12-byte Player Input/State Packet (Sent at 20 Hz; interpolated smoothly at 60 FPS)
typedef struct __attribute__((packed)) {
    uint8_t  pkt_type;       // 0x01 = PLAYER_STATE, 0x02 = TILE_DIG, 0x03 = NPC_SYNC
    uint8_t  player_id;      // Global player slot (0..15)
    uint8_t  room_id;        // Current room/instance ID
    uint8_t  elevation_z;    // 0..3
    int16_t  tile_x;
    int16_t  tile_y;
    uint8_t  dir_and_move;   // bits 0-1: facing, bits 2-5: move_progress (0..15), bit 6: dashing
    uint8_t  action_flags;   // sword combo step, digging, downed, reviving
    uint8_t  hp_and_buffs;   // packed HP + active soup icon
    uint8_t  seq_num;        // packet ordering / jitter guard
} NetPlayerPacket;
```

* **Bandwidth Footprint:** Even with 4 players + 3 Stalkers + tile dig events syncing at 20 Hz, total traffic is less than 2.5 KB/second—running smoothly on congested 2G/Edge JioPhone connections, Bluetooth links, and local hotspots.

### 9.2 Supporting Every Connection Method (Including 4-Way Split-Screen Online)

* **Split-Screen Multiplexing:** When 4 friends play split-screen on one PC or TV and join an online Room Code, that device opens one single network socket and sends a tiny Multiplexed Bundle containing up to 4 `NetPlayerPacket` structs (48 bytes total). The server assigns them 4 player slots seamlessly.
* **Connection Modes:**
  * **Direct Wire-to-Wire / Wi-Fi / Phone Hotspot LAN:** Native UDP broadcast discovery on port 47474 (finds nearby hosts automatically with zero internet).
  * **Bluetooth Local Link:** Native RFCOMM / BLE GATT byte stream via `hal_bt.c` on PC, Linux, and Android. *(Technical Reality Note: On KaiOS 2.5/2.6 JioPhones, browser apps cannot access raw Bluetooth sockets; Bluetooth works on packaged privileged KaiOS builds, while standard web JioPhone builds connect effortlessly via Wi-Fi Hotspot or Relay Server.)*
  * **Online Room Code / Self-Hosted Server:** A lightweight, open-source C99/WebSocket relay binary (`relic_server`). Players tap Host Online to get a 4-character Room Code (e.g., `R4K9`) that PC, TV, JioPhone, and Smartwatch players type in to crossplay through any firewall/NAT.

### 9.3 Save Files (`save.bin`) & Cross-Device Sync Codes

* **Offline Binary Save:** Each player's entire profile fits inside a single ~3 KB checksummed binary file (`save.bin` on PC/Linux/STB, IndexedDB/localStorage binary blob on JioPhone/WASM) verified with CRC32 to prevent corruption if a phone battery dies mid-save.
* **Cross-Device Sync Code (PC ↔ JioPhone):**
  * No mandatory email or heavy login required. From the Start Menu, select `Sync Save → Upload`.
  * The client sends the 3 KB binary + a 4-digit PIN to the lightweight Sync API and receives a short Sync Code (e.g., `7A2F-91C`).
  * On your JioPhone or PC, enter `7A2F-91C` + PIN to download your exact character, house, relics, and gear in under 1 second—even on 2G.

## 10. Bare-Metal Technical Execution Spec (C99 Engine, Graphics & Audio)

### 10.1 Strict Runtime RAM Budget

Everything in the active C99 core fits comfortably inside under 512 KB of RAM (leaving massive headroom even on ultra-low-end set-top boxes, smartwatches, and KaiOS WebAssembly heaps):

| Subsystem | Data Contents | RAM Budget |
|---|---|---|
| Software Framebuffer | 320 × 240 × 2 bytes (RGB565 16-bit color) | 150.0 KB |
| Active Room Pool (4 Rooms) | 4 × (48×48 tile IDs + flags + elevation + flow-field `dist_map`) | ~28.0 KB |
| On-Demand Sprite & Tile Cache | Active 4bpp tileset + streamed current animation frames for visible entities | ~64.0 KB |
| Palette Bank | 64 palettes × 16 colors × 2 bytes (RGB565) for day/night & outfit swaps | 2.0 KB |
| Entities (Players, 20 NPCs, Stalkers, Mobs, Particles) | Fixed-size static C arrays (zero malloc/free during gameplay!) | ~16.0 KB |
| Procedural C99 Audio Synth | 8 DSP channels + Karplus-Strong delay buffers + 22 kHz audio ring buffer | ~32.0 KB |
| Netcode & Input Buffers | Packet ring buffers + room sync deltas | ~16.0 KB |
| **TOTAL ENGINE FOOTPRINT** | **Complete running game (1 to 4 simultaneous scenes!)** | **~308.0 KB** |

### 10.2 Graphics Architecture: 4-Way Split-Screen at Zero Extra Pixel Cost

* **Internal Resolution:** Fixed 320×240 RGB565 (GBA-proportioned crispness). Hardware scaling stretches it cleanly with sharp nearest-neighbor pixels to 720p/1080p/4K TVs or shrinks cleanly to 240×320 JioPhone screens.
* **4-Way Split-Screen Math:**
  * 1 Player: `1 × (320×240) = 76,800 pixels/frame`.
  * 4 Players: `4 × (160×120) = 76,800 pixels/frame` (each player sees a crisp 10 × 7.5 tile viewport with a thin 2-pixel dark stone divider).
  * Drawing 4 split-screen players touches the exact same pixel count as drawing 1 player—keeping frame times locked at 60 FPS on weak set-top boxes.
* **4bpp Indexed Color & On-Demand Frame Streaming:**
  * Every sprite is stored as 4 bits per pixel (2 pixels per byte; color 0 = transparent). A 16×16 sprite frame is only 128 bytes.
  * Characters can have 60+ rich animation frames stored in ROM/Flash, while RAM only holds the single active frame currently on screen—streamed on tick into the active sprite cache.
* **Anti-Congestion Visual Rule:** Background ground tiles use lower-contrast harmonious palettes without harsh black outlines; interactive entities (players, Stalkers, cracked walls, gems, villagers) use high-contrast dark outlines and soft drop shadows so small screens remain 100% readable at a glance.

### 10.3 100% Procedural C99 Audio Engine (Zero Audio Files)

All music and sound effects are synthesized live from integer/fixed-point math at 22,050 Hz (16-bit mono/stereo):

* **Channel 1–2 (Melody — 2-Operator FM Synthesis):** Produces expressive flute, ocarina, brass, and ancient bell tones using lookup-table sine waves (`int16_t sin_lut[256]`) and ADSR envelopes.
* **Channel 3–4 (Harmony — Karplus-Strong Plucked Strings):** Uses a tiny ring-buffer low-pass filter (~20 lines of C) to synthesize hyper-realistic acoustic harps, lutes, and dungeon pizzicato strings.
* **Channel 5 (Bass — Filtered Triangle/Saw Synth):** Drives emotional village warmth and deep dungeon tension.
* **Channel 6–7 (Percussion & Ambience — LFSR Filtered Noise + Pitch-Swept Sine):** Generates crisp snares, deep temple war drums, crackling torch fire, sword steel clashes, and pickaxe stone crunches.
* **Dynamic Layering:** Songs are stored as tiny C byte arrays (2–5 KB per full track). When any Stalker switches from `PATROL` to `HUNT`, the C sequencer seamlessly unmutes the percussion and tension bass channels on the very next musical beat—with zero audio cuts.

### 10.4 Hardware Abstraction Layer (`hal.h`)

95% of the codebase (`src/core/`, `src/gfx/`, `src/audio/`, `src/net/`) is strictly portable ISO C99 with zero external dependencies. Porting to a new device requires implementing only one ~150-line file matching `hal.h`:

* `hal_pc_sdl.c` — PC (Windows/Linux/macOS) via minimal SDL2 window/audio/gamepad/sockets.
* `hal_linux_fb.c` — Bare-metal Linux Set-Top Boxes & Smart TVs directly via `/dev/fb0` (or DRM/KMS) + ALSA + `/dev/input/event*`.
* `hal_wasm.c` — JioPhone (KaiOS) & Web via Emscripten compiling to `.wasm` + HTML5 Canvas + WebAudio + WebSockets.
* `hal_watch.c` — Smartwatches using zoomed 7×7 tile viewport + edge-touch/crown input mapping.

---

## Owner Addendum (2026-12-29): Generic Villagers

> **Locked Owner Requirement:** In addition to the 20 named villagers defined in Section 6.1, **generic villagers** must also populate the game so the village feels lively and inhabited.
>
> **Engineering Constraints (per `AGENTS.md` / `docs/05_AI_RULES_AND_GUARDRAILS.md`):**
> - Generic villagers share modular 4bpp body/hair/hat layers with swappable 16-color palettes (no duplicate full spritesheets).
> - Idle paths/positions follow deterministic schedules driven by the authoritative `world_minute` clock (zero wasted 20 Hz network bandwidth).
> - No robotic speech/talking blips or animated flapping dialogue mouths when interacting.
> - Total entity RAM must remain inside the strict Tier 1 budget (≤ 350 KB total; `Actor` ≤ 48 bytes; zero heap allocations after `engine_init()`).
> - Exact count, schedule archetype pool, and ambient dialogue tables to be finalized in `docs/02_ENGINE_SPEC.md` and `docs/04_ART_AND_ANIM.md`.


---

## v1.1 Locked Spec Patches (2026-12-29 — Overrides Above)

See [`PHASE0_LOCKED_DECISIONS.md`](PHASE0_LOCKED_DECISIONS.md) for the full binding patch table:
- **Official Title:** `Zaid Asim` (strict zero-slogan rule).
- **Character Customization:** 8 compact bytes (`body`, `skin`, `hair_style`, `hair_color`, `tunic`, `boots`, `cloak`, `reserved`) + 12-char ASCII name; New Profile, House Mirror, Lina's Tailor Shop.
- **Day/Night & Sleep:** 10 real-world min total (`06:00–17:59` = 7.5 min, `18:00–21:59` = 1.5 min, `22:00–00:00` = 1.0 min). Sleeping heals/buffs/saves and NEVER skips the day. Midnight `00:00` inside a dungeon wakes you safely at Dawn with **100% loot intact** (loot drops only on Downed + 5-sec Forfeit).
- **Mid-Day Dungeon Persistence:** Dug walls & opened chests persist all day across exit/re-entry; reset at `00:00`.
- **Dungeon Dash:** Double-tap same D-Pad direction within `12` ticks → 1-tile Dash (`6t`, `24t` cooldown).
- **Sword Hit 3:** Tiers 1–2 = 2-tile thrust; Tiers 3–4 = `3×3` spin (Tier 4 adds 2-tile shockwave at full Hearts). Active phase locked strictly to `anim_phase 48..144`.
- **Co-op:** Pass-through in 1-tile tunnels; friendly fire OFF; `75t` post-hit i-frames + 1-tile knockback; Gym `B` Dodge Roll (`6t`, `8t` i-frames, `30t` cd); last-pressed diagonal axis wins.
- **Darkness:** Dimmed explored map memory outside `7`-tile radius (`9` with Sera), hiding live Stalkers/mobs.
- **Mobs:** Temple Slime (4 HP, 1 H, 20t), Ruin Scarab (3 HP, 1 H, 14t), Cave Bat (2 HP, 1 H, 12t), Bone Guard (8 HP, 2 H, 16t, frontal block).
- **Economy & Scaling:** Upgrades `150/450/1200` Gems; Soups `25–50`; Furniture/Outfits `40–300`; Floor `F>=4`: `+1` HP per 3 floors (cap 2×), 3 Stalkers, `+15%` Gems/floor (cap `+150%`).
- **Ambient Villagers:** `12` fixed deterministic ROM villagers (`8` Tier 0), silent 1-line text on `A`, soft pass-through/yield, outdoor Village/Soup Stall/Temple steps/Gym crowd. Named villager homes are enterable.
