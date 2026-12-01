/*
 * Compiler driver: compile in.c in the working directory to out.lav.
 * The input is the same lpp-preprocessed stream lavaCC consumes.
 *
 * An optional CMDLINE (set by Exec() from the editor) overrides the paths:
 *   <program> <source.c> [<output.lav> [run]]
 * The third argument "run" (or "1") runs the output through Exec() after a
 * successful compile; the firmware checkpoints this compiler to the card,
 * runs the program, and restores the compiler when it exits.
 */

char cmdline_buf[256];
char run_src[64];
char run_out[64];
long run_after;

void lavac_copy_arg(long *pos, char dst[], long size)
{
	long i, n;

	i = *pos;
	while (cmdline_buf[i] == ' ') i++;
	n = 0;
	while (cmdline_buf[i] != 0 && cmdline_buf[i] != ' ')
	{
		if (n < size - 1)
		{
			dst[n] = cmdline_buf[i];
			n++;
		}
		i++;
	}
	dst[n] = 0;
	*pos = i;
}

void lavac_args()
{
	long pos;
	char c;

	strcpy(run_src, "in.c");
	strcpy(run_out, "out.lav");
	run_after = 0;
	GetCommandLine(cmdline_buf);
	if (cmdline_buf[0] == 0)
		return;
	pos = 0;
	// Skip the program path that CMDLINE starts with.
	while (cmdline_buf[pos] != 0 && cmdline_buf[pos] != ' ') pos++;
	if (cmdline_buf[pos] == 0)
		return;
	lavac_copy_arg(&pos, run_src, 64);
	if (cmdline_buf[pos] == 0)
		return;
	lavac_copy_arg(&pos, run_out, 64);
	if (cmdline_buf[pos] == 0)
		return;
	lavac_copy_arg(&pos, cmdline_buf, 256);
	c = cmdline_buf[0];
	if (c == '1' || c == 'r' || c == 'R')
		run_after = 1;
}

void lavac_main()
{
	long i, t;
	long file_len;
	long load_addr;
	long fp;
	long t2;

	lavac_init();
	lavac_args();

	fp = fopen(run_src, "rb");
	if (fp == 0)
	{
		printf("lavac: cannot open in.c\n");
		exit(1);
	}
	fseek(fp, 0, 2);
	file_len = ftell(fp);
	rewind(fp);
	if (file_len < 0 || file_len + 2 >= MAX_PROG)
	{
		printf("lavac: input too large\n");
		fclose(fp);
		exit(1);
	}
	prog[0] = 10;
	fread(prog + 1, 1, file_len, fp);
	fclose(fp);
	prog[file_len + 1] = 0;

	curr_op = 0;
	opcode[0] = 'L';
	opcode[1] = 'A';
	opcode[2] = 'V';
	opcode[3] = 18;
	curr_op = 4;
	for (i = 0; i < 12; i++)
	{
		opcode[curr_op] = 0;
		curr_op++;
	}

	for (;;)
	{
		code();
		if (endcode)
			break;
	}

	golbal_var_update();

	if (RamBits == 24)
		opcode[8] = opcode[8] | 0x80;
	else if (RamBits > 16)
		opcode[8] = opcode[8] | 0x90;
	opcode[9] = ScreenWidth;
	opcode[10] = ScreenHeight;
	for (i = 0; i < cur_bblank; i++)
	{
		t2 = bblank[i].blank;
		t = var[bblank[i].var].vadr;
		if (t == 0)
			serror(65, tok.line);
		opcode[t2] = t;
		opcode[t2 + 1] = t >> 8;
		opcode[t2 + 2] = t >> 16;
	}
	if (all_in_ram)
	{
		load_addr = RAM_END_ADDR + 0x800 - (curr_op - load_blank) - 16;
		if (load_addr < var_addr + 0x400)
			serror(55, tok.line);
		load_addr = load_addr & 0xff00;
		opcode[5] = load_addr >> 8;
		opcode[6] = load_blank & 0xff;
		opcode[7] = load_blank >> 8;
	}
	if (ColorBit == 0)
	{
		if (have_set_graph)
			opcode[8] = opcode[8] | 0x40;
	}
	else if (ColorBit == 4)
	{
		opcode[8] = opcode[8] | 0x40;
	}
	else if (ColorBit == 8)
	{
		opcode[8] = opcode[8] | 0x60;
	}
	if (PenType == 1)
	{
		opcode[8] = opcode[8] | 1;
	}
	if (AutoScreen == 1)
	{
		opcode[8] = opcode[8] | 2;
	}

	fp = fopen(run_out, "wb");
	if (fp == 0)
	{
		printf("lavac: cannot create out.lav\n");
		exit(1);
	}
	fwrite(opcode, 1, curr_op, fp);
	fclose(fp);
	if (run_after)
		Exec(run_out, "", 0);
	cexit();
}
