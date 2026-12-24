# Open questions

What the bytes don't settle, by file. Add an answer here or in the source when there is evidence.

- **tex/tex.c, tex_ChangeTexWorldSector:** its empty test is on the list of config/older-tests.csv, but this release's stack doesn't prove it: the
  bytes are the same without it.
- **sound/iop.c, sound_InitDevice, line 60:** the empty wait loop had a statement in its braces that left no code. `continue;` is a guess; `;` and
  four others give the same records, and `{ }` doesn't.
- **sound/, movie/:** the names of driver commands, SPU, DMA and IPU registers and MPEG constants are from knowledge of Sony's manuals. The
  labelled bugs were read from the code, not tried in a running game.
- **movie/movmain.c:** 5992 in the size of the MPEG library's work area isn't explained.
- **game/game_cam.c, constants:** odd lengths are written as `830.0f * 0.914f / 1000.0f`, thousandths of a yard, because five places have that form with a
  variable. The plain decimals have the same bits, so this is an inference.
- **game/game_cam.c, calg/calg.c:** 25 is the frame rate: the Japanese release has 30 in the same places (25.0f and 30.0f, 12.5f and 15.0f, 25 and 30).
- **game/game_cam.c, game_CamFWFade4, line 1846:** the original probably had an empty first arm before an `else if`, by a jump in the Japanese
  release. The instructions are the same with the negated test in src/. **game_CamFWFade2:** something without effect stood around lines
  1734 to 1736.
- **game/game_cam.c, game_CamLandNormal:** the points stand in arrays of float, by the debug info of both releases, with four numbers for each. A MagVec
  pointer to the array is ruled out: it steps by 12.
- **game/game_cam.c:** the banners and the labelled bugs were read from the code, not seen on a screen. What the camXX00 settings do isn't known.
- **opening/:** a line break before `else if` seems to be the habit there; `match` keeps 25 `structure:` notes on 8 functions, all from that, from missing braces
  (nGetPat) or from one-line loops. An early return in nAddEgBdPar and pAddEgBdPar was compiled and differs.
- **opening/dsopen.c, opgDataScreen:** the steps that repeat while ViewSkip is set are gotos, not loops: with `do while`, `while (1)` or `for (;;)` one nop is missing for
  each step, which the compiler writes for a label in the source. The label names are ours, there and in DontoExec.
- **opening/:** the labelled bugs and what the screens show were read from the code, not seen running. 2.2857144f in ObjData is probably 512 / 224.
- **opening/, numbers:** gameMode 0 is the tour, 1 and 2 are games chosen in opgGameMode, 4 the demo. opJobMode is what openingmain does when it starts again: 0 from the
  beginning, 1 and 2 load textures and show the mode menu, 3 back from a tour round. PlayerST 0 is the player, 1 who plays along, 2 a computer player. Group
  0 is NpcPlayer[0..19], 1 [20..39], 2 [40..59]. Player.Rank is 0 before the pro test, then 1 to 3. opTourData[month - 1][NowPlay - 1]: the first of the five is
  the pro test. NpcPoint.tokui_club is 1 driver, 2 irons, 3 putter.
- **utl/utl.c, UTL_ReadClumpFromPakMem:** the length is the entry's end minus its start; nine spellings of that match, so the exact one isn't known.
- **utl/utl.c, UTL_RwCameraFrustumTestSphere:** what its comment says about the purpose is Hard Hitter's guess.
- **utl/utl.c, ipt/ipt.c, main/main.c, mem/mem.c, anm/anm.c:** the labelled bugs were read from the code, not tried in a running game. The one with the widest effect
  is in main_CheckCommonPlayer: PlayerType becomes 4 for every player, because the assignment stands behind the test, not in it.
- **ipt/ipt.c:** the meanings of the pad library's numbers are from Hard Hitter, not from Sony's manuals.
- **anm/anm.c, ANM_TodPlay and ANM_TodPlayFrame:** the Japanese release has empty tests of `clump` (lines 411, 423, 445). This release shows nothing of them, neither in
  the stack nor in the line records, so they are left out.
- **main/main.c:** the range tests are written with `>` and `<`; `>= 7` for `> 6` gives the same instructions.
- **cors/cors.c:** the Japanese release has two more empty tests, cors_ReadCheckTriangleData line 1148 (`s > 0x88000`) and cors_InitModel line 1487 (`count` against 79).
  This release shows nothing of them, so they are left out. An `else` that is empty there (cors_BspRead, 1266) is left out for the same reason.
- **cors/cors.c, cors_InitModel, line 1477:** `match` asks for an `if` with the opposite condition. That form and `a && !b` were compiled, and each differs in 4 instructions.
- **ball/ball_mov.c, constants:** gravity (9.8f / 25.0f / 25.0f) and the speeds below which a ball stops (0.03f / 25.0f, and that times 0.3f) agree with both releases' bits
  and frame rates. 0.0335f, 0.085f, 0.106f and 0.084f could be sums of the radii with the same bits, so they stay plain.
- **ball/, cls/, cors/, trc/, dpt/:** what the banners and labelled bugs say was read from the code, not watched in a running game.
- **kernelRW/cdrom.c, MAGSYS_Fexist:** the Japanese release has code behind the last return (line 573; 577 to 606). It is left out: this release's bytes are the same without
  it, and it lists a local `i` that the Japanese one lacks, so what stood here was worded differently. **cdrom_Wait:** `continue;` is a guess, as in sound_InitDevice.
- **kernelRW/cdrom.c, MAGSYS_Fopen:** the two jumps to sum_ok have lines of their own in the original, which empty arms don't give. The label's name is ours.
- **kernelRW/skeleton.c, RsRwInitialise:** video mode 24 (54 in the Japanese release) isn't explained.
- **kernelRW/utils.c, AtomicGetBBox:** two statements store each member onto itself; which macro did it isn't known.
- **kernelRW/:** whether mapFile and check_sum_tbl agree with the disc wasn't checked. The labelled bugs were read from the code, not tried in a running game.
- **kernelRW/, camera, gmain, skeleton, sky, utils:** the likeness to RenderWare 3's sample framework is from the names and the shape; that source wasn't at hand.
- **The named constants:** the names, their values and the files that had them are recorded (include/constants.h). Where the original wrote a name and where a number isn't: a name compiles to
  the same code. They were put in per variable, parameter and table, and the changed places were read. Where two enums have the same meaning (NOWPLAY_ and PLYR_TOUR_, HOLE_ and PLYR_HOLE_, CLUB_ and WOOD_1 ...), the choice follows from which of
  them the file had, or else is a guess.
- **Numbers without a recorded name:** 100 as a kind of ground, PlayerST, tokui_club, motion_type, best_shot, calg->mode, the numbers of the courses, a finished task's 0xFFFF, and the steps in
  opModeSw2 to 8.
- **Recorded names that nothing seems to use:** TMD_, PHASE_PL_, IPT_PRSSR_, S_MUKI, VABFILE_, J_RANK, MENU_, DAY_MONDAY and MONDAY, PRIM_POINT, SND_COMMAND_, SOUND_CHANGE_COMMAND_, SCE_GP_PATH, BUF_FIRST_SIZE. Whether the original used them, or
  the code that did is gone, isn't known.
- **Where an enum of a single file stood:** it is recorded between two functions, so it stood in front of the second one or inside it. src/ has it in front.
- **opening/rwopen.c, DispMovie:** 274.2857f is perhaps 256 * 240 / 224; nothing proves it. **RenderFrame, line 2927:** the empty test is in this release's instructions; a `break;`
  inside gives the same code, but the line records speak against it.
- **opening/mvopen.c, opgOpenMovie:** what stood on lines 334 to 344 left no code and isn't known.
- **opening/terminal.c:** nobody calls it and the Japanese release doesn't have it. The likeness to RenderWare's sample framework is from the names. The `return;` at the end of
  its void functions is proven for three (the end of their marked block) and inferred from the line gap for the others.
- **opening/gmopen.c, nsopen.c, coursesopen.c:** the menus are ifs that each end in `break;`, by the line records, not else-if chains. The skipN labels stand at cases.
- **opening/mcmain.c, MemCardSystemSeq, lines 340 to 342:** a chain of empty tests that ends in an empty `else`. This release's instructions show it: without the `else` the
  three instructions of line 342 are gone, and the test turned round gives a branch (all three compiled, 2026-12-23). Line 1202 is on the list of config/older-tests.csv.
- **opening/mcmain.c, mcsl.c:** the meanings of the memory card library's results, and that the card has the time in Japan, are from Hard Hitter's comments, not from Sony's manual.
- **opening/rsopen.c, csopen.c, mcmain.c, mcsl.c:** the labelled bugs and what the screens show were read from the code, not seen in a running game.
- **game/game_leb.c, game_LeDispTotalMoney:** something was declared in the block of line 276 that left no variable. What it was can't be known; the code is the same.
- **game/game_lcl.c, game_InitWork:** the sizes 0x460000, 1044000 and 2320000 aren't explained.
- **game/game_drw.c, game_MulShadowMtx and game_DrwProcVcnt:** `-30.0f + ...` and `-0.5f + ...` add a negative number; which side it stood on can't be seen.
- **game/game_lnz.c:** that the picture is a lens flare is from the file's name (lenz.dff) and what the function computes. **game/game_efc.c, draw_poly:** that its matrix has no
  effect is a guess about RenderWare's flags.
- **game/game_lcl.c, game_drw.c, game_leb.c, game_efc.c:** the labelled bugs were read from the code, not tried in a running game.
- **game/game_tsk.c, game_TskSprPowerMeter:** an else-if chain with empty arms, by the Japanese release's jumps on lines 500 and 504. This release's bytes are the same with `return;`
  in the first two arms.
- **game/game_sht.c:** 5.2 in game_CalcWindPower and the factors in game_SetShotType and game_GetPowerAdjust aren't explained.
- **dat/dat_spnt.c:** the areas are compared with metres without the factor 0.914 that the points get. Whether they are meant as yards isn't known.
- **dat/dat_cors.c, game/game_npc.c:** the lengths of the third course don't fit its pars in 13 of 18 holes. That game_npc_hole_max was made from these lengths is an inference.
- **game/game_npc.c, game.c, game_tsk.c, game_sht.c, game_cpu.c:** the labelled bugs, and what pictures and sounds do, were read from the code, not tried in a running game.
- **gsnd/gsnd.c, GSND_InitData:** SHHN_SQS is our name for the string that line 272 tests. On its lines 258 to 262 the Japanese release has the same `if` around vgs_name, with NULL
  for the name; nothing of it is left here (line 285), so only the assignment is written.
- **gsnd/gsnd.c, ImpactSETbl:** its numbers 0 to 14 are passed on as sound effects, but the SS_ names don't fit there (9, 10 and 11 would be SS_5I_M, SS_5I_S and SS_9I_L). They stay numbers.
- **gsnd/gsnd.c, game/game_se.c:** three functions pass SND_FadeMidiValue seven numbers, while game/game.c defines it without parameters. The original had no prototype there (R25).
- **gsnd/gsnd_jik.c:** that players 2 and 5 are women rests on the name convHe2She. What the clips say isn't known.
- **plyr/plyr.c, PLYR_ChkSwingFrameBySwingSpeed:** both releases store the value twice from one register. `x = x = ...` gives that; a single assignment, two assignments and `x = x;` don't
  (compiled, 2026-12-23). `float frame_step = frame_step = ...` gives the same code.
- **game/game_se.c, game_PlayBound:** in the Japanese release a `break;` stands behind the `return;` of line 1334. It can't be reached, this release has no trace of it, and it is left out.
- **game/game_spr.c, game_DrwRadar:** a copy of a position with two subtractions stands on one line in four places. It may have been a macro; it is written out.
- **game/game_spr.c, game_se.c, game_tin.c, gsnd/, plyr/:** the labelled bugs, and what the sprites with a number show, were read from the code, not tried in a running game.
- **The 74 `structure:` notes that `match -l` still prints, on 31 functions (gone through on 2026-12-23):** none asks for other code. Most are layout, where src/ keeps its own style:
  a line break before `else if` (opening/, OpeningJyukuExpUp and rsb_init_Rank too; PLYR_GetPlayerDir), an `if` without braces (opening/terminal.c, DBG_MenuHandler) or a `for` with
  its body on the same line. `match` takes such a loop for a `while` (MakeDataFiles, opgNinzuSelect, opgDataScreen, DispMode), but the original sets the counter and tests it on one
  line. cors_InitModel and MemCardSystemSeq have entries of their own above. game_DrwImage, line 1513: `} else if` is right, by the Japanese release's `continue` on line 1511.
  openingmain, line 295, and game_LeDispTotalMoney: something was declared there that left no variable.
