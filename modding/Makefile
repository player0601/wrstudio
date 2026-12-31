CC      = i686-w64-mingw32-gcc
CFLAGS  = -O2 -std=gnu11 -Wall -Wextra -Wno-unused-parameter -Iwrml/include -Iwrml/src \
          -fno-strict-aliasing -mno-sse -march=i686
LDFLAGS = -shared -s -static-libgcc -Wl,--kill-at -Wl,--enable-stdcall-fixup
WRML_LIBS = -lole32 -lstrmiids -luuid
OUT     = build/game

WRML_SRC = wrml/src/proxy.c wrml/src/core.c wrml/src/hook.c wrml/src/director.c wrml/src/overrides.c wrml/src/console.c wrml/src/render.c wrml/src/sound.c wrml/src/ents.c wrml/src/models.c wrml/src/debug.c wrml/src/view.c wrml/src/timerec.c wrml/src/musiclayer.c
PT_SRC   = mods/powerup_toggle/powerup_toggle.c
WP_SRC   = mods/willpayne/willpayne.c mods/willpayne/wp_logic.c

all: $(OUT)/dinput.dll build/selftest/dinput.dll $(OUT)/mods/wramx.dll wramx_tree $(OUT)/mods/powerup_toggle.dll build/extras/willpayne_c/willpayne.dll configs

wrml/include/wr_addr.h: tools/gen_addr.py ../db/WillRock.exe
	python3 tools/gen_addr.py

$(OUT)/dinput.dll: $(WRML_SRC) wrml/include/wrml.h wrml/include/wr_addr.h wrml/src/*.h
	@mkdir -p $(OUT)
	$(CC) $(CFLAGS) $(WRML_SRC) $(LDFLAGS) $(WRML_LIBS) -o $@

$(OUT)/mods/powerup_toggle.dll: $(PT_SRC) wrml/include/wrml.h wrml/include/wr_addr.h
	@mkdir -p $(OUT)/mods
	$(CC) $(CFLAGS) $(PT_SRC) $(LDFLAGS) -o $@

build/extras/willpayne_c/willpayne.dll: $(WP_SRC) mods/willpayne/*.h wrml/include/wrml.h wrml/include/wr_addr.h
	@mkdir -p build/extras/willpayne_c
	$(CC) $(CFLAGS) -Imods/willpayne $(WP_SRC) $(LDFLAGS) -o $@
	cp mods/willpayne/willpayne.ini mods/willpayne/README.md build/extras/willpayne_c/

build/selftest/dinput.dll: $(WRML_SRC) wrml/src/selftest.inc wrml/include/*.h wrml/src/*.h
	@mkdir -p build/selftest
	$(CC) $(CFLAGS) -DWRML_SELFTEST $(WRML_SRC) $(LDFLAGS) $(WRML_LIBS) -o $@

test: all
	cc -O1 -Wall -Iwrml/src -Imods/willpayne tests/test_logic.c wrml/src/director.c mods/willpayne/wp_logic.c -lm -o build/test_logic && ./build/test_logic
	python3 tools/gen_addr.py
	sh tests/pawn/run_dialect.sh
	sh tests/pawn/run_wincompile.sh
	python3 tests/pawn/check_dbginfo.py
	python3 tests/docs/check_snippets.py
	python3 tests/docs/check_templates.py
	python3 tpltool/selftest.py
	sh tests/run_selftest.sh

PAWN     = ../third_party/pawn
CXX      = i686-w64-mingw32-g++
WRAMX_CXX = wramx/src/wramx.cpp wramx/src/natives_core.cpp wramx/src/natives_cvar.cpp \
            wramx/src/natives_task.cpp wramx/src/natives_menu.cpp wramx/src/natives_hud.cpp \
            wramx/src/natives_game.cpp wramx/src/natives_file.cpp wramx/src/natives_amxx.cpp
AMX_C     = $(PAWN)/amx/amx.c $(PAWN)/amx/amxcore.c $(PAWN)/amx/amxfloat.c $(PAWN)/amx/amxaux.c $(PAWN)/amx/amxdbg.c
AMX_DEFS  = -DAMX_ANSIONLY -DAMX_NODYNALOAD -DHAVE_STDINT_H -DAMX_NOPROPLIST_
build/obj/amx/%.o: $(PAWN)/amx/%.c
	@mkdir -p build/obj/amx
	$(CC) -O2 -w $(AMX_DEFS) -I$(PAWN)/amx -c $< -o $@

$(OUT)/mods/wramx.dll: $(WRAMX_CXX) wramx/src/natives_amxx_2.inc wramx/src/natives_amxx_3.inc wramx/src/wramx.h wrml/include/wrml.h wrml/include/wr_addr.h \
                       build/obj/amx/amx.o build/obj/amx/amxcore.o build/obj/amx/amxfloat.o build/obj/amx/amxaux.o build/obj/amx/amxdbg.o
	@mkdir -p $(OUT)/mods
	$(CXX) -O2 -std=gnu++17 -Wall -Wno-unused-parameter -Wno-unused-function -march=i686 -mno-sse \
	    -Iwrml/include -Iwramx/src -I$(PAWN)/amx $(AMX_DEFS) $(WRAMX_CXX) \
	    build/obj/amx/amx.o build/obj/amx/amxcore.o build/obj/amx/amxfloat.o build/obj/amx/amxaux.o build/obj/amx/amxdbg.o \
	    -shared -s -static -static-libgcc -static-libstdc++ -Wl,--kill-at -o $@

SC_SRC = $(addprefix $(PAWN)/compiler/,sc1.c sc2.c sc3.c sc4.c sc5.c sc6.c sc7.c scexpand.c sci18n.c \
         sclist.c scmemfil.c scstate.c scvars.c lstring.c memfile.c) $(PAWN)/amx/keeloq.c
build/linux/wrxcc: $(SC_SRC)
	@mkdir -p build/linux
	gcc -std=gnu11 -O2 -w -DHAVE_UNISTD_H -DHAVE_STDINT_H -DHAVE_INTTYPES_H -DHAVE_ALLOCA_H -DENABLE_BINRELOC -D_GNU_SOURCE \
	    -I$(PAWN)/linux -I$(PAWN)/amx $(SC_SRC) $(PAWN)/linux/binreloc.c -lpthread -lm -o $@
build/wrxcc.exe: $(SC_SRC)
	$(CC) -std=gnu11 -O2 -w -DHAVE_STDINT_H -DHAVE_INTTYPES_H -D_CRT_SECURE_NO_WARNINGS -I$(PAWN)/amx $(SC_SRC) -static -s -o $@

PLUGINS = $(patsubst wramx/scripting/%.sma,$(OUT)/wramx/plugins/%.wrx,$(wildcard wramx/scripting/*.sma))
$(OUT)/wramx/plugins/%.wrx: wramx/scripting/%.sma wramx/include/*.inc build/linux/wrxcc
	@mkdir -p $(OUT)/wramx/plugins
	build/linux/wrxcc -iwramx/include $< -o$@ -v0

SCI = ../third_party/scintilla
LEX = ../third_party/lexilla
$(SCI)/bin/libscintilla.a:
	$(MAKE) -C $(SCI)/win32 CXX=$(CXX) AR=i686-w64-mingw32-ar WINDRES=i686-w64-mingw32-windres ../bin/libscintilla.a
$(LEX)/bin/liblexilla.a:
	$(MAKE) -C $(LEX)/src CXX=$(CXX) AR=i686-w64-mingw32-ar WINDRES=i686-w64-mingw32-windres ../bin/liblexilla.a
build/studio/wrstudio.res.o: studio/wrstudio.rc studio/wrstudio.ico studio/wrstudio.manifest
	@mkdir -p build/studio
	i686-w64-mingw32-windres studio/wrstudio.rc -O coff -o $@
build/WRStudio.exe: studio/wrstudio.cpp studio/templates.h studio/debugger.h build/studio/wrstudio.res.o $(SCI)/bin/libscintilla.a $(LEX)/bin/liblexilla.a
	$(CXX) -std=c++17 -O2 -Wall -Wno-unused-parameter -I$(SCI)/include -I$(LEX)/include studio/wrstudio.cpp \
	    build/studio/wrstudio.res.o $(LEX)/bin/liblexilla.a $(SCI)/bin/libscintilla.a \
	    -static -mwindows -Wl,--dynamicbase,--nxcompat -lgdi32 -luser32 -limm32 -lole32 -luuid -loleaut32 -ladvapi32 \
	    -lcomctl32 -lcomdlg32 -lshell32 -lmsimg32 -lshlwapi -o $@

wramx_tree: build/wrxcc.exe build/WRStudio.exe $(PLUGINS)
	@mkdir -p $(OUT)/wramx/scripting/include $(OUT)/wramx/configs
	cp build/wrxcc.exe $(OUT)/wramx/scripting/wrxcc.exe
	cp build/WRStudio.exe $(OUT)/wramx/scripting/WRStudio.exe
	cp wramx/SCRIPTING.md wramx/UI_ELEMENTS.md ../docs/ENGINE.md wramx/wrstudio.png wramx/wrstudio_debugger.png $(OUT)/wramx/
	@mkdir -p $(OUT)/wramx/licenses
	cp wramx/licenses/* $(OUT)/wramx/licenses/
	cp wramx/include/*.inc $(OUT)/wramx/scripting/include/
	cp wramx/scripting/compile.bat $(OUT)/wramx/scripting/
	cp wramx/configs/plugins.ini wramx/configs/core.ini wramx/configs/sound_rules.cfg $(OUT)/wramx/configs/
	@mkdir -p $(OUT)/mods/sounds $(OUT)/mods/override

modelkit:
	rm -rf build/modelkit
	@mkdir -p build/modelkit/WRModelKit
	cp tpltool/tpllib.py tpltool/tplread.py tpltool/tplmesh.py tpltool/tplanim.py tpltool/tplscene.py \
	   tpltool/objio.py tpltool/pctlib.py tpltool/render.py tpltool/wrmodel.py tpltool/wrmodelkit.py \
	   tpltool/selftest.py tpltool/*.bat tpltool/README.md ../docs/TPL_FORMAT.md build/modelkit/WRModelKit/

configs:
	@mkdir -p $(OUT)/mods
	cp config/wrml.ini $(OUT)/wrml.ini
	rm -f $(OUT)/mods/willpayne.dll $(OUT)/mods/willpayne.ini
	cp mods/powerup_toggle/powerup_toggle.ini $(OUT)/mods/powerup_toggle.ini

clean:
	rm -rf build

.PHONY: all clean configs test wramx_tree modelkit
