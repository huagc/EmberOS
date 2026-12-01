/*
 * lavac - the LavaX compiler, written in LavaX.
 *
 * Build (host, with lc + lpp from reference/lcc):
 *   reference/lcc/lc lavac/lavac.c -o lavac/lavac.lav
 *
 * The program compiles "in.c" in its working directory and writes "out.lav",
 * matching the input (lpp-preprocessed source) and output of lc's lavaCC.
 */
#width 160
#height 80
#ram24

#include "defs.inc"
#include "lex.inc"
#include "pre.inc"
#include "decl.inc"
#include "stmt.inc"
#include "exp_a.inc"
#include "exp_a2.inc"
#include "exp_b.inc"
#include "exp_c.inc"
#include "exp_d.inc"
#include "code.inc"
#include "driver.inc"
#include "support.inc"

void main()
{
	lavac_main();
}
