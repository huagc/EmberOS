/*
 * Declarations, symbol tables and function bodies, ported from lc's decl.c.
 *
 * lc writes initializer bytes either into the main opcode stream or into the
 * deferred initvar buffer. eput/epoke write through emit_to_init/eop so the
 * same code serves both, and get_const_eval is run with the emission cursor
 * temporarily moved to eop exactly like lc's pcode swap.
 */

long edit_addr(long vadr, long bytes)
{
	long t;

	/* lc (patched) only aligns in 32-bit #bigram mode; 24-bit keeps the
	 * compact reference frame layout (VM copies arguments at bp+6). */
	if (RamBits != 32)
		return vadr;
	if (bytes == 2)
	{
		t = vadr;
		if (t & 1)
			vadr = t + 1;
	}
	else if (bytes == 4)
	{
		t = vadr;
		if (t & 3)
			vadr = t + 4 - (t & 3);
	}
	return vadr;
}

void debugfunc()
{
	/* debug builds are not supported by the self-hosted compiler. */
}

void eput(long v)
{
	if (emit_to_init)
	{
		if (eop >= INITVAR_MAX)
			serror(55, tok.line);
		initvar[eop] = v;
	}
	else
	{
		if (eop >= MAX_CODE)
			serror(55, tok.line);
		opcode[eop] = v;
	}
	eop++;
}

void epoke(long pos, long v)
{
	if (emit_to_init)
	{
		if (pos >= INITVAR_MAX)
			serror(55, tok.line);
		initvar[pos] = v;
	}
	else
	{
		if (pos >= MAX_CODE)
			serror(55, tok.line);
		opcode[pos] = v;
	}
}

long eget(long pos)
{
	if (emit_to_init)
		return initvar[pos];
	return opcode[pos];
}

long emit_preset_data(long vadr, char data[], long len)
{
	long i;

	eput(TK_PRESET);
	eput(vadr);
	eput(vadr >> 8);
	if (RamBits > 16)
		eput(vadr >> 16);
	eput(len);
	eput(len >> 8);
	for (i = 0; i < len; i++)
		eput(data[i]);
	return eop;
}

void copy_tail(char dst[], char src[], long from)
{
	long i;

	i = 0;
	while (src[from + i] != 0)
	{
		dst[i] = src[from + i];
		i++;
	}
	dst[i] = 0;
}

long copy_literal_bytes(char buf[], long buf_size)
{
	long len, i;
	char temp[512];
	char src[512];

	if (source_encoding == 1)
	{
		memset(temp, 0, 512);
		if (preset_length > 0)
			utf8_to_gb(preset_string, temp);
		else
		{
			copy_tail(src, tok.name, 1);
			utf8_to_gb(src, temp);
		}
		len = strlen(temp) + 1;
		if (len > buf_size)
			serror(37, tok.line);
		for (i = 0; i < len; i++)
			buf[i] = temp[i];
	}
	else if (preset_length > 0)
	{
		len = preset_length;
		if (len > buf_size)
			serror(37, tok.line);
		for (i = 0; i < len; i++)
			buf[i] = preset_string[i];
	}
	else
	{
		len = tok.val;
		if (len > buf_size)
			serror(37, tok.line);
		for (i = 0; i < len; i++)
			buf[i] = tok.name[i + 1];
	}
	return len;
}

long emit_char_array_literal_bytes(long limit, long grow_array)
{
	char buf[512];
	long len, copy_len, i;

	len = copy_literal_bytes(buf, 512);
	if (grow_array)
	{
		copy_len = len;
		for (i = 0; i < copy_len; i++)
			eput(buf[i]);
		return copy_len;
	}
	if (len > limit + 1)
		serror(43, tok.line);
	copy_len = len;
	if (copy_len > limit)
		copy_len = limit;
	for (i = 0; i < copy_len; i++)
		eput(buf[i]);
	for (; i < limit; i++)
		eput(0);
	return copy_len;
}

long emit_global_string_literal()
{
	char buf[512];
	long len;

	len = copy_literal_bytes(buf, 512);
	emit_str_vadr = var_addr;
	emit_preset_data(emit_str_vadr, buf, len);
	var_addr += len;
	if (RamBits == 16 && var_addr > VAR_END_ADDR)
		serror(15, tok.line);
	return eop;
}

long emit_global_ptr_value(long vadr, long val)
{
	char data[4];

	data[0] = val;
	data[1] = val >> 8;
	data[2] = val >> 16;
	data[3] = val >> 24;
	emit_preset_data(vadr, data, 4);
	return eop;
}

void emit_local_ptr_array_assign(long var_id, long index)
{
	TEMP[total_sym].type = CONLONG;
	TEMP[total_sym].val = index;
	total_sym++;
	TEMP[total_sym].type = CONLONG;
	TEMP[total_sym].val = 2;
	total_sym++;
	TEMP[total_sym].type = TK_LSHIFT;
	total_sym++;
	TEMP[total_sym].type = LOFFSET;
	TEMP[total_sym].val = var[var_id].vadr;
	total_sym++;
	if (var[var_id].attrib[0])
	{
		if (RamBits > 16 || (var[var_id].type0 >= P_CHAR && var[var_id].type0 <= P_LONG))
			TEMP[total_sym].type = LVLONG;
		else
			TEMP[total_sym].type = LVINT;
		total_sym++;
		TEMP[total_sym].type = TK_ADD;
		total_sym++;
	}
	TEMP[total_sym].type = TK_LPTR;
	total_sym++;
}

void temp_store_string(char s[], long len)
{
	long k;

	if (temp_str_top + len > TEMP_POOL)
		serror(37, tok.line);
	TEMP[total_sym].type = CONSTRING;
	TEMP[total_sym].val = len;
	TEMP[total_sym].name_off = temp_str_top;
	TEMP[total_sym].flags = 0;
	for (k = 0; k < len; k++)
		temp_str_pool[temp_str_top + k] = s[k + 1];
	temp_str_top = temp_str_top + len;
	total_sym++;
}

void emit_string_temp_from_token()
{
	char temp[256];
	long gb_len;

	if (source_encoding == 1)
	{
		memset(temp, 0, 256);
		utf8_to_gb(tok.name, temp);
		gb_len = strlen(temp);
		temp_store_string(temp, gb_len);
	}
	else
	{
		temp_store_string(tok.name, tok.val);
	}
	get_token();
}

void emit_const_long_temp_from_token()
{
	long val;

	val = tok.val;
	if (tok.name[0] == '-')
	{
		get_token();
		if (tok.type != ICON)
			serror(7, tok.line);
		val = -tok.val;
	}
	TEMP[total_sym].type = CONLONG;
	TEMP[total_sym].val = val;
	total_sym++;
	get_token();
}

long count_brace_init_items()
{
	long count, depth, save_cur_tok;

	count = 0;
	depth = 1;
	save_cur_tok = cur_tok;
	for (;;)
	{
		get_token();
		if (tok.name[0] == '{')
		{
			depth++;
		}
		else if (tok.name[0] == '}')
		{
			depth--;
			if (depth == 0)
				break;
		}
		else if (depth == 1)
		{
			count++;
			for (;;)
			{
				get_token();
				if (tok.name[0] == '{')
				{
					depth++;
					break;
				}
				if (tok.name[0] == '}')
				{
					depth--;
					goto count_done;
				}
				if (tok.name[0] == ',')
					break;
			}
		}
	}
count_done:
	cur_tok = save_cur_tok;
	return count;
}

void init_local_ptr_array(long var_id, long unsized_array)
{
	long count, total_count;

	count = 0;
	total_count = var[var_id].param[1];
	get_token();
	if (tok.name[0] != '{')
		serror(7, tok.line);
	if (unsized_array)
	{
		total_count = count_brace_init_items();
		var[var_id].param[1] = total_count;
		tvar_addr += (total_count - 1) * 4;
		if (RamBits == 16 && tvar_addr + var_addr > VAR_END_ADDR)
			serror(15, tok.line);
	}
	get_token();
	while (tok.name[0] != '}')
	{
		total_sym = 0;
		emit_local_ptr_array_assign(var_id, count);
		if (tok.type == STRING)
		{
			emit_string_temp_from_token();
		}
		else if (tok.type == ICON || tok.name[0] == '-')
		{
			emit_const_long_temp_from_token();
		}
		else
		{
			expr();
		}
		TEMP[total_sym].type = TK_LET;
		total_sym++;
		exp_make_code();
		first_ptr = 0;
		opcode[curr_op] = TK_pop;
		curr_op++;
		count++;
		if (total_count > 1 && count > total_count)
			serror(43, tok.line);
		if (tok.name[0] == '}')
			break;
		if (tok.name[0] != ',')
			serror(7, tok.line);
		get_token();
	}
	get_token();
}

long find_struct(char name[])
{
	long i;

	for (i = 0; i < cur_struct; i++)
		if (strcmp(dstruct[i].name, name) == 0)
			return i;
	return -1;
}

long find_member(char name[], long snum)
{
	long i;

	for (i = 0; i < dstruct[snum].members; i++)
		if (strcmp(dstruct[snum].member[i].name, name) == 0)
			return i;
	return -1;
}

long find_var(char name[])
{
	long i;

	for (i = 0; i < cur_var; i++)
	{
		if (strcmp(var[i].name, name) == 0)
		{
			if (var[i].func_id == 0 || var[i].func_id == -cur_funcid)
				return i;
			else if (var[i].func_id == cur_funcid)
				return i | 0x4000;
		}
	}
	return -1;
}

void del_local()
{
	long i, id;

	for (i = cur_var - 1; i >= 0; i--)
	{
		id = var[i].func_id;
		if (id < 0)
			id = -id;
		if (id != cur_funcid)
			break;
	}
	cur_var = i + 1;
}

long find_xvar(char name[])
{
	long i;

	for (i = 0; i < cur_xvar; i++)
		if (strcmp(xvar[i].name, name) == 0)
			break;
	if (i == cur_xvar)
		i = -1;
	return i;
}

void golbal_var_update()
{
	long n;

	if (golbal_var_op > 0)
	{
		n = golbal_var_op;
		opcode[n] = TK_SETSP;
		n++;
		var_addr = edit_addr(var_addr, 4);
		opcode[n] = var_addr;
		n++;
		opcode[n] = var_addr >> 8;
		n++;
		if (RamBits > 16)
		{
			opcode[n] = var_addr >> 16;
			n++;
		}
		if (initvar_op != 0)
		{
			opcode[main_blank] = curr_op;
			opcode[main_blank + 1] = curr_op >> 8;
			opcode[main_blank + 2] = curr_op >> 16;
			for (n = 0; n < initvar_op; n++)
				opcode[curr_op + n] = initvar[n];
			curr_op += initvar_op;
			opcode[curr_op] = TK_JMP;
			curr_op++;
			opcode[curr_op] = main_addr;
			curr_op++;
			opcode[curr_op] = main_addr >> 8;
			curr_op++;
			opcode[curr_op] = main_addr >> 16;
			curr_op++;
		}
	}
}

void local_var_update()
{
	long n;

	if (local_var_op > 0)
	{
		n = local_var_op;
		opcode[n] = TK_ADDBP;
		n++;
		tvar_addr = edit_addr(tvar_addr, 4);
		opcode[n] = tvar_addr;
		n++;
		opcode[n] = tvar_addr >> 8;
		n++;
		if (RamBits > 16)
		{
			opcode[n] = tvar_addr >> 16;
			n++;
		}
		local_var_op = 0;
	}
}

void keyfunc()
{
	long many, ismain, i, t, vadr;
	long cur_tvar;
	long have_declare;
	long last_code;
	long param0;
	long is_va_list;
	long is_static_struct;

	is_va_list = 0;
	last_addr = 0;

	get_token();
	if (tok.name[0] == '*')
	{
		get_token();
	}
	if (tok.type != ID)
		serror(7, tok.line);
	for (i = 0; i < 31; i++)
		func_name[i] = tok.name[i];
	func_name[31] = 0;
	if ((cur_tvar = find_var(tok.name)) != -1)
	{
		if (var[cur_tvar].vadr)
			serror(20, tok.line);
		have_declare = 1;
	}
	else
	{
		cur_tvar = cur_var;
		if (cur_tvar >= MAX_VAR)
			serror(15, tok.line);
		cur_var++;
		have_declare = 0;
	}
	strcpy(var[cur_tvar].name, tok.name);
	many = 1;
	cur_xvar = 0;
	cur_xlabel = 0;
	if (RamBits == 24)
		tvar_addr = 6;
	else if (RamBits > 16)
		tvar_addr = 8;
	else
		tvar_addr = 5;
	get_token();
	if (tok.name[0] != '(')
		serror(7, tok.line);
	get_token();
	if (tok.type == TYPE && tok.name[0] == XVOID)
	{
		get_token();
		if (tok.name[0] == '*')
		{
			put_token();
			put_token();
			get_token();
		}
	}
	if (tok.name[0] != ')')
	{
		for (;;)
		{
			if (many >= VAR_PARAM_MAX)
				serror(22, tok.line);
			if (tok.type == TYPE)
			{
				t = declvar(0x80);
				if (have_declare)
				{
					if (var[cur_tvar].param[many] != (t & 0xff) || var[cur_tvar].attrib[many] != (t >> 8))
						serror(20, tok.line);
				}
				else
				{
					var[cur_tvar].param[many] = t & 0xff;
					var[cur_tvar].attrib[many] = t >> 8;
				}
			}
			else if (tok.name[0] == STRUCT)
			{
				if (have_declare)
				{
					if (var[cur_tvar].param[many] != keystruct(2) || var[cur_tvar].attrib[many] != 1)
						serror(20, tok.line);
				}
				else
				{
					var[cur_tvar].param[many] = keystruct(2);
					var[cur_tvar].attrib[many] = 1;
				}
			}
			else
			{
				if (tok.name[0] != '.')
					serror(7, tok.line);
				get_token();
				if (tok.name[0] != '.')
					serror(7, tok.line);
				get_token();
				if (tok.name[0] != '.')
					serror(7, tok.line);
				get_token();
				if (tok.name[0] != ')')
					serror(22, tok.line);
				is_va_list = 1;
				break;
			}
			many++;
			if (tok.name[0] == ')')
				break;
			if (tok.name[0] != ',')
				serror(7, tok.line);
			get_token();
		}
	}
	param0 = (many - 1) | 0x100;
	if (is_va_list)
	{
		param0 = param0 | 0x200;
	}
	if (have_declare)
	{
		if (var[cur_tvar].param[0] != param0)
			serror(20, tok.line);
	}
	else
		var[cur_tvar].param[0] = param0;
	var[cur_tvar].func_id = 0;
	cur_func = cur_tvar;
	get_token();
	if (tok.name[0] == ';')
	{
		var[cur_tvar].vadr = 0;
		del_local();
		cur_funcid--;
		return;
	}
	if (is_pfunc)
	{
		opcode[curr_op] = TK_MEMCPY;
		curr_op++;
	}
	if (tok.name[0] != '{')
		serror(7, tok.line);
	temp_str_top = 0;
	if (!have_func)
	{
		if (all_in_ram)
		{
			opcode[curr_op] = TK_LOADALL;
			curr_op++;
			load_blank = curr_op;
		}
		golbal_var_op = curr_op;
		opcode[curr_op] = TK_SETSP;
		curr_op++;
		var_addr = edit_addr(var_addr, 4);
		opcode[curr_op] = var_addr;
		curr_op++;
		opcode[curr_op] = var_addr >> 8;
		curr_op++;
		if (RamBits > 16)
		{
			opcode[curr_op] = var_addr >> 16;
			curr_op++;
		}
		opcode[curr_op] = TK_JMP;
		curr_op++;
		main_blank = curr_op;
		curr_op += 3;
	}
	have_func = 1;
	var[cur_tvar].vadr = curr_op;
	if (!strcmp(var[cur_tvar].name, "main"))
	{
		ismain = 1;
		main_addr = curr_op;
		opcode[main_blank] = curr_op;
		opcode[main_blank + 1] = curr_op >> 8;
		opcode[main_blank + 2] = curr_op >> 16;
	}
	else
		ismain = 0;
	local_var_op = curr_op;
	opcode[curr_op] = TK_ADDBP;
	curr_op++;
	tvar_addr = edit_addr(tvar_addr, 4);
	opcode[curr_op] = tvar_addr;
	curr_op++;
	opcode[curr_op] = tvar_addr >> 8;
	curr_op++;
	if (RamBits > 16)
	{
		opcode[curr_op] = tvar_addr >> 16;
		curr_op++;
	}
	opcode[curr_op] = many - 1;
	curr_op++;
	debugfunc();
	for (;;)
	{
		is_static_struct = 0;
		get_token();
		if (tok.name[0] == STATIC)
		{
			get_token();
			if (tok.name[0] == STRUCT)
			{
				is_static_struct = 1;
			}
			put_token();
			put_token();
			get_token();
		}
		if (tok.type == TYPE && !is_static_struct)
		{
			declvar(0);
			if (tok.name[0] != ';')
				serror(12, tok.line);
		}
		else if (tok.name[0] == STRUCT || is_static_struct)
		{
			keystruct(1);
		}
		else if (tok.name[0] == ';')
		{
			;
		}
		else if (tok.type == FEND)
			serror(19, tok.line);
		else
			break;
	}
	put_token();
	for (;;)
	{
		get_token();
		if (tok.name[0] == '}')
			break;
		else
			put_token();
		code();
		if (endcode)
			serror(19, tok.line);
	}
	for (i = 0; i < cur_xlabel; i++)
	{
		t = find_xvar(xlabel[i].name);
		if (t == -1)
			serror(47, xlabel[i].line);
		vadr = xvar[t].vadr;
		opcode[xlabel[i].vadr] = vadr;
		opcode[xlabel[i].vadr + 1] = vadr >> 8;
		opcode[xlabel[i].vadr + 2] = vadr >> 16;
		if (last_addr < vadr)
		{
			last_addr = vadr;
		}
	}
	if (debug == 0)
	{
		for (i = cur_var - 1; i >= 0; i--)
		{
			long id2;
			id2 = var[i].func_id;
			if (id2 < 0)
				id2 = -id2;
			if (id2 == cur_funcid)
				cur_var = i;
			else
				break;
		}
	}
	last_code = opcode[curr_op - 1];
	if (ismain)
	{
		if (last_addr >= curr_op || last_code != TK_EXIT)
		{
			if (var[cur_func].type)
			{
				opcode[curr_op] = CONCHAR;
				curr_op++;
				opcode[curr_op] = 0;
				curr_op++;
			}
			opcode[curr_op] = TK_EXIT;
			curr_op++;
		}
	}
	else if (last_addr >= curr_op || (last_code != TK_SUBBP && last_goto != curr_op - 4))
	{
		if (var[cur_func].type)
		{
			swarning(41, tok.line);
			opcode[curr_op] = CONCHAR;
			curr_op++;
			opcode[curr_op] = 0;
			curr_op++;
		}
		opcode[curr_op] = TK_SUBBP;
		curr_op++;
	}
}

void decvar()
{
	long bytes, num, t, t2, type, group_blank, i, num0;
	long val;
	long tt, tt0, tt2, tt3;
	long type0, bytes0;
	long var_base_addr;
	long str_addr1, str_addr2;
	long count, save_cur_tok;
	long chk_len;
	long star;
	long read_len;
	char chk_name[65];
	char wtmp[65];

	tt2 = 0;
	preset_length = -1;
	if (golbal_var_op == 0)
	{
		emit_to_init = 0;
		eop = curr_op;
	}
	else
	{
		emit_to_init = 1;
		eop = initvar_op;
	}

	if (tok.name[0] == STATIC)
	{
		get_token();
		if (tok.type != TYPE)
			serror(7, tok.line);
	}

	tt = tok.name[0];
	if (tt == XCHAR)
	{
		bytes = 1;
		type = VCHAR;
	}
	else if (tt == XINT)
	{
		bytes = 2;
		type = VINT;
	}
	else if (tt == XLONG)
	{
		bytes = 4;
		type = VLONG;
	}
	else if (tt == XFLOAT)
	{
		bytes = 4;
		type = VFLOAT;
	}
	else if (tt == P_CHAR)
	{
		tt2 = VCHAR;
		bytes = 4;
		type = VLONG;
	}
	else if (tt == P_INT)
	{
		tt2 = VINT;
		bytes = 4;
		type = VLONG;
	}
	else if (tt == P_LONG)
	{
		tt2 = VLONG;
		bytes = 4;
		type = VLONG;
	}
	else if (tt == XVOID)
	{
		bytes = 4;
		type = VLONG;
	}
	type0 = type;
	bytes0 = bytes;
	do
	{
		num = 1;
		num0 = 0;
		get_token();
		tt0 = tt;
		tt3 = 0;
		if (tok.name[0] == '*')
		{
			if (tt >= XCHAR && tt <= XLONG)
			{
				tt0 = tt - XCHAR + P_CHAR;
				tt3 = tt - XCHAR + VCHAR;
			}
			else if (tt == XVOID)
			{
				tt0 = P_VOID;
			}
			else if (tt == XFLOAT)
			{
				tt0 = P_FLOAT;
				tt3 = VFLOAT;
			}
			get_token();
		}
		if (tt3)
		{
			type = tt3;
			bytes = 4;
		}
		else if (tt2)
		{
			type = tt2;
			bytes = 4;
		}
		else
		{
			type = type0;
			bytes = bytes0;
		}
		if (tok.type != ID)
			serror(14, tok.line);
		if (find_var(tok.name) != -1)
			serror(16, tok.line);
		strcpy(var[cur_var].name, tok.name);
		var[cur_var].type = type;
		var[cur_var].bytes = bytes;
		var_addr = edit_addr(var_addr, bytes);
		var[cur_var].vadr = var_addr;
		var[cur_var].attrib[0] = 0;
		var[cur_var].type0 = tt0;
		t = 0;
		get_token();
		while (tok.name[0] == '[')
		{
			get_token();
			if (tok.name[0] == ']')
			{
				if (t)
					serror(7, tok.line);
				else
				{
					put_token();
					tok.val = 1;
				}
			}
			else
			{
				put_token();
				tok.val = coneval();
				if (_ff)
					serror(62, tok.line);
				if (tok.val < 0)
					serror(7, tok.line);
				if (tok.val == 1)
					num0 = 1;
			}
			num = num * tok.val;
			t++;
			if (t > 8)
				serror(34, tok.line);
			var[cur_var].param[t] = tok.val;
			if (num < 0)
				serror(7, tok.line);
			get_token();
			if (tok.name[0] != ']')
				serror(7, tok.line);
			get_token();
		}
		if ((tt2 == VINT || tt2 == VLONG || tt3 == VINT || tt3 == VLONG) && t != 0)
		{
			serror(73, tok.line);
		}
		if ((tt2 || tt3) && t == 0)
		{
			t++;
			var[cur_var].param[0] = t;
			var[cur_var].param[t] = 1;
			var[cur_var].attrib[0] = 1;
		}
		else
		{
			var[cur_var].param[0] = t;
		}
		var_base_addr = var[cur_var].vadr;
		var_addr += bytes * num;
		if (RamBits == 16 && var_addr > VAR_END_ADDR)
			serror(15, tok.line);
		if (tok.name[0] == '=')
		{
			get_token();
			if (tok.name[0] != '{')
			{
				if (tok.type != ICON)
				{
					if (tok.name[0] == '-')
						goto xxx;
					if (tok.name[0] != '"')
						goto xxx;
					if (tt0 == P_CHAR && bytes == 4)
					{
						if (t != 1)
							serror(7, tok.line);
						emit_global_string_literal();
						str_addr1 = emit_str_vadr;
						emit_global_ptr_value(var_base_addr, str_addr1);
						preset_length = -1;
						get_token();
						goto decvar_init_done;
					}
					if (t != 1)
						serror(7, tok.line);
					if (bytes != 1)
						serror(7, tok.line);
					eput(TK_PRESET);
					eput(var_addr - bytes * num);
					eput((var_addr - bytes * num) >> 8);
					if (RamBits > 16)
						eput((var_addr - bytes * num) >> 16);
					group_blank = eop;
					eput(0);
					eput(0);
					if (num == 1 && num0 == 0)
					{
						i = emit_char_array_literal_bytes(0, 1);
						preset_length = -1;
						t2 = i;
						epoke(group_blank, t2);
						epoke(group_blank + 1, t2 >> 8);
						var_addr += t2 - 1;
						var[cur_var].param[1] = t2;
					}
					else
					{
						i = emit_char_array_literal_bytes(num, 0);
						preset_length = -1;
						t2 = num;
						epoke(group_blank, t2);
						epoke(group_blank + 1, t2 >> 8);
					}
				}
				else
				{
				xxx:
					put_token();
					if (emit_to_init == 0)
					{
						save_cur_tok = curr_op;
						curr_op = eop;
					}
					if (get_const_eval(0) != 0)
					{
						serror(7, tok.line);
					}
					val = ce_val;
					if (emit_to_init == 0)
						curr_op = save_cur_tok;
					eput(TK_PRESET);
					eput(var_addr - bytes * num);
					eput((var_addr - bytes * num) >> 8);
					if (RamBits > 16)
						eput((var_addr - bytes * num) >> 16);
					eput(bytes);
					eput(0);
					if (bytes == 1)
						eput(val);
					else if (bytes == 2)
					{
						eput(val);
						eput(val >> 8);
					}
					else
					{
						if (type == VFLOAT)
						{
							if (!_ff)
								val = f2i((float)val);
						}
						else if (type == VLONG)
						{
							if (_ff)
								val = (long)i2f(val);
						}
						eput(val);
						eput(val >> 8);
						eput(val >> 16);
						eput(val >> 24);
					}
				}
				get_token();
			}
			else
			{
				if (t == 0)
					serror(7, tok.line);
				if (tt0 == P_CHAR && bytes == 4)
				{
					if (t != 1)
						serror(7, tok.line);
					if (var[cur_var].param[1] == 1)
					{
						save_cur_tok = cur_tok;
						count = 0;
						for (;;)
						{
							get_token();
							if (tok.name[0] == '}')
								break;
							count++;
							for (;;)
							{
								get_token();
								if (tok.name[0] == '}')
									goto ptr_array_count_done;
								if (tok.name[0] == ',')
									break;
							}
						}
					ptr_array_count_done:
						cur_tok = save_cur_tok;
						var[cur_var].param[1] = count;
						var_addr = var_base_addr + count * 4;
						if (RamBits == 16 && var_addr > VAR_END_ADDR)
							serror(15, tok.line);
					}
					count = 0;
					for (;;)
					{
						get_token();
						if (tok.name[0] == '}')
							break;
						if (tok.type != ICON)
						{
							if (tok.name[0] == '-')
								goto xxx2_ptr;
							if (tok.name[0] != '"')
								goto xxx2_ptr;
							emit_global_string_literal();
							str_addr2 = emit_str_vadr;
							emit_global_ptr_value(var_base_addr + count * 4, str_addr2);
							preset_length = -1;
						}
						else
						{
						xxx2_ptr:
							put_token();
							if (emit_to_init == 0)
					{
						save_cur_tok = curr_op;
						curr_op = eop;
					}
					if (get_const_eval(0) != 0)
					{
						serror(7, tok.line);
					}
					val = ce_val;
					if (emit_to_init == 0)
						curr_op = save_cur_tok;
							emit_global_ptr_value(var_base_addr + count * 4, val);
						}
						count++;
						if (var[cur_var].param[1] > 1 && count > var[cur_var].param[1])
							serror(43, tok.line);
						get_token();
						if (tok.name[0] == '}')
							break;
						if (tok.name[0] != ',')
							serror(7, tok.line);
					}
					get_token();
				}
				else
				{
					eput(TK_PRESET);
					eput(var_addr - bytes * num);
					eput((var_addr - bytes * num) >> 8);
					if (RamBits > 16)
						eput((var_addr - bytes * num) >> 16);
					group_blank = eop;
					eput(0);
					eput(0);
					for (;;)
					{
						get_token();
						if (tok.name[0] == '}')
							break;
						if (tok.type != ICON)
						{
							if (tok.name[0] == '-')
								goto xxx2;
							if (tok.name[0] != '"')
								goto xxx2;
							if (bytes != 1)
								serror(7, tok.line);
							t2 = var[cur_var].param[t];
							i = emit_char_array_literal_bytes(t2, 0);
							preset_length = -1;
						}
						else
						{
						xxx2:
							put_token();
							if (emit_to_init == 0)
					{
						save_cur_tok = curr_op;
						curr_op = eop;
					}
					if (get_const_eval(0) != 0)
					{
						serror(7, tok.line);
					}
					val = ce_val;
					if (emit_to_init == 0)
						curr_op = save_cur_tok;
							if (bytes == 1)
								eput(val);
							else if (bytes == 2)
							{
								eput(val);
								eput(val >> 8);
							}
							else
							{
								if (type == VFLOAT)
								{
									if (!_ff)
										val = f2i((float)val);
								}
								else if (type == VLONG)
								{
									if (_ff)
										val = (long)i2f(val);
								}
								eput(val);
								eput(val >> 8);
								eput(val >> 16);
								eput(val >> 24);
							}
						}
						if (eop - 2 - group_blank > bytes * num && var[cur_var].param[1] > 1)
							serror(43, tok.line);
						get_token();
						if (tok.name[0] == '}')
							break;
						if (tok.name[0] != ',')
							serror(7, tok.line);
					}
					t2 = eop - 2 - group_blank;
					epoke(group_blank, t2);
					epoke(group_blank + 1, t2 >> 8);
					if (var[cur_var].param[1] == 1)
					{
						if (t2 > bytes * num)
						{
							t2 = (t2 + bytes * num - 1) / (bytes * num);
							var[cur_var].param[1] = t2;
							var_addr += (t2 - 1) * bytes * num;
							if (RamBits == 16 && var_addr > VAR_END_ADDR)
								serror(15, tok.line);
						}
					}
					get_token();
				}
			}
		}
	decvar_init_done:
		if (in_func)
		{
			strcpy(chk_name, func_name);
			strcat(chk_name, ".");
		}
		else
		{
			chk_name[0] = 0;
		}
		strcat(chk_name, var[cur_var].name);
		for (i = 0; i < cur_watch; i++)
		{
			star = 0;
			if (watch[i].name[0] == '*')
				star = 1;
			copy_tail(wtmp, watch[i].name, star);
			read_len = var[cur_var].bytes;
			if (star)
			{
				if (var[cur_var].type0 == P_CHAR)
				{
					read_len = 1;
				}
				else if (var[cur_var].type0 == P_INT)
				{
					read_len = 2;
				}
			}
			if (strcmp(chk_name, wtmp) == 0)
			{
				watch[i].vadr = var[cur_var].vadr;
				watch[i].bytes = read_len;
				if (watch[i].format[0] == 0)
				{
					if (watch[i].bytes == 1)
						strcpy(watch[i].format, "%d");
					else if (watch[i].bytes == 2)
						strcpy(watch[i].format, "%d");
					else if (watch[i].bytes == 4)
						strcpy(watch[i].format, "%x");
				}
			}
		}
		if (cur_var >= MAX_VAR)
			serror(15, tok.line);
		if (in_func)
			var[cur_var].func_id = -cur_funcid;
		else
			var[cur_var].func_id = 0;
		cur_var++;
	} while (tok.name[0] == ',');
	if (golbal_var_op == 0)
		curr_op = eop;
	else
		initvar_op = eop;
	preset_length = 0;
}

long declvar(long flag)
{
	long bytes, num, t, type, yinyong_flag;
	long tt, tt0, tt2, tt3;
	long type0, bytes0;
	long is_array, unsized_array;
	long save_cur_tok;

	tt2 = 0;
	if (flag == 0 && tok.name[0] == STATIC)
	{
		get_token();
		if (tok.type != TYPE)
			serror(7, tok.line);
		decvar();
		return 0;
	}

	tt = tok.name[0];
	if (tt == XCHAR)
	{
		bytes = 1;
		type = LVCHAR;
	}
	else if (tt == XINT)
	{
		bytes = 2;
		type = LVINT;
	}
	else if (tt == XLONG)
	{
		bytes = 4;
		type = LVLONG;
	}
	else if (tt == XFLOAT)
	{
		bytes = 4;
		type = LVFLOAT;
	}
	else if (tt == P_CHAR)
	{
		tt2 = LVCHAR;
		bytes = 4;
		type = LVLONG;
	}
	else if (tt == P_INT)
	{
		tt2 = LVINT;
		bytes = 4;
		type = LVLONG;
	}
	else if (tt == P_LONG)
	{
		tt2 = LVLONG;
		bytes = 4;
		type = LVLONG;
	}
	else if (tt == XVOID)
	{
		bytes = 4;
		type = LVLONG;
	}
	else
	{
		serror(7, tok.line);
	}
	type0 = type;
	bytes0 = bytes;
	do
	{
		is_array = 0;
		unsized_array = 0;
		num = 1;
		yinyong_flag = 0;
		get_token();
		tt0 = tt;
		tt3 = 0;
		if (tok.name[0] == '*')
		{
			if (tt >= XCHAR && tt <= XLONG)
			{
				tt0 = tt - XCHAR + P_CHAR;
				tt3 = tt - XCHAR + LVCHAR;
			}
			else if (tt == XVOID)
			{
				tt0 = P_VOID;
			}
			else if (tt == XFLOAT)
			{
				tt0 = P_FLOAT;
				tt3 = LVFLOAT;
			}
			get_token();
		}
		else if (tt == XVOID)
		{
			serror(75, tok.line);
		}
		if (tt3)
		{
			type = tt3;
			bytes = 4;
		}
		else if (tt2)
		{
			type = tt2;
			bytes = 4;
		}
		else
		{
			type = type0;
			bytes = bytes0;
		}
		if (tok.type != ID)
		{
			if (tok.name[0] == '&')
			{
				get_token();
				if (tok.type != ID)
					serror(14, tok.line);
				yinyong_flag = 1;
			}
			else
				serror(14, tok.line);
		}
		if (find_var(tok.name) != -1)
			serror(16, tok.line);
		strcpy(var[cur_var].name, tok.name);
		var[cur_var].type = type;
		var[cur_var].bytes = bytes;
		tvar_addr = edit_addr(tvar_addr, bytes);
		var[cur_var].vadr = tvar_addr;
		var[cur_var].attrib[0] = yinyong_flag;
		var[cur_var].type0 = tt0;
		t = 0;
		get_token();
		while (tok.name[0] == '[')
		{
			is_array = 1;
			if ((flag & 0x80) && (!yinyong_flag))
			{
				yinyong_flag = 1;
				var[cur_var].attrib[0] = yinyong_flag;
			}
			if (t == 0)
			{
				get_token();
				if (tok.name[0] == ']' && yinyong_flag)
				{
					tok.val = 2;
					put_token();
				}
				else if (tok.name[0] == ']' && flag == 0 && tt0 == P_CHAR)
				{
					tok.val = 1;
					put_token();
					unsized_array = 1;
				}
				else
				{
					put_token();
					tok.val = coneval();
					if (_ff)
						serror(62, tok.line);
				}
			}
			else
			{
				tok.val = coneval();
				if (_ff)
					serror(62, tok.line);
			}
			if (tok.val < 0)
				serror(7, tok.line);
			num = num * tok.val;
			t++;
			if (t > 8)
				serror(34, tok.line);
			var[cur_var].param[t] = tok.val;
			if (num < 0)
				serror(7, tok.line);
			get_token();
			if (tok.name[0] != ']')
				serror(7, tok.line);
			get_token();
		}
		if ((tt2 == LVINT || tt2 == LVLONG || tt3 == LVINT || tt3 == LVLONG) && t != 0)
		{
			serror(73, tok.line);
		}
		if ((tt2 || tt3) && t == 0)
		{
			t++;
			var[cur_var].param[0] = t;
			var[cur_var].param[t] = 1;
			var[cur_var].attrib[0] = 1;
		}
		else
		{
			var[cur_var].param[0] = t;
		}
		tt3 = 0;
		if (flag & 0x80 || yinyong_flag)
			tvar_addr += 4;
		else
			tvar_addr += bytes * num;
		if (RamBits == 16 && tvar_addr + var_addr > VAR_END_ADDR)
			serror(15, tok.line);
		if (cur_var >= MAX_VAR)
			serror(15, tok.line);
		var[cur_var].func_id = cur_funcid;
		cur_var++;
		if (flag & 0x80)
			break;
		if (tok.name[0] == '=' && is_array == 0)
		{
			put_token();
			put_token();
			eval();
		}
		else if (tok.name[0] == '=' && is_array && tt0 == P_CHAR && bytes == 4)
		{
			init_local_ptr_array(cur_var - 1, unsized_array);
		}
		else if (unsized_array)
		{
			serror(7, tok.line);
		}
	} while (tok.name[0] == ',');
	if (yinyong_flag)
		type = type | 0x100;
	return type;
}

void declare()
{
	long type, t;
	long decl_is_star;
	long tt, tt0, tt2, tt3, type0;

	tt2 = 0;
	decl_is_star = 0;
	tt = tok.name[0];
	if (tt == XCHAR)
		type = VCHAR;
	else if (tt == XINT)
		type = VINT;
	else if (tt == XLONG)
		type = VLONG;
	else if (tt == XFLOAT)
		type = VFLOAT;
	else if (tt == XVOID)
		type = 0;
	else if (tt == P_CHAR)
	{
		tt2 = VCHAR;
		type = VLONG;
	}
	else if (tt == P_INT)
	{
		tt2 = VINT;
		type = VLONG;
	}
	else if (tt == P_LONG)
	{
		tt2 = VLONG;
		type = VLONG;
	}
	type0 = type;
	get_token();
	tt0 = tt;
	tt3 = 0;
	if (tok.name[0] == '*')
	{
		decl_is_star = 1;
		if (tt >= XCHAR && tt <= XLONG)
		{
			tt0 = tt - XCHAR + P_CHAR;
			tt3 = tt - XCHAR + VCHAR;
		}
		else if (tt == XVOID)
		{
			tt0 = P_VOID;
			type0 = VLONG;
		}
		else if (tt == XFLOAT)
		{
			tt0 = P_FLOAT;
			tt3 = VFLOAT;
		}
		get_token();
	}
	if (tt3)
	{
		type = tt3;
	}
	else if (tt2)
	{
		type = tt2;
	}
	else
	{
		type = type0;
	}
	if (tok.type != ID)
		serror(14, tok.line);
	if (sys_func(tok.name))
	{
		swarning(48, tok.line);
	}
	t = find_var(tok.name);
	if (t != -1)
	{
		if (t >= 0x4000)
			serror(16, tok.line);
		if (type != var[t].type)
			serror(16, tok.line);
		get_token();
		if (tok.name[0] == '(')
			goto xxx;
		else
			serror(16, tok.line);
	}
	get_token();
	if (tok.name[0] == '(')
	{
	xxx:
		if (decl_is_star)
			put_token();
		put_token();
		put_token();
		var[cur_var].type = type;
		var[cur_var].type0 = tt0;
		cur_funcid++;
		in_func = 1;
		keyfunc();
		local_var_update();
		in_func = 0;
	}
	else
	{
		if (type == 0)
			serror(7, tok.line);
		if (decl_is_star)
			put_token();
		put_token();
		put_token();
		put_token();
		get_token();
		decvar();
		if (tok.name[0] != ';')
			serror(12, tok.line);
	}
}

void sdefine()
{
	long s_offset, bytes, cur_member, type, num, t;
	long tt;
	long tt2;
	long s_mi;

	if (in_func)
		serror(50, tok.line);
	if (cur_struct >= MAX_STRUCT)
		serror(59, tok.line);
	strcpy(dstruct[cur_struct].name, tok.name);
	dstruct[cur_struct].members = 0;
	s_offset = 0;
	cur_member = 0;
	get_token();
	if (tok.name[0] != '{')
		serror(7, tok.line);
	get_token();
	do
	{
		tt2 = 0;
		if (tok.type == TYPE || tok.name[0] == STRUCT)
		{
			tt = tok.name[0];
			if (tt == XCHAR)
			{
				type = VCHAR;
				bytes = 1;
			}
			else if (tt == XINT)
			{
				type = VINT;
				bytes = 2;
			}
			else if (tt == XLONG)
			{
				type = VLONG;
				bytes = 4;
			}
			else if (tt == XFLOAT)
			{
				type = VFLOAT;
				bytes = 4;
			}
			else if (tt == P_CHAR)
			{
				tt2 = VCHAR;
				type = VLONG;
				bytes = 4;
			}
			else if (tt == P_INT)
			{
				tt2 = VINT;
				type = VLONG;
				bytes = 4;
			}
			else if (tt == P_LONG)
			{
				tt2 = VLONG;
				type = VLONG;
				bytes = 4;
			}
			else if (tt == STRUCT)
			{
				get_token();
				t = find_struct(tok.name);
				if (t == -1)
					serror(53, tok.line);
				type = t | 0x100;
				bytes = dstruct[t].bytes;
			}
			do
			{
				num = 1;
				get_token();
				if (tok.type != ID)
					serror(7, tok.line);
				if (find_member(tok.name, cur_struct) != -1)
					serror(51, tok.line);
				if (cur_member >= 32)
					serror(58, tok.line);
				strcpy(dstruct[cur_struct].member[cur_member].name, tok.name);
				dstruct[cur_struct].member[cur_member].type = type;
				dstruct[cur_struct].member[cur_member].bytes = bytes;
				if (type & 0x100)
					s_offset = edit_addr(s_offset, 4);
				else
					s_offset = edit_addr(s_offset, bytes);
				dstruct[cur_struct].member[cur_member].vadr = s_offset;
				t = 0;
				get_token();
				while (tok.name[0] == '[')
				{
					tok.val = coneval();
					if (tok.val < 0)
						serror(7, tok.line);
					num = num * tok.val;
					t++;
					if (t > 8)
						serror(34, tok.line);
					dstruct[cur_struct].member[cur_member].param[t] = tok.val;
					if (num < 0)
						serror(7, tok.line);
					get_token();
					if (tok.name[0] != ']')
						serror(7, tok.line);
					get_token();
				}
				dstruct[cur_struct].member[cur_member].param[0] = t;
				dstruct[cur_struct].member[cur_member].type0 = tt;
				s_offset += bytes * num;
				if (RamBits == 16 && s_offset + var_addr > VAR_END_ADDR)
					serror(15, tok.line);
				cur_member++;
				dstruct[cur_struct].members = cur_member;
			} while (tok.name[0] == ',');
			if (tok.name[0] != ';')
				serror(7, tok.line);
			get_token();
		}
		else
		{
			serror(7, tok.line);
		}
	} while (tok.name[0] != '}');
	get_token();
	if (tok.name[0] != ';')
		serror(12, tok.line);
	s_offset = edit_addr(s_offset, 4);
	dstruct[cur_struct].bytes = s_offset;
	cur_struct++;
}

long keystruct(long flag)
{
	long t, type, bytes, num, yinyong_flag;
	long is_static_struct;
	long is_array;
	long mi;

	is_static_struct = 0;
	if (tok.name[0] == STATIC)
	{
		get_token();
		is_static_struct = 1;
	}
	get_token();
	if (tok.type != ID)
		serror(49, tok.line);
	t = find_struct(tok.name);
	if (t == -1)
	{
		if (flag)
			serror(50, tok.line);
		sdefine();
		return 0;
	}
	type = t | 0x100;
	bytes = dstruct[t].bytes;
	do
	{
		is_array = 0;
		yinyong_flag = 0;
		num = 1;
		get_token();
		if (flag == 2)
		{
			if (tok.name[0] != '&' && tok.name[0] != '*')
				serror(57, tok.line);
			get_token();
			yinyong_flag = 1;
		}
		else if (flag == 1)
		{
			if (tok.name[0] == '&' || tok.name[0] == '*')
			{
				get_token();
				yinyong_flag = 1;
			}
		}
		if (tok.type != ID)
		{
			if (tok.name[0] == '{')
				serror(52, tok.line);
			serror(14, tok.line);
		}
		if (find_var(tok.name) != -1)
			serror(16, tok.line);
		strcpy(var[cur_var].name, tok.name);
		var[cur_var].type = type;
		var[cur_var].bytes = bytes;
		if (yinyong_flag)
			var[cur_var].attrib[0] = 1;
		else
			var[cur_var].attrib[0] = 0;
		var[cur_var].type0 = 0;
		if (in_func && !is_static_struct)
		{
			tvar_addr = edit_addr(tvar_addr, 4);
			var[cur_var].vadr = tvar_addr;
		}
		else
		{
			var_addr = edit_addr(var_addr, 4);
			var[cur_var].vadr = var_addr;
		}
		t = 0;
		get_token();
		while (tok.name[0] == '[')
		{
			is_array = 1;
			if (t == 0)
			{
				get_token();
				if (tok.name[0] == ']' && (yinyong_flag))
				{
					tok.val = 2;
					put_token();
				}
				else
				{
					put_token();
					tok.val = coneval();
				}
			}
			else
				tok.val = coneval();
			if (tok.val < 1)
				serror(7, tok.line);
			num = num * tok.val;
			t++;
			if (t > 8)
				serror(34, tok.line);
			var[cur_var].param[t] = tok.val;
			if (num < 0)
				serror(7, tok.line);
			get_token();
			if (tok.name[0] != ']')
				serror(7, tok.line);
			get_token();
		}
		var[cur_var].param[0] = t;
		if (in_func && !is_static_struct)
		{
			if (yinyong_flag)
				tvar_addr += 4;
			else
				tvar_addr += bytes * num;
			if (RamBits == 16 && tvar_addr + var_addr > VAR_END_ADDR)
				serror(15, tok.line);
		}
		else
		{
			var_addr += bytes * num;
			if (RamBits == 16 && var_addr > VAR_END_ADDR)
				serror(15, tok.line);
		}
		if (cur_var >= MAX_VAR)
			serror(15, tok.line);
		if (in_func)
		{
			if (is_static_struct)
			{
				var[cur_var].func_id = -cur_funcid;
			}
			else
			{
				var[cur_var].func_id = cur_funcid;
			}
		}
		else
		{
			var[cur_var].func_id = 0;
		}
		cur_var++;
		if (flag == 2)
			return type;
		if (tok.name[0] == '=' && is_array == 0 && flag == 1)
		{
			put_token();
			put_token();
			eval();
		}
	} while (tok.name[0] == ',');
	if (tok.name[0] != ';')
		serror(12, tok.line);
	return type;
}
