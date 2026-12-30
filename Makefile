CC        ?= gcc
EMCC      ?= emcc
PYTHON    ?= python3
BUILD_VER ?= v13
WASM_DIR  := builds/$(BUILD_VER)

ifeq ($(filter v1 v2 v3 v4 v5,$(BUILD_VER)),)
WASM_PRELOAD :=
else
WASM_PRELOAD := --preload-file $(WASM_DIR)/assets_tier1.rpak@assets_tier1.rpak
endif

C99_FLAGS := -std=c99 -Wall -Wextra -Werror -pedantic -Wconversion -Wshadow -O2
INC_FLAGS := -Isrc -Isrc/core -Isrc/hal -Isrc/assets -Isrc/gfx -Isrc/audio -Isrc/persist -Isrc/input -Isrc/net

CORE_SRCS := \
	src/core/arena.c \
	src/core/mod_flowfield.c \
	src/core/world_maps.c \
	src/core/npc_data.c \
	src/core/mod_sim.c \
	src/persist/mod_persist.c \
	src/input/mod_input.c \
	src/net/mod_net.c \
	src/assets/mod_assets.c \
	src/gfx/render_sw_4bpp.c \
	src/audio/mod_audio.c

SERVER_SRCS := \
	src/core/arena.c \
	src/core/mod_flowfield.c \
	src/core/world_maps.c \
	src/core/npc_data.c \
	src/core/mod_sim.c \
	src/persist/mod_persist.c \
	src/input/mod_input.c \
	src/net/mod_net.c \
	src/server/server_main.c

.PHONY: all maps assets test san audit wasm pc server previews clean

all: maps assets audit test san server wasm

maps:
	$(PYTHON) tools/map_compiler.py

assets:
	mkdir -p build $(WASM_DIR)
	$(PYTHON) tools/gen_tier1_art.py
	$(CC) $(C99_FLAGS) tools/rpak_packer.c -o build/rpak_packer
	./build/rpak_packer assets_src/manifest.json $(WASM_DIR)/assets_tier1.rpak src/assets/asset_ids.h

audit:
	@echo "=== Forbidden-Symbol Audit (src/core/ src/audio/ src/net/) ==="
	@if grep -rnE "malloc|calloc|realloc|free\(|float |double |sinf|cosf|sqrtf|math\.h|SDL_|windows\.h|__attribute__" src/core/ src/audio/ src/net/; then \
		echo "FAIL: forbidden symbol found"; exit 1; \
	else \
		echo "PASS: zero forbidden symbols"; \
	fi

test:
	mkdir -p build
	$(CC) $(C99_FLAGS) $(INC_FLAGS) $(CORE_SRCS) tests/test_runner.c -o build/test_runner
	./build/test_runner

san:
	mkdir -p build
	$(CC) -std=c99 -Wall -Wextra -Werror -pedantic -Wconversion -Wshadow -g -O1 -fsanitize=address,undefined $(INC_FLAGS) $(CORE_SRCS) tests/test_runner.c -o build/test_runner_san
	./build/test_runner_san

wasm:
	mkdir -p build/wasm $(WASM_DIR)
	@if [ ! -f "$(WASM_DIR)/assets_tier1.rpak" ] && [ -f "builds/v1/assets_tier1.rpak" ]; then \
		cp builds/v1/assets_tier1.rpak $(WASM_DIR)/assets_tier1.rpak; \
	fi
	@for f in $(CORE_SRCS); do \
		out=build/wasm/$$(basename $$f .c).o; \
		$(EMCC) $(C99_FLAGS) $(INC_FLAGS) -c $$f -o $$out || exit 1; \
	done
	$(EMCC) -std=gnu99 -Wall -Wextra -Werror -Wconversion -Wshadow -O2 $(INC_FLAGS) -c src/hal/hal_wasm.c -o build/wasm/hal_wasm.o
	$(EMCC) -O2 build/wasm/*.o \
		-s WASM=1 \
		-s EXPORTED_FUNCTIONS='["_main","_wasm_audio_pull","_wasm_set_players","_wasm_audio_init","_wasm_alloc_rpak","_wasm_start_game"]' \
		-s ALLOW_MEMORY_GROWTH=0 \
		-s TOTAL_STACK=262144 \
		-s INITIAL_MEMORY=2097152 \
		$(WASM_PRELOAD) \
		-o $(WASM_DIR)/zaid_asim.js

pc:
	mkdir -p build
	$(CC) $(C99_FLAGS) -DRPAK_DEFAULT_PATH=\"$(WASM_DIR)/assets_tier1.rpak\" $(INC_FLAGS) $(CORE_SRCS) src/hal/hal_pc_sdl.c $$(pkg-config --cflags --libs sdl2) -o build/zaid_asim

server:
	mkdir -p build
	$(CC) $(C99_FLAGS) $(INC_FLAGS) $(SERVER_SRCS) -o build/zaid_asim_server

previews:
	mkdir -p build
	$(CC) $(C99_FLAGS) -DRPAK_DEFAULT_PATH=\"$(WASM_DIR)/assets_tier1.rpak\" $(INC_FLAGS) $(CORE_SRCS) tools/export_previews.c -o build/export_previews
	./build/export_previews

clean:
	rm -rf build
