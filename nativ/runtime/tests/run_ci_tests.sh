#!/bin/bash
# Headless runtime tests on Linux, WSL and macOS. No game files or GPU required.
set -u
cd "$(dirname "$0")" || exit 1
INC="-I ../core -I ../gfx -I ../audio -I ../media -I ../input -I ../net -I ../ui -I ../platform -I ../debug -I ../../recompiler -I ../.."
OUT="$(mktemp -d)" || exit 1
trap 'rm -rf "$OUT"' EXIT
CF="-O1 -g -Wall -Wno-unused-function"
fail=0
count=0

run() {  # run <name> <compile args...>
	local name="$1"; shift
	count=$((count + 1))
	if ! cc "$@" -o "$OUT/$name" >"$OUT/$name.cc.log" 2>&1; then
		echo "FAIL $name (compile)"; sed 's/^/    /' "$OUT/$name.cc.log" | tail -20; fail=$((fail + 1)); return
	fi
	if (mkdir "$OUT/$name.work" && cd "$OUT/$name.work" && "../$name") >"$OUT/$name.log" 2>&1; then
		local last
		last=$(tail -1 "$OUT/$name.log")
		echo "ok   $name: ${last:-passed}"
	else
		echo "FAIL $name (exit $?)"; sed 's/^/    /' "$OUT/$name.log" | tail -30; fail=$((fail + 1))
	fi
}

run kernel_test       $CF -D_GNU_SOURCE $INC kernel_test.c -lpthread -lm
run timer_test        $CF -D_GNU_SOURCE $INC timer_test.c ../debug/waitstats.c -lpthread -lm
run input_rec_test    $CF $INC input_rec_test.c ../gfx/input_rec.c
run gesture_test      $CF $INC -I .. gesture_test.c -lm -lpthread
run jpeg_test         $CF $INC jpeg_test.c
run metrics_test      -O1 -g -Wall -Wno-unused-function -I ../core -I ../platform metrics_test.c ../platform/platform_posix.c -lpthread -ldl
run stubret_test      -O1 -g -Wall $INC stubret_test.c
run memblock_budget_test -O1 -g -Wall -I ../core memblock_budget_test.c
run view_swz_test     -O1 -g -Wall -I ../gfx view_swz_test.c
run audiodec_test     -O1 -g -Wall -D_GNU_SOURCE $INC audiodec_test.c ../../third_party/libatrac9/*.c -lpthread -lm
run codec_engine_test $CF $INC codec_engine_test.c -lpthread
run audio_pace_test   -O1 -g -Wall audio_pace_test.c
run hle_small_test    -O1 -g -Wall -I ../core hle_small_test.c
run gxm_instance_test -O1 -g -Wall -I ../gfx gxm_instance_test.c
run dump_fit_test     -O1 -g -Wall -I ../ui dump_fit_test.c
run intro_skip_test   -O1 -g -Wall -I ../ui intro_skip_test.c
run kb_bind_test      -O1 -g -Wall -I ../ui kb_bind_test.c -lm
run pad_rows_test     -O1 -g -Wall -I ../ui pad_rows_test.c ../ui/ui_text.c -lm
run stick_curve_test  -O1 -g -Wall -I ../ui stick_curve_test.c -lm
run gaps_test         $CF -D_GNU_SOURCE $INC gaps_test.c -lm -lpthread
run overlay_scale_test -O1 -g -Wall -I ../ui overlay_scale_test.c -lm
run trophy_test       -O1 -g -Wall -I ../core trophy_test.c
run game_lang_test    -O1 -g -Wall -I ../core game_lang_test.c
run target_scale_test -O1 -g -Wall -I ../gfx target_scale_test.c
run log_redact_test   -O1 -g -Wall -I ../ui log_redact_test.c
run ui_text_test      -O1 -g -Wall -I ../ui ui_text_test.c ../ui/ui_text.c
run settings_reset_test -O1 -g -Wall -I ../core settings_reset_test.c ../core/settings.c -lpthread
run settings_save_test -O1 -g -Wall -I ../core settings_save_test.c ../core/settings.c -lpthread
run sysinfo_test      -O1 -g -Wall -I ../ui sysinfo_test.c
run cdlg_test         -O1 -g -Wall -I ../core cdlg_test.c
run imedlg_test       -O1 -g -Wall -I ../core imedlg_test.c ../core/imedlg.c -lpthread
run jail_audio_test   $CF $INC jail_audio_test.c ../core/jail_audio.c
for name in jail_click jail_clock jail_dialog jail_display jail_hud jail_panel; do
	run "${name}_test" $CF -D_GNU_SOURCE $INC "${name}_test.c" -lm -lpthread
done
run jail_localization_test $CF -D_GNU_SOURCE -DRECOMP_JAIL_TEXT $INC jail_localization_test.c ../core/{io,fios,psarc,jail_audio,settings}.c -lz -lpthread

for name in device_pick frame_rates hle_offline modload net_offline netinfo object_lookup_contention seedaddr touch_controls viewport_disabled; do
	run "${name}_test" $CF -D_GNU_SOURCE $INC "${name}_test.c" -lm -lpthread
done
for name in fiber_stack monitor; do
	run "${name}_test" $CF -D_GNU_SOURCE $INC "${name}_test.c" ../debug/waitstats.c -lm -lpthread
done
run np_offline_test $CF -D_GNU_SOURCE $INC np_offline_test.c ../core/settings.c -lpthread

# These fixtures include part of a renderer. Discard unused functions and still
# require every reachable call to resolve on both Darwin and ELF linkers.
strip="-ffunction-sections -fdata-sections -Wl,--gc-sections"
if [ "$(uname -s)" = Darwin ]; then strip="-Wl,-dead_strip"; fi
run gxm_cmdlist_test $CF -D_GNU_SOURCE $INC $strip gxm_cmdlist_test.c -lm -lpthread
run gfx_formats_test $CF -D_GNU_SOURCE $INC $strip gfx_formats_test.c ../core/gaps.c headless_display.c -lm -lpthread
run usse_outfmt_test $CF -D_GNU_SOURCE $INC usse_outfmt_test.c ../core/gaps.c headless_display.c -lm -lpthread
for unit in usse usse_spirv; do
	cc $CF -D_GNU_SOURCE $INC -c "../gfx/$unit.c" -o "$OUT/$unit.o" || exit 1
done
for name in usse_cf usse_iterraw usse_sop2 usse_vbw; do
	run "${name}_test" $CF -D_GNU_SOURCE $INC "${name}_test.c" "$OUT"/{usse,usse_spirv}.o ../core/gaps.c headless_display.c -lm -lpthread
done

if command -v pkg-config >/dev/null && pkg-config --exists sdl3; then
	sdl=$(pkg-config --cflags --libs sdl3)
	for name in camera dlg_term menu_hint pad_family smart system_lang; do
		run "${name}_test" $CF -D_GNU_SOURCE $INC "${name}_test.c" $sdl -lm -lpthread
	done
	for name in dialog_result hle_offline_glue sysmodule; do
		run "${name}_test" $CF -D_GNU_SOURCE $INC "${name}_test.c" headless_display.c $sdl -lm -lpthread
	done
	run pad_bind_test $CF -D_GNU_SOURCE $INC pad_bind_test.c ../ui/pad_bind.c $sdl -lm -lpthread
	run vcount_test $CF -D_GNU_SOURCE $INC vcount_test.c ../gfx/display.c $sdl -lm -lpthread
else
	echo "SKIP 11 headless SDL tests (pkg-config sdl3 unavailable)"
fi

if [ "$fail" -ne 0 ]; then echo "$fail test(s) failed"; exit 1; fi
echo "all $count runtime tests passed"
