/*
 * Expressions: symbol classification, builtin calls, struct/array addressing,
 * variable references and the precedence ladder. Ported from lc's exp.c.
 */

#define USE_YH 1

long get_bytes(long val)
{
	if (val >= 0 && val < 256)
		return 1;
	if (val >= -32768 && val < 32768)
		return 2;
	return 4;
}

long sys_func(char name[])
{
	long i;

	for (i = 0; ; i++)
	{
		if (sysf[i][0] == '0')
			break;
		if (strcmp(sysf[i], name) == 0)
			return i + TK_PUTCHAR;
	}
	return 0;
}

long get_system_func(char name[])
{
	long i;

	for (i = 0; ; i++)
	{
		if (osf[i][0] == '0')
			break;
		if (strcmp(osf[i], name) == 0)
			return i;
	}
	return -1;
}

long get_math_func(char name[])
{
	long i;

	for (i = 0; ; i++)
	{
		if (mathf[i][0] == '0')
			break;
		if (strcmp(mathf[i], name) == 0)
			return i;
	}
	return -1;
}

void val_in_func(long fnum)
{
	long i, num;

	get_token();
	if (tok.name[0] != '(')
		serror(7, tok.line);
	num = sysfnum[fnum - TK_PUTCHAR];
	for (i = 0; i < num; i++)
	{
		expr();
		if (RamBits > 16)
		{
			TEMP[total_sym].type = TK_PASS;
			TEMP[total_sym].val = i * 4 + 8;
			total_sym++;
		}
		if (i < num - 1)
		{
			get_token();
			if (tok.name[0] != ',')
				serror(29, tok.line);
		}
	}
	get_token();
	if (tok.name[0] != ')')
		serror(22, tok.line);
}

void val_system_func(long fnum)
{
	long i, num;

	get_token();
	if (tok.name[0] != '(')
		serror(7, tok.line);
	num = osfnum[fnum];
	for (i = 0; i < num; i++)
	{
		expr();
		if (RamBits > 16)
		{
			TEMP[total_sym].type = TK_PASS;
			TEMP[total_sym].val = i * 4 + 8;
			total_sym++;
		}
		if (i < num - 1)
		{
			get_token();
			if (tok.name[0] != ',')
				serror(29, tok.line);
		}
	}
	get_token();
	if (tok.name[0] != ')')
		serror(22, tok.line);
}

void val_math_func(long fnum)
{
	long i, num;

	get_token();
	if (tok.name[0] != '(')
		serror(7, tok.line);
	num = mathfnum[fnum];
	for (i = 0; i < num; i++)
	{
		expr();
		if (RamBits > 16)
		{
			TEMP[total_sym].type = TK_PASS;
			TEMP[total_sym].val = i * 4 + 8;
			total_sym++;
		}
		if (i < num - 1)
		{
			get_token();
			if (tok.name[0] != ',')
				serror(29, tok.line);
		}
	}
	get_token();
	if (tok.name[0] != ')')
		serror(22, tok.line);
}

long val_out_func(long fnum)
{
	long i, num;

	get_token();
	if (tok.name[0] != '(')
	{
		put_token();
		return 1;
	}
	num = var[fnum].param[0] & 0xff;
	for (i = 0; i < num; i++)
	{
		expr();
		if (RamBits > 16)
		{
			TEMP[total_sym].type = TK_PASS;
			TEMP[total_sym].val = i * 4 + 8;
			total_sym++;
		}
		if (i < num - 1)
		{
			get_token();
			if (tok.name[0] != ',')
				serror(29, tok.line);
		}
	}
	get_token();
	if (tok.name[0] != ')')
		serror(22, tok.line);
	return 0;
}

long is_n2(long x)
{
	long i, t;

	t = 2;
	for (i = 1; i < 30; i++)
	{
		if (x < t)
			return 0;
		else if (x == t)
			return i;
		t = t * 2;
	}
	return 0;
}

long get_ptr(long t)
{
	if (is_lava1)
	{
		if (t == LVINT || t == VINT)
			return GINT;
		else if (t == LVLONG || t == VLONG)
			return GLONG;
		else if (t == LVFLOAT || t == VFLOAT)
			return TK_FPTR;
		return TK_PTR;
	}
	if (t == LVINT || t == VINT)
		return TK_IPTR;
	else if (t == LVLONG || t == VLONG)
		return TK_LPTR;
	else if (t == LVFLOAT || t == VFLOAT)
		return TK_FPTR;
	return TK_PTR;
}

void check_ptr(long arg1, long arg2)
{
	if ((arg1 >= P_INT && arg1 <= P_FLOAT) || (arg2 >= P_INT && arg2 <= P_FLOAT))
	{
		serror(72, tok.line);
	}
}

void temp_copy(long dst, long src)
{
	TEMP[dst].val = TEMP[src].val;
	TEMP[dst].type = TEMP[src].type;
	TEMP[dst].name_off = TEMP[src].name_off;
	TEMP[dst].flags = TEMP[src].flags;
}

void temp_move(long dst, long src, long count)
{
	long i;

	if (dst <= src)
	{
		for (i = 0; i < count; i++)
			temp_copy(dst + i, src + i);
	}
	else
	{
		for (i = count - 1; i >= 0; i--)
			temp_copy(dst + i, src + i);
	}
}

void xstruct(long count, long var_id, long flag)
{
	long i;

	put_token();
	for (i = 0; i < count - 1; i++)
	{
		TEMP[total_sym].type = TK_ADD;
		total_sym++;
	}
	if (var[var_id].attrib[0])
	{
		if (RamBits > 16 || (var[var_id].type0 >= P_CHAR && var[var_id].type0 <= P_LONG))
			TEMP[total_sym].type = LVLONG;
		else
			TEMP[total_sym].type = LVINT;
	}
	else
	{
		if (flag)
			TEMP[total_sym].type = LLONG;
		else
			TEMP[total_sym].type = CONLONG;
	}
	TEMP[total_sym].val = var[var_id].vadr;
	total_sym++;
	if (count)
	{
		TEMP[total_sym].type = TK_ADD;
		total_sym++;
	}
}

void struct_var(long t, long flag)
{
	long i, t2, tt, dim, cs, count, type, len;
	long n2;

	count = 0;
	tt = t;
	dim = var[t].param[0];
	for (i = 0; i < dim; i++)
	{
		get_token();
		if (tok.name[0] != '[')
		{
			if (i == 0)
			{
				TEMP[total_sym].type = CONLONG;
				TEMP[total_sym].val = var[t].vadr;
				total_sym++;
			}
			else
			{
				len = 1;
				for (; i < dim; i++)
					len = len * var[t].param[i + 1];
				len = len * var[t].bytes;
				if (len == 1)
				{
					;
				}
				else if (is_n2(len))
				{
					TEMP[total_sym].type = CONLONG;
					TEMP[total_sym].val = is_n2(len);
					total_sym++;
					TEMP[total_sym].type = TK_LSHIFT;
					total_sym++;
				}
				else
				{
					TEMP[total_sym].type = CONLONG;
					TEMP[total_sym].val = len;
					total_sym++;
					TEMP[total_sym].type = TK_MUL;
					total_sym++;
				}
				TEMP[total_sym].type = OFFSET;
				TEMP[total_sym].val = var[t].vadr;
				total_sym++;
			}
			put_token();
			return;
		}
		if (i)
		{
			if (var[t].param[i + 1] == 1)
			{
				;
			}
			else if (is_n2(var[t].param[i + 1]))
			{
				TEMP[total_sym].type = CONLONG;
				TEMP[total_sym].val = is_n2(var[t].param[i + 1]);
				total_sym++;
				TEMP[total_sym].type = TK_LSHIFT;
				total_sym++;
			}
			else
			{
				TEMP[total_sym].type = CONLONG;
				TEMP[total_sym].val = var[t].param[i + 1];
				total_sym++;
				TEMP[total_sym].type = TK_MUL;
				total_sym++;
			}
			expr();
			TEMP[total_sym].type = TK_ADD;
			total_sym++;
		}
		else
			expr();
		get_token();
		if (tok.name[0] != ']')
			serror(35, tok.line);
	}
	if (dim)
	{
		if (var[t].bytes == 1)
		{
			;
		}
		else if (is_n2(var[t].bytes))
		{
			TEMP[total_sym].type = CONLONG;
			TEMP[total_sym].val = is_n2(var[t].bytes);
			total_sym++;
			TEMP[total_sym].type = TK_LSHIFT;
			total_sym++;
		}
		else
		{
			TEMP[total_sym].type = CONLONG;
			TEMP[total_sym].val = var[t].bytes;
			total_sym++;
			TEMP[total_sym].type = TK_MUL;
			total_sym++;
		}
		count++;
	}
	cs = var[t].type & 0xff;
	for (;;)
	{
		get_token();
		if (tok.name[0] == '-')
		{
			get_token();
			if (tok.name[0] == '>')
			{
				goto LABEL_IS_MEMBER;
			}
			put_token();
		}
		if (tok.name[0] != '.')
		{
			xstruct(count, tt, 0);
			return;
		}
	LABEL_IS_MEMBER:
		get_token();
		if (tok.type != ID)
			serror(7, tok.line);
		t = find_member(tok.name, cs);
		if (t == -1)
			serror(54, tok.line);
		t2 = dstruct[cs].member[t].param[0];
		for (i = 0; i < t2; i++)
		{
			get_token();
			if (tok.name[0] != '[')
			{
				if (i == 0)
				{
					TEMP[total_sym].type = CONLONG;
					TEMP[total_sym].val = dstruct[cs].member[t].vadr;
					total_sym++;
				}
				else
				{
					len = 1;
					for (; i < t2; i++)
						len = len * dstruct[cs].member[t].param[i + 1];
					len = len * dstruct[cs].member[t].bytes;
					if (len == 1)
					{
						;
					}
					else if (is_n2(len))
					{
						TEMP[total_sym].type = CONLONG;
						TEMP[total_sym].val = is_n2(len);
						total_sym++;
						TEMP[total_sym].type = TK_LSHIFT;
						total_sym++;
					}
					else
					{
						TEMP[total_sym].type = CONLONG;
						TEMP[total_sym].val = len;
						total_sym++;
						TEMP[total_sym].type = TK_MUL;
						total_sym++;
					}
					TEMP[total_sym].type = OFFSET;
					TEMP[total_sym].val = dstruct[cs].member[t].vadr;
					total_sym++;
				}
				count++;
				xstruct(count, tt, 0);
				return;
			}
			if (i)
			{
				if (dstruct[cs].member[t].param[i + 1] == 1)
				{
					;
				}
				else if (is_n2(dstruct[cs].member[t].param[i + 1]))
				{
					TEMP[total_sym].type = CONLONG;
					TEMP[total_sym].val = is_n2(dstruct[cs].member[t].param[i + 1]);
					total_sym++;
					TEMP[total_sym].type = TK_LSHIFT;
					total_sym++;
				}
				else
				{
					TEMP[total_sym].type = CONLONG;
					TEMP[total_sym].val = dstruct[cs].member[t].param[i + 1];
					total_sym++;
					TEMP[total_sym].type = TK_MUL;
					total_sym++;
				}
				expr();
				TEMP[total_sym].type = TK_ADD;
				total_sym++;
			}
			else
				expr();
			get_token();
			if (tok.name[0] != ']')
				serror(35, tok.line);
		}
		if (t2)
		{
			if (dstruct[cs].member[t].bytes == 1)
			{
				;
			}
			else if (is_n2(dstruct[cs].member[t].bytes))
			{
				TEMP[total_sym].type = CONLONG;
				TEMP[total_sym].val = is_n2(dstruct[cs].member[t].bytes);
				total_sym++;
				TEMP[total_sym].type = TK_LSHIFT;
				total_sym++;
			}
			else
			{
				TEMP[total_sym].type = CONLONG;
				TEMP[total_sym].val = dstruct[cs].member[t].bytes;
				total_sym++;
				TEMP[total_sym].type = TK_MUL;
				total_sym++;
			}
		}
		TEMP[total_sym].type = CONLONG;
		TEMP[total_sym].val = dstruct[cs].member[t].vadr;
		total_sym++;
		if (t2)
		{
			TEMP[total_sym].type = TK_ADD;
			total_sym++;
		}
		count++;
		type = dstruct[cs].member[t].type;
		if (type < 0x100)
			break;
		cs = type & 0xff;
	}
	for (i = 0; i < count - 1; i++)
	{
		TEMP[total_sym].type = TK_ADD;
		total_sym++;
	}
	if (flag)
	{
		TEMP[total_sym].type = OFFSET;
		TEMP[total_sym].val = var[tt].vadr;
	}
	else
	{
		if (type == VFLOAT)
			TEMP[total_sym].type = GFLOAT;
		else
			TEMP[total_sym].type = type + GCHAR - VCHAR;
		TEMP[total_sym].val = var[tt].vadr;
	}
	total_sym++;
}

void struct_lvar(long t, long flag)
{
	long i, t2, tt, dim, cs, count, type, len;
	long n2;

	count = 0;
	tt = t;
	dim = var[t].param[0];
	for (i = 0; i < dim; i++)
	{
		get_token();
		if (tok.name[0] != '[')
		{
			if (i == 0)
			{
				TEMP[total_sym].type = LLONG;
				TEMP[total_sym].val = var[t].vadr;
				total_sym++;
			}
			else
			{
				len = 1;
				for (; i < dim; i++)
					len = len * var[t].param[i + 1];
				len = len * var[t].bytes;
				if (len == 1)
				{
					;
				}
				else if (is_n2(len))
				{
					TEMP[total_sym].type = CONLONG;
					TEMP[total_sym].val = is_n2(len);
					total_sym++;
					TEMP[total_sym].type = TK_LSHIFT;
					total_sym++;
				}
				else
				{
					TEMP[total_sym].type = CONLONG;
					TEMP[total_sym].val = len;
					total_sym++;
					TEMP[total_sym].type = TK_MUL;
					total_sym++;
				}
				TEMP[total_sym].type = LOFFSET;
				TEMP[total_sym].val = var[t].vadr;
				total_sym++;
			}
			put_token();
			return;
		}
		if (i)
		{
			if (var[t].param[i + 1] == 1)
			{
				;
			}
			else if (is_n2(var[t].param[i + 1]))
			{
				TEMP[total_sym].type = CONLONG;
				TEMP[total_sym].val = is_n2(var[t].param[i + 1]);
				total_sym++;
				TEMP[total_sym].type = TK_LSHIFT;
				total_sym++;
			}
			else
			{
				TEMP[total_sym].type = CONLONG;
				TEMP[total_sym].val = var[t].param[i + 1];
				total_sym++;
				TEMP[total_sym].type = TK_MUL;
				total_sym++;
			}
			expr();
			TEMP[total_sym].type = TK_ADD;
			total_sym++;
		}
		else
			expr();
		get_token();
		if (tok.name[0] != ']')
			serror(35, tok.line);
	}
	if (dim)
	{
		if (var[t].bytes == 1)
		{
			;
		}
		else if (is_n2(var[t].bytes))
		{
			TEMP[total_sym].type = CONLONG;
			TEMP[total_sym].val = is_n2(var[t].bytes);
			total_sym++;
			TEMP[total_sym].type = TK_LSHIFT;
			total_sym++;
		}
		else
		{
			TEMP[total_sym].type = CONLONG;
			TEMP[total_sym].val = var[t].bytes;
			total_sym++;
			TEMP[total_sym].type = TK_MUL;
			total_sym++;
		}
		count++;
	}
	cs = var[t].type & 0xff;
	for (;;)
	{
		get_token();
		if (tok.name[0] == '-')
		{
			get_token();
			if (tok.name[0] == '>')
			{
				goto LABEL_IS_MEMBER2;
			}
			put_token();
		}
		if (tok.name[0] != '.')
		{
			xstruct(count, tt, 1);
			return;
		}
	LABEL_IS_MEMBER2:
		get_token();
		if (tok.type != ID)
			serror(7, tok.line);
		t = find_member(tok.name, cs);
		if (t == -1)
			serror(54, tok.line);
		t2 = dstruct[cs].member[t].param[0];
		for (i = 0; i < t2; i++)
		{
			get_token();
			if (tok.name[0] != '[')
			{
				if (i == 0)
				{
					TEMP[total_sym].type = CONLONG;
					TEMP[total_sym].val = dstruct[cs].member[t].vadr;
					total_sym++;
				}
				else
				{
					len = 1;
					for (; i < t2; i++)
						len = len * dstruct[cs].member[t].param[i + 1];
					len = len * dstruct[cs].member[t].bytes;
					if (len == 1)
					{
						;
					}
					else if (is_n2(len))
					{
						TEMP[total_sym].type = CONLONG;
						TEMP[total_sym].val = is_n2(len);
						total_sym++;
						TEMP[total_sym].type = TK_LSHIFT;
						total_sym++;
					}
					else
					{
						TEMP[total_sym].type = CONLONG;
						TEMP[total_sym].val = len;
						total_sym++;
						TEMP[total_sym].type = TK_MUL;
						total_sym++;
					}
					TEMP[total_sym].type = OFFSET;
					TEMP[total_sym].val = dstruct[cs].member[t].vadr;
					total_sym++;
				}
				count++;
				xstruct(count, tt, 1);
				return;
			}
			if (i)
			{
				if (dstruct[cs].member[t].param[i + 1] == 1)
				{
					;
				}
				else if (is_n2(dstruct[cs].member[t].param[i + 1]))
				{
					TEMP[total_sym].type = CONLONG;
					TEMP[total_sym].val = is_n2(dstruct[cs].member[t].param[i + 1]);
					total_sym++;
					TEMP[total_sym].type = TK_LSHIFT;
					total_sym++;
				}
				else
				{
					TEMP[total_sym].type = CONLONG;
					TEMP[total_sym].val = dstruct[cs].member[t].param[i + 1];
					total_sym++;
					TEMP[total_sym].type = TK_MUL;
					total_sym++;
				}
				expr();
				TEMP[total_sym].type = TK_ADD;
				total_sym++;
			}
			else
				expr();
			get_token();
			if (tok.name[0] != ']')
				serror(35, tok.line);
		}
		if (t2)
		{
			if (dstruct[cs].member[t].bytes == 1)
			{
				;
			}
			else if (is_n2(dstruct[cs].member[t].bytes))
			{
				TEMP[total_sym].type = CONLONG;
				TEMP[total_sym].val = is_n2(dstruct[cs].member[t].bytes);
				total_sym++;
				TEMP[total_sym].type = TK_LSHIFT;
				total_sym++;
			}
			else
			{
				TEMP[total_sym].type = CONLONG;
				TEMP[total_sym].val = dstruct[cs].member[t].bytes;
				total_sym++;
				TEMP[total_sym].type = TK_MUL;
				total_sym++;
			}
		}
		TEMP[total_sym].type = CONLONG;
		TEMP[total_sym].val = dstruct[cs].member[t].vadr;
		total_sym++;
		if (t2)
		{
			TEMP[total_sym].type = TK_ADD;
			total_sym++;
		}
		count++;
		type = dstruct[cs].member[t].type;
		if (type < 0x100)
			break;
		cs = type & 0xff;
	}
	for (i = 0; i < count - 1; i++)
	{
		TEMP[total_sym].type = TK_ADD;
		total_sym++;
	}
	if (flag)
	{
		TEMP[total_sym].type = LOFFSET;
		TEMP[total_sym].val = var[tt].vadr;
		if (var[tt].attrib[0])
		{
			if (RamBits > 16 || (var[tt].type0 >= P_CHAR && var[tt].type0 <= P_LONG))
				TEMP[total_sym].type = LVLONG;
			else
				TEMP[total_sym].type = LVINT;
			total_sym++;
			TEMP[total_sym].type = TK_ADD;
			total_sym++;
		}
	}
	else
	{
		if (type == LVFLOAT)
			TEMP[total_sym].type = LGFLOAT;
		else
			TEMP[total_sym].type = type + LGCHAR - VCHAR;
		TEMP[total_sym].val = var[tt].vadr;
		if (var[tt].attrib[0])
		{
			if (RamBits > 16 || (var[tt].type0 >= P_CHAR && var[tt].type0 <= P_LONG))
				TEMP[total_sym].type = LVLONG;
			else
				TEMP[total_sym].type = LVINT;
			total_sym++;
			TEMP[total_sym].type = TK_ADD;
			total_sym++;
			TEMP[total_sym].type = get_ptr(type);
			if (TEMP[total_sym].type == GINT || TEMP[total_sym].type == GLONG)
			{
				TEMP[total_sym].val = 0;
			}
		}
	}
	total_sym++;
}
