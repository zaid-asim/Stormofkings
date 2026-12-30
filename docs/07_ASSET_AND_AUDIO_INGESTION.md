Asset & Audio Ingestion Directive (docs/07_ASSET_AND_AUDIO_INGESTION.md)
Document Status: v1.0 — Binding Pipeline for Ingesting External Pixel Art & Reference Audio Packs
Enforcement: Zero Raw PNGs, Zero Raw Audio in Runtime — 100% Native C99 4bpp Indexed Transcoding & Procedural Synth Recreation

## 1. Core Mandate: Zero Raw PNGs, Zero Raw Audio — 100% Native C99 Transcoding

* **DO NOT** ship or load raw PNG files (which waste ~14 MB+ and break runtime customization) and **DO NOT** ship raw WAV/OGG/MP3 audio files.
* **REQUIRED (Visuals):** Analyze all zips, select the highest-quality 3/4 top-down assets, and build a deterministic Python ingestion tool (`tools/ingest_packs.py`) that reads every exact pixel of the selected sprites/tiles, unifies them into our master hue-shifted 16-color semantic palettes, snaps their foot anchors, packs them cleanly into our native C99 4bpp indexed pixel format (2 pixels/byte) + per-frame RLE4 inside `assets_tier1.rpak` (and/or `const uint8_t` C99 pixel matrices in `assets_src/`), so our C99 engine renders every single pixel natively with full runtime customization and palette effects—shrinking megabytes down to under 450 KB.
* **REQUIRED (Audio — Now or Whenever Audio Files Are Added):** Analyze any reference music/SFX audio files using Python DSP/transcription tools (`basic-pitch` + `librosa` + `scipy`) and re-implement the exact melodies, harmonies, tempos, and sound effects inside our 100% procedural C99 synth engine (`src/audio/`) with 0 KB of shipped audio files.

## 2. Step 1 — Deep Audit & Selection Report (Before Writing Any Engine Data)

Unzip all files into a gitignored staging workspace (`build/raw_unpacked/`), inspect every directory, sprite sheet, tile grid, audio file, and license text, and produce `docs/INGESTION_PLAN.md` + `docs/ASSETS_LICENSES.md`:

* **License Audit (`docs/ASSETS_LICENSES.md`):** Extract and summarize every `LICENSE*` / `README*` file from all packs (CC0, CC-BY, commercial permission, attribution text required, redistribution restrictions).
* **Perspective & Quality Filtering:**
  * **STRICTLY REJECT** all isometric FX, tiles, and sprites (incompatible with our 3/4 oblique Zelda grid).
  * **STRICTLY REJECT** duplicate, blurry, mismatched-style, or irrelevant files (e.g., sci-fi/modern props, huge splash banners).
  * **SELECT THE BEST MATCHES** for our game's exact roster:
    * Hero & 20 Named + 12 Ambient Villagers (4-direction idle/walk/attack/dig + modular hair/hat/cloak layers if present).
    * Dungeons & Village Tiles (70/20/10 calm floors, 3/4 walls with cast shadows, stairs, bridges, river shore, trees, village buildings, 4 destructible rock/earth tiers, chests, gems).
    * Stalkers (Hunter, Trapper, Lurker), 4 Minor Mobs (Slime, Scarab, Bat, Bone Guard), and 5 Village Gym Guardians.
    * Combat & World FX (sword slash smears, thrust/spin arcs, hit sparks, pickaxe rock shatter chips, torch flame, dust puffs, water splashes, soup steam, downed/revive aura).
* **Multi-Tier Resolution Cataloging:**
  * Separate 16×16 / 16×24 assets for Tier 1 (Primary Target — JioPhone, STB, HTML5 `builds/vN/`).
  * Catalog any high-res 32×32 (Tier 2) and 64×64 (Tier 3 PC HD) top-down versions into `assets_src/manifest.json` right now (do not discard them; keep them indexed for Tier 2/3 builds later).
  * If an ideal sprite/FX only exists in 32×32 or 64×64 inside the zip and lacks a 16×16 version, cleanly grid-downsample it using nearest-neighbor / mode-pooling pixel-snap (**NEVER** bilinear/bicubic blur!) followed by crisp silhouette cleanup so zero mixels or fuzzy edges appear.

## 3. Step 2 — Pixel-Exact C99 Transcoder (`tools/ingest_packs.py`)

Write `tools/ingest_packs.py` (Python + Pillow + NumPy) to convert every selected sprite sheet, tile, and FX strip into clean native C99 indexed pixel matrices ready for `tools/rpak_packer`:

### Mandatory Visual Processing Rules

* **Unified Perceptual Palette Remapping (OKLab / CIELAB):**
  * Never keep clashing palettes from different artists. Map all selected assets onto **Zaid Asim**'s Master Hue-Shifted 16-Color Palette Banks using perceptual OKLab / CIELAB color distance (zero harsh pure `#000000` outlines on floors; cohesive warm-light / cool-shadow harmony across all packs).
  * Enforce hard binary alpha (`alpha < 128 → Index 0` transparent; `alpha >= 128 →` opaque `Index 1..15`).
* **Semantic Slot Mapping for Runtime Customization (Hero & Villagers):**
  * Automatically cluster and map character pixels into our locked semantic slots:
    * `Index 0`: Transparent
    * `Index 1`: Deep hue-shifted outline
    * `Indices 2–4`: Skin ramp (swappable via Character Customization!)
    * `Indices 5–8`: Primary tunic/outfit ramp (swappable via Character Customization & Lina's Tailor!)
    * `Indices 9–11`: Boots / belt / leather trim (swappable!)
    * `Indices 12–14`: Steel / gold / gem accents
    * `Index 15`: Pure specular glint / sword cutting edge
  * Result: Every ingested hero and villager sprite becomes 100% runtime-customizable in C99 (skin tone, hair, outfit color, Day/Dusk/Night palette interpolation, white hit-flash) with zero extra sprite memory.
* **Strict Auto-Anchor Foot Alignment:**
  * For every character, villager, mob, Stalker, and Guardian frame, detect the lowest non-transparent pixel row and horizontal mass center, and lock the frame onto exact `(anchor_x, anchor_y)` (`8, 22` on Tier 1 `16×24`) so mixed packs never float, sink, or jitter between frames.
* **Frame-Deduplication & Smooth Animation Preservation:**
  * Preserve every authentic animation frame from the selected sheets; map them cleanly through normalized `anim_phase` (`0..255`).
  * Support frame-index indirection so identical frames can share compressed RLE4 data.
  * Enhance short idle/sword/pickaxe loops with clean sub-pixel breathing highlights, natural 2-frame eye blinks, and pixel-by-pixel Index 15 blade edge glints (`docs/06_VISUAL_CRAFTSMANSHIP.md`).
* **Strict Output Size & Visual Audit Gate:**
  * Compile all Tier 1 ingested visuals into `assets_tier1.rpak` (target under 450 KB total).
  * Output side-by-side zoomed PNG comparison strips into `build/ingestion_audit/` (`original_vs_c99_4bpp_8x.png`, `audit_village_4x.png`, `audit_dungeon_4x.png`, `audit_split4_4x.png`) and visually inspect them before publishing `builds/vN/`.

## 4. Step 3 — Audio-to-C99 Synth Recreation Pipeline (`tools/transcribe_audio.py`)

Whenever music or SFX audio files (`.wav`, `.ogg`, `.mp3`) are present (now or in future drops), **DO NOT** copy them into the game. Instead, build `tools/transcribe_audio.py` to analyze and faithfully re-synthesize them in pure fixed-point C99 (`src/audio/`):

### A. Music Transcription (Audio → C99 `NoteEvent` Pattern Tables)
* Run Spotify `basic-pitch` (or polyphonic pitch/onset fallback if unavailable) + `librosa` beat/tempo & chroma key detection on each reference music track.
* Separate extracted MIDI notes into clean voices by pitch register & timing:
  * Melody Lead → Engine A (FM Ocarina / Flute / Brass / Organ).
  * Arpeggios / Chords → Engine B (Karplus-Strong Acoustic Harp / Lute).
  * Bassline → Engine C (Filtered Triangle/Saw Cello Bass).
  * Percussion Onsets (HPSS) → Engine D (LFSR + Pitch-Swept Temple Drums / Shakers).
* Quantize onto the 16th-note grid, compress repeating 4-bar motifs into reusable `Pattern` + `SongSection` C99 arrays (`3–6 KB` per full track), and keep organic fades & indoor LPF sweeps (`docs/03_SYNTH_SPEC.md` v2.0).

### B. SFX Reverse-Engineering (Audio → C99 DSP Patch Recipes)
* Analyze duration (ms), amplitude ADSR, fundamental pitch sweep (`f_start → f_end`), spectral centroid, harmonic-to-noise ratio (HNR), and dominant partials to generate parameterized C99 DSP recipes (`src/audio/sfx_patches.c`).

### C. A/B Audio Verification
* Render dev-only offline comparison `.wav` files in `build/audio_audit/` (gitignored) from the pure C99 synth and report tempo, key, voice count, and ROM byte size.

## 5. Immediate Action Order
1. Add `raw_packs/`, `build/raw_unpacked/`, `build/ingestion_audit/`, and `build/audio_audit/` to `.gitignore`.
2. Inspect all zip files, generate `docs/ASSETS_LICENSES.md` and `docs/INGESTION_PLAN.md` listing every selected file (and every rejected isometric/duplicate file).
3. Build `tools/ingest_packs.py` (and `tools/transcribe_audio.py` for audio inside the zips), transcode selected assets into native C99 4bpp `.rpak` data, run the zoomed visual self-audit, and publish upgraded `builds/vN/` live to GitHub Pages.
