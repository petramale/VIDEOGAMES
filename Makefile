# Compila lo Studio Videogiochi con GCC (MinGW su Windows, come quello di Dev-C++).
#
#   Windows (prompt dei comandi, con il bin di TDM-GCC nel PATH):  mingw32-make
#   Linux:                                                          make
#   Da Linux verso Windows:  make PIATTAFORMA=windows CC=x86_64-w64-mingw32-gcc CXX=x86_64-w64-mingw32-g++
#
# In alternativa: apri StudioVideogiochi.dev con Embarcadero Dev-C++ e premi F11.

ifeq ($(OS),Windows_NT)
  PIATTAFORMA ?= windows
else
  PIATTAFORMA ?= linux
endif

CC  ?= gcc
CXX ?= g++
RAYLIB   := librerie/raylib/src
OBJ_DIR  := build/$(PIATTAFORMA)
BIN_DIR  := bin

CFLAGS   := -O2 -DPLATFORM_DESKTOP -DGRAPHICS_API_OPENGL_33 -I$(RAYLIB) -I$(RAYLIB)/external/glfw/include -w
CXXFLAGS := -O2 -std=c++17 -Wall -I$(RAYLIB) -Ilibrerie/nlohmann

ifeq ($(PIATTAFORMA),windows)
  ESEGUIBILE := $(BIN_DIR)/StudioVideogiochi.exe
  LDFLAGS    := -static -mwindows -lopengl32 -lgdi32 -lwinmm -lwinhttp -lcomdlg32
  WINDRES    ?= $(patsubst %g++,%windres,$(CXX))
  RISORSE    := $(OBJ_DIR)/studio_rc.o
else
  ESEGUIBILE := $(BIN_DIR)/StudioVideogiochi
  CFLAGS     += -D_GNU_SOURCE -D_GLFW_X11
  LDFLAGS    := -lGL -lm -lpthread -ldl -lrt -lX11
endif

RAYLIB_SRC := rcore rshapes rtextures rtext rmodels raudio utils rglfw
RAYLIB_OBJ := $(addprefix $(OBJ_DIR)/raylib/,$(addsuffix .o,$(RAYLIB_SRC)))
STUDIO_SRC := $(wildcard src/*.cpp)
STUDIO_OBJ := $(patsubst src/%.cpp,$(OBJ_DIR)/%.o,$(STUDIO_SRC))

all: $(ESEGUIBILE) $(BIN_DIR)/Librerie

$(ESEGUIBILE): $(RAYLIB_OBJ) $(STUDIO_OBJ) $(RISORSE)
	@mkdir -p $(BIN_DIR)
	$(CXX) -o $@ $^ $(LDFLAGS)

$(OBJ_DIR)/raylib/%.o: $(RAYLIB)/%.c $(RAYLIB)/config.h
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c $< -o $@

$(OBJ_DIR)/%.o: src/%.cpp src/*.h
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) -c $< -o $@

# Icona dell'eseguibile (logo Elvantis), solo su Windows.
$(OBJ_DIR)/studio_rc.o: risorse/studio.rc risorse/elvantis.ico
	@mkdir -p $(dir $@)
	$(WINDRES) -I . -i $< -o $@

# Le librerie dello Studio (personaggi, oggetti, musiche...) sono file esterni: accanto all'exe servono nella cartella Librerie.
$(BIN_DIR)/Librerie: $(wildcard risorse/librerie/*.libreria)
	@mkdir -p $@
	cp risorse/librerie/*.libreria $@/
	@touch $@

# Ridisegna da capo le librerie di serie (di solito non serve: i file sono gia' in risorse/librerie).
# Usa le funzioni dello Studio: main.cpp si ricompila con un altro nome per main().
$(BIN_DIR)/crea_librerie: strumenti/crea_librerie.cpp $(RAYLIB_OBJ) $(STUDIO_OBJ)
	@mkdir -p $(BIN_DIR)
	$(CXX) $(CXXFLAGS) -Dmain=main_studio -c src/main.cpp -o $(OBJ_DIR)/main_studio.obj
	$(CXX) $(CXXFLAGS) -o $@ $< $(OBJ_DIR)/main_studio.obj $(RAYLIB_OBJ) $(filter-out $(OBJ_DIR)/main.o,$(STUDIO_OBJ)) $(filter-out -mwindows,$(LDFLAGS))

librerie: $(BIN_DIR)/crea_librerie
	$(BIN_DIR)/crea_librerie risorse/librerie

# I personaggi realistici in 3D fotografati in una libreria (serve una scheda grafica, o Xvfb).
$(BIN_DIR)/crea_personaggi: strumenti/crea_personaggi.cpp $(wildcard strumenti/*.h) $(RAYLIB_OBJ) $(STUDIO_OBJ)
	@mkdir -p $(BIN_DIR)
	$(CXX) $(CXXFLAGS) -Dmain=main_studio -c src/main.cpp -o $(OBJ_DIR)/main_studio.obj
	$(CXX) $(CXXFLAGS) -o $@ $< $(OBJ_DIR)/main_studio.obj $(RAYLIB_OBJ) $(filter-out $(OBJ_DIR)/main.o,$(STUDIO_OBJ)) $(filter-out -mwindows,$(LDFLAGS))

personaggi: $(BIN_DIR)/crea_personaggi
	$(BIN_DIR)/crea_personaggi risorse/librerie/25-PersonaggiRealistici.libreria creature
	$(BIN_DIR)/crea_personaggi risorse/librerie/26-PersoneRealistiche.libreria persone
	$(BIN_DIR)/crea_personaggi risorse/librerie/27-MezziEScenari.libreria mezzi
	$(BIN_DIR)/crea_personaggi risorse/librerie/28-GiochiDiPiattaforme.libreria piattaforme
	$(BIN_DIR)/crea_personaggi risorse/librerie/29-GiochiArcade.libreria arcade

clean:
	rm -rf build bin

.PHONY: all librerie personaggi clean
