/*
 * Driver support: error reporting and one-time initialization.
 */

void serror(long err, long errline)
{
	char buf[80];
	long fp;

	sprintf(buf, "error %d line %d", err, errline);
	fp = fopen("err.txt", "wb");
	if (fp)
	{
		fwrite(buf, 1, strlen(buf), fp);
		fclose(fp);
	}
	exit(1);
}

void swarning(long err, long errline)
{
	printf("lavac: warning %d at line %d\n", err, errline);
}

void cexit()
{
	char st[160];
	long fp;

	fp = fopen("stats.txt", "wb");
	if (fp)
	{
		sprintf(st, "initvar=%d preset=%d tokname=%d var=%d con=%d struct=%d label=%d xvar=%d xlabel=%d bblank=%d op=%d sym=%d\n",
			initvar_op, max_preset_len, max_tok_name, cur_var, cur_con, cur_struct,
			cur_label, cur_xvar, cur_xlabel, cur_bblank, curr_op, max_total_sym);
		fwrite(st, 1, strlen(st), fp);
		fclose(fp);
	}
	if (have_err)
		exit(1);
	exit(0);
}

void debugline()
{
	/* The self-hosted compiler always runs without -d/-g. */
}

void load_gbk()
{
	gbk_fp = fopen("gbk.dat", "rb");
	if (gbk_fp == 0)
	{
		printf("lavac: gbk.dat missing\n");
		exit(1);
	}
	gbk_loaded = 1;
}

long utf16_to_gb(long u, char gb[], long off)
{
	char pair[2];
	long hi;

	if (u < 256)
	{
		gb[off] = u;
		return 1;
	}
	pair[0] = 0;
	pair[1] = 0;
	fseek(gbk_fp, u * 2, 0);
	fread(pair, 1, 2, gbk_fp);
	gb[off] = pair[0];
	hi = pair[1];
	if (hi != 0)
	{
		gb[off + 1] = hi;
		return 2;
	}
	return 1;
}

long utf8_to_gb(char utf8[], char gb[])
{
	long c, c2, c3, u, len, in, out;

	if (!gbk_loaded)
		load_gbk();
	in = 0;
	out = 0;
	for (;;)
	{
		c = utf8[in];
		in++;
		if (c < 0x80)
		{
			gb[out] = c;
			out++;
			if (c == 0)
				return 1;
		}
		else if (c < 0xc0)
			break;
		else if (c < 0xe0)
		{
			c2 = utf8[in];
			in++;
			if (c2 < 0x80 || c2 >= 0xc0)
				break;
			u = ((c & 0x1f) << 6) | (c2 & 0x3f);
			len = utf16_to_gb(u, gb, out);
			out += len;
		}
		else if (c < 0xf0)
		{
			c2 = utf8[in];
			in++;
			if (c2 < 0x80 || c2 >= 0xc0)
				break;
			c3 = utf8[in];
			in++;
			if (c3 < 0x80 || c3 >= 0xc0)
				break;
			u = ((c & 0xf) << 12) | ((c2 & 0x3f) << 6) | (c3 & 0x3f);
			len = utf16_to_gb(u, gb, out);
			out += len;
		}
		else
			break;
	}
	gb[out] = 0;
	return 0;
}

void lavac_init()
{
	long i;

	debug = 0;
	debug_verbose = 0;
	generate_ldb = 0;
	have_err = 0;

	token_init();

	all_in_ram = 0;
	ScreenWidth = 0;
	ScreenHeight = 0;
	ColorBit = 0;
	PenType = 0;
	AutoScreen = 0;
	RamBits = 16;
	have_set_graph = 0;

	var_addr = VAR_START_ADDR;
	cur_var = 0;
	cur_struct = 0;
	cur_for = 0;
	cur_label = 0;
	cur_bblank = 0;
	endcode = 0;
	have_func = 0;
	in_func = 0;
	curr_op = 0;

	cur_funcid = 0;
	cur_func = 0;
	cur_xvar = 0;
	cur_xlabel = 0;
	golbal_var_op = 0;
	initvar_op = 0;
	local_var_op = 0;
	tvar_addr = 0;
	total_sym = 0;
	temp_str_top = 0;

	preset_length = 0;
	source_encoding = 0;
	is_lava1 = 1;

	in_pre = 0;
	is_include = 0;
	cur_watch = 0;
	sif_flag = 0;
	cur_sif = 0;

	switch_level = 0;
	switch_check = 0;

	qsub_qadd_op = 0;
	_ff = 0;
	ce_val = 0;

	find_var_type = 0;
	near_var_index = 0;
	near_var_type2 = 0;
	near_star2 = 0;
	first_ptr = 0;
	is_star = 0;
	expr_lev = 0;
	r_inc_index = 0;
	r_inc_pos = 0;
	r_inc_count = 0;
	que_level = 0;

	dd_p32 = 1.0;
	for (i = 0; i < 32; i++)
		dd_p32 = dd_p32 * 2.0;
	dd_n32 = 1.0 / dd_p32;
	dd_p100 = dd_p32 * dd_p32 * dd_p32 * 16.0;
	dd_n100 = 1.0 / dd_p100;
	dd_inf = dd_p100 * dd_p100;

	for (i = 0; i < 4; i++)
	{
		temp_guard[i].val = 0;
		temp_guard[i].type = 0x40000000;
		temp_guard[i].name_off = 0;
		temp_guard[i].flags = 0;
	}
}
