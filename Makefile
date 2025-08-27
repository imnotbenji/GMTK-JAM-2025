# config

include .env

TARGET  ?= $(shell uname -s)
CONFIG  ?= Debug
PROJECT ?= game

# paths

SRC = src
BIN = bin
LIB = libs
AST = assets

OUT = $(BIN)/$(PROJECT)
PKG = .

ifeq ($(TARGET), Web)
	PROJECT = index

	OUT = $(BIN)/$(PROJECT).html
	PKG = $(PROJECT).data $(PROJECT).html $(PROJECT).js $(PROJECT).wasm
endif

# compiler

CC  ?= 
CXX ?= 

C_STD   = c11
CXX_STD = c++17

C99FLAGS = 
CXXFLAGS = 
CPPFLAGS =
LDFLAGS  =

C99FLAGS += -std=$(C_STD)
CXXFLAGS += -std=$(CXX_STD)

C99FLAGS += $(CPPFLAGS)
CXXFLAGS += $(CPPFLAGS)

ifeq ($(CONFIG), Debug)
	CPPFLAGS += -Wall
	CPPFLAGS += -Wno-deprecated-declarations
	CPPFLAGS += -fno-omit-frame-pointer
	CPPFLAGS += -g
	CPPFLAGS += -O0

	C99FLAGS += -DDEBUG

ifeq ($(TARGET), Darwin)
	CPPFLAGS += -fsanitize=address
endif
endif

ifeq ($(CONFIG), Release)
	CPPFLAGS += -O2
endif

ifeq ($(TARGET), Windows)
ifeq ($(shell uname -s), Linux)
	C99FLAGS += -static-libgcc
	CXXFLAGS += -static-libstdc++
endif
endif

ifeq ($(TARGET), Web)
	CC  	= emcc
	CXX 	= em++
    AR  	= emar
endif

# linker

ifeq ($(TARGET), Web)
	LDFLAGS += -s MIN_WEBGL_VERSION=2
	LDFLAGS += -s FULL_ES3=1
	LDFLAGS += -s ALLOW_MEMORY_GROWTH
	LDFLAGS += -s EXPORTED_RUNTIME_METHODS=['cwrap','setValue','getValue']
	LDFLAGS += -sFORCE_FILESYSTEM=1
	LDFLAGS += --preload-file $(AST)
	LDFLAGS += --shell-file $(AST)/emscripten/shell.html
endif

ifeq ($(CONFIG), Release)
ifeq ($(TARGET), Windows)
	LDFLAGS += -mwindows
endif
endif

# libs
 
DLL_SRC =

CGLM_DIR   = $(LIB)/cglm
CGLTF_DIR  = $(LIB)/cgltf
CIMGUI_DIR = $(LIB)/cimgui
CJSON_DIR  = $(LIB)/cjson
SDL_DIR	   = $(LIB)/sdl
SPALL_DIR  = $(LIB)/spall
STB_DIR    = $(LIB)/stb
TINI_DIR   = $(LIB)/tini

CGLM_CPPFLAGS 	= 
CGLTF_CPPFLAGS 	= 
CIMGUI_CPPFLAGS = -I$(realpath $(CIMGUI_DIR))
CJSON_CPPFLAGS 	= -I$(realpath $(CJSON_DIR))
SDL_CPPFLAGS 	= -I$(realpath $(SDL_DIR)/include)
SPALL_CPPFLAGS 	=
STB_CPPFLAGS 	=
TINI_CPPFLAGS 	=

CGLM_LDFLAGS   = 
CGLTF_LDFLAGS  = 
CIMGUI_LDFLAGS = $(abspath $(BIN)/$(CIMGUI_DIR)/libcimgui.a)
CJSON_LDFLAGS  = $(abspath $(BIN)/$(CJSON_DIR)/libcjson.a)
SDL_LDFLAGS    =
SPALL_LDFLAGS  =
STB_LDFLAGS    =
TINI_LDFLAGS   =

CPPFLAGS += $(CGLM_CPPFLAGS)
CPPFLAGS += $(CGLTF_CPPFLAGS)
CPPFLAGS += $(CIMGUI_CPPFLAGS)
CPPFLAGS += $(CJSON_CPPFLAGS)
CPPFLAGS += $(SDL_CPPFLAGS)
CPPFLAGS += $(SPALL_CPPFLAGS)
CPPFLAGS += $(STB_CPPFLAGS)
CPPFLAGS += $(TINI_CPPFLAGS)

LDFLAGS += $(CGLM_LDFLAGS)
LDFLAGS += $(CGLTF_LDFLAGS)
LDFLAGS += $(CIMGUI_LDFLAGS)
LDFLAGS += $(CJSON_LDFLAGS)
LDFLAGS += $(SDL_LDFLAGS)
LDFLAGS += $(SPALL_LDFLAGS)
LDFLAGS += $(STB_LDFLAGS)
LDFLAGS += $(TINI_LDFLAGS)

ifeq ($(TARGET), Windows)
	DLL_SRC += $(shell find $(LIB) -type f -name '*.dll')
	LDFLAGS += -lmingw32

	SDL_LDFLAGS += -L$(SDL_DIR)/win64/lib -lSDL3
endif

ifeq ($(TARGET), Darwin)
	DLL_SRC += $(shell find $(LIB) -type f -name '*.dylib')
	DLL_SRC += $(shell find $(LIB) -type f -name '*.a')

	SDL_LDFLAGS += -L$(SDL_DIR)/osx -lSDL3 -Wl,-rpath,@executable_path/$(SDL_DIR)/osx
endif

ifeq ($(TARGET), Web)
	DLL_SRC += $(shell find $(LIB) -type f -name '*.a')

	SDL_LDFLAGS += -L$(SDL_DIR)/web -lSDL3 -Wl,-rpath,@executable_path/$(SDL_DIR)/web
endif

# includes

INC =

INC += $(realpath $(shell find $(SRC) -type d))
INC += $(realpath $(shell find $(LIB) -type d))

INCLUDES = $(addprefix -I, $(INC))

# sources

C99_SRC = $(shell find $(SRC) -name "*.c")
CXX_SRC = $(shell find $(SRC) -name "*.cc")

C99_OBJ = $(C99_SRC:%.c=$(BIN)/%.o)
CXX_OBJ = $(CXX_SRC:%.cc=$(BIN)/%.o)

OBJ = $(C99_OBJ) $(CXX_OBJ)
DEP = $(OBJ:%.o=%.d)

# rules

.PHONY: all config bin dirs assets libraries cimgui cjson build run package commands clean

ifeq ($(CI),)
    RUN_TARGET = run
else
    RUN_TARGET =
endif

all: config bin assets libraries cimgui cjson time-build commands $(RUN_TARGET)

config:
	@echo ""
	@echo "⚡ Build Settings ______________________"
	@echo ""
	@echo "    SYSTEM_PROCESSOR                     $(shell uname -p)"
	@echo "    HOST_SYSTEM_NAME                     $(shell uname -s)"
	@echo ""
	@echo "    BUILD_TYPE                           ${CONFIG}"
	@echo ""
	@echo "    C_STANDARD                           $(C_STD)"
	@echo "    C_COMPILER_VERSION                   $(shell $(CC) --version | head -n 1)"
	@echo "    C_COMPILER                           $(CC)"
	@echo ""
	@echo "    CXX_STANDARD                         $(CXX_STD)"
	@echo "    CXX_COMPILER_VERSION                 $(shell $(CXX) --version | head -n 1)"
	@echo "    CXX_COMPILER                         $(CXX)"

bin:
	@mkdir -p $(BIN)

assets: | bin
	@echo "\n📦 Assets ______________________________"
	@rsync -a --include '*/' "$(AST)" "$(BIN)"
	@cd $(AST) && tree --noreport | grep -v '^\.'

libraries: $(DLL_SRC) | bin
	@echo "\n📗 Libraries ___________________________"
	@if [ "$(TARGET)" = "Windows" ]; then \
		rsync -a --include '*/' --exclude '*' "$(LIB)" "$(BIN)"; \
		for dll in $^; do \
			cp "$$dll" "$(BIN)/"; \
			echo "    $$dll"; \
		done; \
	else \
		mkdir -p "$(BIN)/libs"; \
		rsync -av --include '*/' --include '*.dll' --include '*.dylib' --include '*.a' --exclude '*' "$(LIB)/" "$(BIN)/libs/"; \
		echo "\n"; \
	fi

cimgui: | libraries
	@$(MAKE) --no-print-directory -C $(CIMGUI_DIR) CXX=$(CXX)  CC=$(CC) AR=$(AR) OUT=$(realpath $(BIN)/$(CIMGUI_DIR)) SDL_DIR=$(realpath $(SDL_DIR))

cjson: | libraries
	@$(MAKE) --no-print-directory -C $(CJSON_DIR) CXX=$(CXX) CC=$(CC) AR=$(AR) OUT=$(realpath $(BIN)/$(CJSON_DIR))

dirs: | bin
	@rsync -a --include '*/' --exclude '*' "$(SRC)" "$(BIN)"

build: dirs $(OBJ)
	@$(CXX) -o $(OUT) $(CXXFLAGS) $(OBJ) $(LDFLAGS) && \
	echo "\n⭐ Build success!" || \
	echo "\n❌ Build failed!"

$(C99_OBJ): $(BIN)/%.o: %.c
	@$(CC) -o $@ -c $< $(C99FLAGS) $(INCLUDES) -MMD -MP

$(CXX_OBJ): $(BIN)/%.o: %.cc
	@$(CXX) -o $@ -c $< $(CXXFLAGS) $(INCLUDES) -MMD -MP

run: 
	@echo "\n🎮 Starting the game...\n"
	@if [ "$(TARGET)" = "Web" ]; then \
		emrun $(PROJECT).html --no_browser --port 8080; \
	elif [ "$(TARGET)" = "Windows" ]; then \
		cmd.exe /C start $(OUT); \
	else \
		$(OUT); \
	fi 

package: build
	@cd $(BIN) && zip -r $(PROJECT)_$(TARGET).zip $(PKG)
	@echo "\n📬 Game packaged & ready-to-ship!"

commands:
	@rm -rf compile_commands.json
	@make --no-print-directory --always-make --dry-run CC=clang CXX=clang++ \
	 | grep -wE 'clang|clang\+\+' \
	 | grep -w '\-c' \
	 | jq -nR --arg dir "$$(pwd)" '[inputs | {directory: ($$dir + "/$(BIN)"), command:., file: ($$dir + "/" + (match(" ([^ ]*\\.(cc|c))").string[1:])), output: ($$dir + "/$(BIN)/" + (match(" ([^ ]*\\.(cc|c))").string[1:] | sub("\\.(c|cc)$$"; ".o")))}]' \
	 > compile_commands.json
	@echo "\n💿 Refreshed compile commands!"

time-%:
	@START_TIME=$$(date +%s%3N); \
	$(MAKE) --no-print-directory $*; \
	END_TIME=$$(date +%s%3N); \
	ELAPSED_TIME=$$(echo "$$END_TIME $$START_TIME" | awk '{print ($$1 - $$2)}'); \
	echo "⏰ Completed in $$ELAPSED_TIME ms"

clean:
	@rm -rf $(BIN)
	@echo "\n🔥 Purged files!"

-include $(DEP)

