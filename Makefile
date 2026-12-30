SRC_DIR := src
INCLUDE_DIR := include
BUILD_DIR := build

OUT_DIR := dist
GUI_DIST := $(OUT_DIR)/GUI
UCI_DIST := $(OUT_DIR)/UCI

ifeq ($(OS),Windows_NT)
    EXE := .exe
else
    EXE :=
    UNAME_S := $(shell uname -s)
    ARCH := $(shell uname -m)
endif

GUI_EXE := Chess++GUI$(EXE)
PREVIEW_EXE := Chess++Preview$(EXE)
GUI_REL_EXE := $(GUI_EXE)
UCI_EXE := Chess++UCI$(EXE)
UCI_REL_EXE := $(UCI_EXE)
TEST_EXE := $(BUILD_DIR)/test/tests$(EXE)

ICON_PNG := Resources/icon.png
ICON_PREBUILT := Resources/icon.ico
ICON_FILE := icon.ico
DIST_ASSETS := Resources

ifeq ($(OS),Windows_NT)
    SFML_INCLUDE := C:/SFML/include
    SFML_LIB := C:/SFML/lib
else
    SFML_INCLUDE :=
    SFML_LIB :=
endif

CXX := g++
STD := -std=c++23

JOBS := $(or $(NUMBER_OF_PROCESSORS),$(shell getconf _NPROCESSORS_ONLN 2>/dev/null),4)
MAKEFLAGS += -j$(JOBS)

rwildcard = $(foreach d,$(wildcard $(1:=/*)),$(call rwildcard,$d,$2) $(filter $(subst *,%,$2),$d))

ENGINE_SRC := $(call rwildcard,$(SRC_DIR)/Chess,*.cpp)
GUI_SRC := $(call rwildcard,$(SRC_DIR)/GUI/Shared,*.cpp) $(call rwildcard,$(SRC_DIR)/GUI/Desktop,*.cpp)
PREVIEW_SRC := $(call rwildcard,$(SRC_DIR)/GUI/Shared,*.cpp) $(SRC_DIR)/GUI/Desktop/Platform.cpp $(SRC_DIR)/GUI/Android/main.cpp $(SRC_DIR)/GUI/Android/MobileApp.cpp $(SRC_DIR)/GUI/Preview/System.cpp
UCI_SRC := $(call rwildcard,$(SRC_DIR)/UCI,*.cpp)

ENGINE_DEV_OBJ := $(patsubst $(SRC_DIR)/%.cpp,$(BUILD_DIR)/dev/%.o,$(ENGINE_SRC))
ENGINE_REL_OBJ := $(patsubst $(SRC_DIR)/%.cpp,$(BUILD_DIR)/release/%.o,$(ENGINE_SRC))

GUI_DEV_OBJ := $(patsubst $(SRC_DIR)/%.cpp,$(BUILD_DIR)/dev/%.o,$(GUI_SRC)) $(ENGINE_DEV_OBJ)
PREVIEW_OBJ := $(patsubst $(SRC_DIR)/%.cpp,$(BUILD_DIR)/dev/%.o,$(PREVIEW_SRC)) $(ENGINE_DEV_OBJ)
GUI_REL_OBJ := $(patsubst $(SRC_DIR)/%.cpp,$(BUILD_DIR)/release/%.o,$(GUI_SRC)) $(ENGINE_REL_OBJ)
UCI_DEV_OBJ := $(patsubst $(SRC_DIR)/%.cpp,$(BUILD_DIR)/dev/%.o,$(UCI_SRC)) $(ENGINE_DEV_OBJ)
UCI_REL_OBJ := $(patsubst $(SRC_DIR)/%.cpp,$(BUILD_DIR)/release/%.o,$(UCI_SRC)) $(ENGINE_REL_OBJ)

UCI_INC := -I$(INCLUDE_DIR) -I$(INCLUDE_DIR)/Chess -I$(INCLUDE_DIR)/UCI
GUI_INC := -I$(INCLUDE_DIR) -I$(INCLUDE_DIR)/Chess -I$(INCLUDE_DIR)/GUI $(if $(SFML_INCLUDE),-I$(SFML_INCLUDE))
ENGINE_INC := -I$(INCLUDE_DIR) -I$(INCLUDE_DIR)/Chess

ifeq ($(OS),Windows_NT)
    DEV_ARCH := -march=native -Wa,-muse-unaligned-vector-move
    REL_ARCH := -march=x86-64-v2
    THREADS :=
    GC_SECTIONS := -Wl,--gc-sections
    STATIC := -static -s
    UCI_STATIC := -static -s
    GUI_SUBSYSTEM := -mwindows
    SFML_DEFINE_REL := -DSFML_STATIC
    SFML_DEFINE_DEV := -DSFML_DYNAMIC
else
    ifeq ($(ARCH),x86_64)
        DEV_ARCH := -march=native
        REL_ARCH := -march=x86-64-v2
    else
        DEV_ARCH :=
        REL_ARCH :=
    endif
    THREADS := -pthread
    ifeq ($(UNAME_S),Linux)
        THREADS += -Wno-psabi
    endif
    ifeq ($(UNAME_S),Darwin)
        GC_SECTIONS := -Wl,-dead_strip
        THREADS += -fexperimental-library
    else
        GC_SECTIONS := -Wl,--gc-sections
    endif
    STATIC :=
    ifeq ($(UNAME_S),Linux)
        UCI_STATIC := -static -s
    else
        UCI_STATIC :=
    endif
    GUI_SUBSYSTEM :=
    SFML_DEFINE_REL :=
    SFML_DEFINE_DEV :=
endif

UCI_DEV_FLAGS := $(STD) $(UCI_INC) -fno-exceptions -Os -pipe -MMD -MP $(THREADS)
UCI_REL_FLAGS := $(STD) $(UCI_INC) -fno-exceptions -O3 -DNDEBUG -ffunction-sections -fdata-sections $(THREADS)

GUI_DEV_FLAGS := $(STD) $(GUI_INC) -fno-exceptions -Os -pipe -MMD -MP $(SFML_DEFINE_DEV) $(THREADS)
GUI_REL_FLAGS := $(STD) $(GUI_INC) -fno-exceptions -O3 -DNDEBUG $(SFML_DEFINE_REL) -ffunction-sections -fdata-sections -fmerge-all-constants $(THREADS)

ENGINE_DEV_FLAGS := $(STD) $(ENGINE_INC) -fno-exceptions -O3 $(DEV_ARCH) -ffp-contract=off -DNDEBUG -pipe -MMD -MP $(THREADS)
ENGINE_REL_FLAGS := $(STD) $(ENGINE_INC) -fno-exceptions -O3 $(REL_ARCH) -ffp-contract=off -DNDEBUG -ffunction-sections -fdata-sections $(THREADS)

ifeq ($(OS),Windows_NT)
    GUI_DEV_LIBS := -L$(SFML_LIB) -lsfml-graphics -lsfml-window -lsfml-audio -lsfml-network -lsfml-system
    GUI_REL_LIBS := -L$(SFML_LIB) -lsfml-graphics-s -lsfml-window-s -lsfml-audio-s -lsfml-network-s -lsfml-system-s -lfreetype -lharfbuzz -lmbedtls -lmbedx509 -lmbedcrypto -lopengl32 -lgdi32 -lwinmm -lws2_32 -ldnsapi -lflac -lvorbisenc -lvorbisfile -lvorbis -logg -lpthread -lbcrypt -lcrypt32
    RES_OBJ := $(BUILD_DIR)/resource.o
else
    GUI_DEV_LIBS := $(if $(SFML_LIB),-L$(SFML_LIB)) -lsfml-graphics -lsfml-window -lsfml-audio -lsfml-network -lsfml-system
    GUI_REL_LIBS := $(GUI_DEV_LIBS)

    ifeq ($(UNAME_S),Darwin)
        GUI_REL_LIBS += -Wl,-rpath,@loader_path/../Frameworks
    else
        GUI_REL_LIBS += -Wl,--disable-new-dtags,-rpath,'$$ORIGIN/lib'
    endif

    ifeq ($(UNAME_S),Linux)
        GUI_DEV_LIBS += -ldl
        GUI_REL_LIBS += -ldl
    endif

    RES_OBJ :=
endif

ifeq ($(OS),Windows_NT)
    MKDIR = @if not exist "$(subst /,\,$(1))" mkdir "$(subst /,\,$(1))" 2>nul & exit 0
else
    MKDIR = @mkdir -p "$(1)"
endif

.PHONY: all dev release gui preview uci release-gui release-uci test clean FORCE copy-assets

all: dev
dev: gui uci
release: release-gui release-uci

gui: $(GUI_EXE)
release-gui: $(GUI_DIST)/$(GUI_REL_EXE)

preview: $(PREVIEW_EXE)
	@$(if $(filter .exe,$(EXE)),.\$(PREVIEW_EXE),./$(PREVIEW_EXE))

$(GUI_EXE): $(GUI_DEV_OBJ) $(RES_OBJ)
	@echo Linking $@
	@$(CXX) $(GUI_DEV_OBJ) $(RES_OBJ) -o $@ $(GUI_DEV_LIBS) $(THREADS)

$(GUI_DIST)/$(GUI_REL_EXE): $(GUI_REL_OBJ) $(RES_OBJ) copy-assets
	@echo Linking $@
	@$(CXX) $(STATIC) $(GUI_SUBSYSTEM) $(GC_SECTIONS) $(if $(SFML_LIB),-L$(SFML_LIB)) $(GUI_REL_OBJ) $(RES_OBJ) -o $@ $(GUI_REL_LIBS) $(THREADS)

$(PREVIEW_EXE): $(PREVIEW_OBJ)
	@echo Linking $@
	@$(CXX) $(PREVIEW_OBJ) -o $@ $(GUI_DEV_LIBS) $(THREADS)

uci: $(UCI_EXE)
release-uci: $(UCI_DIST)/$(UCI_REL_EXE)

$(UCI_EXE): $(UCI_DEV_OBJ)
	@echo Linking $@
	@$(CXX) $(UCI_DEV_OBJ) -o $@ $(THREADS)

$(UCI_DIST)/$(UCI_REL_EXE): $(UCI_REL_OBJ)
	@echo Linking $@
	$(call MKDIR,$(UCI_DIST))
	@$(CXX) $(UCI_STATIC) $(GC_SECTIONS) $(UCI_REL_OBJ) -o $@ $(THREADS)

$(BUILD_DIR)/dev/GUI/%.o: $(SRC_DIR)/GUI/%.cpp Makefile
	@echo Compiling $<
	$(call MKDIR,$(@D))
	@$(CXX) $(GUI_DEV_FLAGS) -c $< -o $@

$(BUILD_DIR)/release/GUI/%.o: $(SRC_DIR)/GUI/%.cpp FORCE
	@echo Compiling $<
	$(call MKDIR,$(@D))
	@$(CXX) $(GUI_REL_FLAGS) -c $< -o $@

$(BUILD_DIR)/dev/UCI/%.o: $(SRC_DIR)/UCI/%.cpp Makefile
	@echo Compiling $<
	$(call MKDIR,$(@D))
	@$(CXX) $(UCI_DEV_FLAGS) -c $< -o $@

$(BUILD_DIR)/release/UCI/%.o: $(SRC_DIR)/UCI/%.cpp FORCE
	@echo Compiling $<
	$(call MKDIR,$(@D))
	@$(CXX) $(UCI_REL_FLAGS) -c $< -o $@

$(BUILD_DIR)/dev/Chess/%.o: $(SRC_DIR)/Chess/%.cpp Makefile
	@echo Compiling $<
	$(call MKDIR,$(@D))
	@$(CXX) $(ENGINE_DEV_FLAGS) -c $< -o $@

$(BUILD_DIR)/release/Chess/%.o: $(SRC_DIR)/Chess/%.cpp FORCE
	@echo Compiling $<
	$(call MKDIR,$(@D))
	@$(CXX) $(ENGINE_REL_FLAGS) -c $< -o $@

$(RES_OBJ): $(ICON_PNG)
ifneq ($(wildcard $(ICON_PREBUILT)),)
	@if not exist "$(BUILD_DIR)" mkdir "$(BUILD_DIR)" 2>nul & exit 0
	@echo IDI_ICON1 ICON "$(ICON_PREBUILT)" > resource.rc
	@windres resource.rc -o $@
	@del /Q resource.rc
else
	@if not exist "$(BUILD_DIR)" mkdir "$(BUILD_DIR)" 2>nul & exit 0
	@ffmpeg -y -loglevel error -i "$(ICON_PNG)" -vf scale=256:256:flags=lanczos -frames:v 1 -c:v png "$(ICON_FILE)"
	@echo IDI_ICON1 ICON "$(ICON_FILE)" > resource.rc
	@windres resource.rc -o $@
	@del /Q resource.rc
	@del /Q "$(ICON_FILE)"
endif

ifeq ($(OS),Windows_NT)
copy-assets:
	@if not exist "$(GUI_DIST)" mkdir "$(GUI_DIST)"
	@if exist "$(DIST_ASSETS)\" (echo icon.ico> xcopy_exclude.txt && xcopy "$(DIST_ASSETS)" "$(GUI_DIST)\$(DIST_ASSETS)" /E /I /Y /Q /EXCLUDE:xcopy_exclude.txt >nul && del /Q xcopy_exclude.txt) else (copy /Y "$(DIST_ASSETS)" "$(GUI_DIST)" >nul)
else
copy-assets:
	@mkdir -p "$(GUI_DIST)"
	@if [ -d "$(DIST_ASSETS)" ]; then cp -R "$(DIST_ASSETS)" "$(GUI_DIST)/"; fi
endif

test: $(TEST_EXE)
ifeq ($(OS),Windows_NT)
	@$(subst /,\,$(TEST_EXE))
else
	@./$(TEST_EXE)
endif

$(TEST_EXE): tests/tests.cpp $(ENGINE_DEV_OBJ) Makefile
	@echo Linking $@
	$(call MKDIR,$(@D))
	@$(CXX) $(STD) $(ENGINE_INC) -O1 $(THREADS) -MMD -MP tests/tests.cpp $(ENGINE_DEV_OBJ) -o $@

FORCE:

ifeq ($(OS),Windows_NT)
clean:
	@echo Cleaning Up!
	@if exist "$(BUILD_DIR)" rmdir /S /Q "$(BUILD_DIR)"
	@if exist "$(OUT_DIR)" rmdir /S /Q "$(OUT_DIR)"
	@if exist "$(ICON_FILE)" del /Q "$(ICON_FILE)"
	@if exist resource.rc del /Q resource.rc
	@if exist xcopy_exclude.txt del /Q xcopy_exclude.txt
else
clean:
	@echo Cleaning Up!
	@rm -rf "$(BUILD_DIR)" "$(OUT_DIR)"
endif

-include $(GUI_DEV_OBJ:.o=.d) $(PREVIEW_OBJ:.o=.d) $(UCI_DEV_OBJ:.o=.d) $(GUI_REL_OBJ:.o=.d) $(UCI_REL_OBJ:.o=.d) $(BUILD_DIR)/test/tests.d
