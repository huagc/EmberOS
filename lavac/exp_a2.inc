/*
 * Array element addressing, variable references, and lv0..lv7.
 */

void suzu_var(long t, long flag)
{
	long i, dim, len;
	long tt;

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
				if (var[t].attrib[0] && (var[t].type0 < P_CHAR || !flag))
				{
					if (RamBits > 16 || (var[t].type0 >= P_CHAR && var[t].type0 <= P_LONG))
						TEMP[total_sym].type = VLONG;
					else
						TEMP[total_sym].type = VINT;
				}
				total_sym++;
			}
			else
			{
				len = 1;
				for (; i < dim; i++)
					len = len * var[t].param[i + 1];
				if (var[t].type == VINT)
					len = len * 2;
				else if (var[t].type == VLONG || var[t].type == VFLOAT)
					len = len * 4;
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
				if (var[t].attrib[0])
				{
					if (RamBits > 16 || (var[t].type0 >= P_CHAR && var[t].type0 <= P_LONG))
						TEMP[total_sym].type = VLONG;
					else
						TEMP[total_sym].type = VINT;
					total_sym++;
					TEMP[total_sym].type = TK_ADD;
					total_sym++;
				}
				total_sym++;
			}
			put_token();
			return;
		}
		else
		{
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
	}
	tt = var[t].type;
	if (var[t].attrib[0] == 0 && var[t].type0 >= P_CHAR && var[t].type0 <= P_INT)
	{
		if (tt >= VCHAR && tt <= VINT)
		{
			tt = VLONG;
		}
	}
	if (tt == VINT)
	{
		TEMP[total_sym].type = CONLONG;
		TEMP[total_sym].val = 1;
		total_sym++;
		TEMP[total_sym].type = TK_LSHIFT;
		total_sym++;
	}
	else if (tt == VLONG || tt == VFLOAT)
	{
		TEMP[total_sym].type = CONLONG;
		TEMP[total_sym].val = 2;
		total_sym++;
		TEMP[total_sym].type = TK_LSHIFT;
		total_sym++;
	}
	if (flag)
	{
		TEMP[total_sym].type = OFFSET;
		TEMP[total_sym].val = var[t].vadr;
		if (var[t].attrib[0])
		{
			if (RamBits > 16 || (var[t].type0 >= P_CHAR && var[t].type0 <= P_LONG))
				TEMP[total_sym].type = VLONG;
			else
				TEMP[total_sym].type = VINT;
			total_sym++;
			TEMP[total_sym].type = TK_ADD;
			total_sym++;
		}
	}
	else
	{
		if (tt == VFLOAT)
			TEMP[total_sym].type = GFLOAT;
		else
		{
			TEMP[total_sym].type = tt + GCHAR - VCHAR;
		}
		TEMP[total_sym].val = var[t].vadr;
		if (var[t].attrib[0])
		{
			if (RamBits > 16 || (var[t].type0 >= P_CHAR && var[t].type0 <= P_LONG))
				TEMP[total_sym].type = VLONG;
			else
				TEMP[total_sym].type = VINT;
			total_sym++;
			TEMP[total_sym].type = TK_ADD;
			total_sym++;
			TEMP[total_sym].type = get_ptr(tt);
			if (TEMP[total_sym].type == GINT || TEMP[total_sym].type == GLONG)
			{
				TEMP[total_sym].val = 0;
			}
		}
	}
	total_sym++;
}

void suzu_lvar(long t, long flag)
{
	long i, dim, len;
	long tt;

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
				if (var[t].attrib[0] && (var[t].type0 < P_CHAR || !flag))
				{
					if (RamBits > 16 || (var[t].type0 >= P_CHAR && var[t].type0 <= P_LONG))
						TEMP[total_sym].type = LVLONG;
					else
						TEMP[total_sym].type = LVINT;
				}
				total_sym++;
			}
			else
			{
				len = 1;
				for (; i < dim; i++)
					len = len * var[t].param[i + 1];
				if (var[t].type == LVINT)
					len = len * 2;
				else if (var[t].type == LVLONG || var[t].type == LVFLOAT)
					len = len * 4;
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
				if (var[t].attrib[0])
				{
					if (RamBits > 16 || (var[t].type0 >= P_CHAR && var[t].type0 <= P_LONG))
						TEMP[total_sym].type = LVLONG;
					else
						TEMP[total_sym].type = LVINT;
					total_sym++;
					TEMP[total_sym].type = TK_ADD;
					total_sym++;
				}
				total_sym++;
			}
			put_token();
			return;
		}
		else
		{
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
			{
				expr();
			}
			get_token();
			if (tok.name[0] != ']')
				serror(35, tok.line);
		}
	}
	tt = var[t].type;
	if (var[t].attrib[0] == 0 && var[t].type0 >= P_CHAR && var[t].type0 <= P_INT)
	{
		if (tt >= LVCHAR && tt <= LVINT)
		{
			tt = LVLONG;
		}
	}
	if (tt == LVINT)
	{
		TEMP[total_sym].type = CONLONG;
		TEMP[total_sym].val = 1;
		total_sym++;
		TEMP[total_sym].type = TK_LSHIFT;
		total_sym++;
	}
	else if (tt == LVLONG || tt == LVFLOAT)
	{
		TEMP[total_sym].type = CONLONG;
		TEMP[total_sym].val = 2;
		total_sym++;
		TEMP[total_sym].type = TK_LSHIFT;
		total_sym++;
	}
	if (flag)
	{
		TEMP[total_sym].type = LOFFSET;
		TEMP[total_sym].val = var[t].vadr;
		if (var[t].attrib[0])
		{
			if (RamBits > 16 || (var[t].type0 >= P_CHAR && var[t].type0 <= P_LONG))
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
		if (tt == LVFLOAT)
			TEMP[total_sym].type = LGFLOAT;
		else
		{
			TEMP[total_sym].type = tt + LGCHAR - LVCHAR;
		}
		TEMP[total_sym].val = var[t].vadr;
		if (var[t].attrib[0])
		{
			if (RamBits > 16 || (var[t].type0 >= P_CHAR && var[t].type0 <= P_LONG))
				TEMP[total_sym].type = LVLONG;
			else
				TEMP[total_sym].type = LVINT;
			total_sym++;
			TEMP[total_sym].type = TK_ADD;
			total_sym++;
			TEMP[total_sym].type = get_ptr(tt);
			if (TEMP[total_sym].type == GINT || TEMP[total_sym].type == GLONG)
			{
				TEMP[total_sym].val = 0;
			}
		}
	}
	total_sym++;
}

void cvar(long flag)
{
	long t, t2;
	long is_star2;
	long type0;

	t = find_var(tok.name);
	if (t == -1)
	{
		if (flag)
			serror(7, tok.line);
		t = sys_func(tok.name);
		if (t)
		{
			if (t == TK_SETGRAPH)
				have_set_graph = 1;
			if (t == TK_SYSTEM)
			{
				get_token();
				if (tok.name[0] != '.')
					serror(27, tok.line);
				get_token();
				if (tok.type != ID)
					serror(27, tok.line);
				t2 = get_system_func(tok.name);
				if (t2 == -1)
					serror(27, tok.line);
				val_system_func(t2);
				TEMP[total_sym].type = CONCHAR;
				TEMP[total_sym].val = t2;
				total_sym++;
				TEMP[total_sym].type = t;
				total_sym++;
			}
			else if (t == TK_MATH)
			{
				get_token();
				if (tok.name[0] != '.')
					serror(27, tok.line);
				get_token();
				if (tok.type != ID)
					serror(27, tok.line);
				t2 = get_math_func(tok.name);
				if (t2 == -1)
					serror(27, tok.line);
				val_math_func(t2);
				TEMP[total_sym].type = CONCHAR;
				TEMP[total_sym].val = t2;
				total_sym++;
				TEMP[total_sym].type = t;
				total_sym++;
			}
			else if (sysvoid[t - TK_PUTCHAR])
				serror(36, tok.line);
			else
			{
				val_in_func(t);
				TEMP[total_sym].type = t;
				total_sym++;
			}
		}
		else
			serror(17, tok.line);
	}
	else
	{
		is_star2 = 0;
		type0 = var[t & 0x3fff].type0;
		get_token();
		if (tok.name[0] == '[')
			is_star2 = 1;
		put_token();
		if (flag || (var[t & 0x3fff].param[0] != 0 && var[t & 0x3fff].param[0] < 0x100 && is_star2 == 0))
		{
			if (type0 >= XCHAR && type0 <= XLONG)
			{
				type0 = type0 - XCHAR + P_CHAR;
			}
			else if (type0 == XFLOAT)
			{
				type0 = P_FLOAT;
			}
		}
		if (type0)
		{
			if (near_var_type1[near_var_index] == 0)
				near_var_type1[near_var_index] = type0;
			if (near_var_type2 == 0)
				near_var_type2 = type0;
			if (first_ptr == 0 && is_star == 0 && (flag || is_star2 == 0) && type0 >= P_CHAR && type0 <= P_FLOAT)
				first_ptr = type0;
			if (_arg_ptr[expr_lev & 255] == 0 && is_star == 0 && (flag || is_star2 == 0) && type0 >= P_CHAR && type0 <= P_FLOAT)
				_arg_ptr[expr_lev & 255] = type0;
			if (find_var_type == -1)
				find_var_type = type0;
		}
		if (t < 0x4000)
		{
			if (var[t].type >= 0x100)
			{
				struct_var(t, flag);
			}
			else if (var[t].param[0] == 0)
			{
				if (flag)
				{
					TEMP[total_sym].type = CONLONG;
					TEMP[total_sym].val = var[t].vadr;
				}
				else
				{
					TEMP[total_sym].type = var[t].type;
					TEMP[total_sym].val = var[t].vadr;
				}
				total_sym++;
			}
			else if (var[t].param[0] >= 0x100)
			{
				if (flag)
					serror(7, tok.line);
				if (var[t].type == 0)
				{
					if (void_out_func(t) == 0)
					{
						serror(36, tok.line);
					}
					else
					{
						TEMP[total_sym].type = CONLONG;
						TEMP[total_sym].val = var[t].vadr;
						total_sym++;
					}
				}
				else
				{
					if (val_out_func(t) == 0)
					{
						if (first_ptr == 0)
							first_ptr = var[t].type;
						TEMP[total_sym].type = TK_CALL;
						TEMP[total_sym].val = t;
						total_sym++;
					}
					else
					{
						TEMP[total_sym].type = CONLONG;
						TEMP[total_sym].val = var[t].vadr;
						total_sym++;
					}
				}
			}
			else
			{
				suzu_var(t, flag);
			}
		}
		else
		{
			t = t & 0x3fff;
			if (var[t].type >= 0x100)
			{
				struct_lvar(t, flag);
			}
			else if (var[t].param[0] == 0)
			{
				if (flag)
				{
					TEMP[total_sym].type = LLONG;
					TEMP[total_sym].val = var[t].vadr;
					if (var[t].attrib[0])
					{
						if (RamBits > 16 || (var[t].type0 >= P_CHAR && var[t].type0 <= P_LONG))
							TEMP[total_sym].type = LVLONG;
						else
							TEMP[total_sym].type = LVINT;
					}
				}
				else
				{
					TEMP[total_sym].type = var[t].type;
					TEMP[total_sym].val = var[t].vadr;
					if (var[t].attrib[0])
					{
						if (RamBits > 16 || (var[t].type0 >= P_CHAR && var[t].type0 <= P_LONG))
							TEMP[total_sym].type = LVLONG;
						else
							TEMP[total_sym].type = LVINT;
						total_sym++;
						TEMP[total_sym].type = get_ptr(var[t].type);
						if (TEMP[total_sym].type == GINT || TEMP[total_sym].type == GLONG)
						{
							TEMP[total_sym].val = 0;
						}
					}
				}
				total_sym++;
			}
			else
			{
				suzu_lvar(t, flag);
			}
		}
	}
}

void lv0()
{
	long i, t, t2, v, len;
	long is_read_ptr;
	long last_sym;
	long lv0_tmp;
	long lv0_is_inc;
	long lv0_member;
	long lv0_cs;
	long rec_sym;
	long last_type;
	long need_hack;

	last_sym = total_sym;
	near_var_type2 = 0;
	near_star2 = 0;
lv0x:
	get_token();
	if (tok.type == ICON)
	{
		if (tok.name[1])
		{
			TEMP[total_sym].type = CONFLOAT;
			_ff = 1;
		}
		else
			TEMP[total_sym].type = CONLONG;
		TEMP[total_sym].val = tok.val;
		total_sym++;
	}
	else if (tok.type == STRING)
	{
		char tempstr[256];
		long gblen;

		if (source_encoding == 1)
		{
			memset(tempstr, 0, 256);
			utf8_to_gb(tok.name, tempstr);
			gblen = strlen(tempstr);
			temp_store_string(tempstr, gblen);
		}
		else
		{
			temp_store_string(tok.name, tok.val);
		}
	}
	else if (tok.type == ID)
	{
		cvar(0);
	}
	else if (tok.name[0] == '&')
	{
		get_token();
		if (tok.type == ID)
			cvar(1);
		else if (tok.name[0] == '*')
			goto lv0x;
		else
			serror(5, tok.line);
	}
	else if (tok.name[0] == '+')
	{
		goto lv0x;
	}
	else if (tok.name[0] == '-')
	{
		lv0();
		TEMP[total_sym].type = TK_sub;
		total_sym++;
	}
	else if (tok.name[0] == INC)
	{
		rec_sym = total_sym;
		near_var_index++;
		near_star1[near_var_index] = 0;
		near_var_type1[near_var_index] = 0;
		lv0();
		if ((near_var_type1[near_var_index] >= P_INT && near_var_type1[near_var_index] <= P_FLOAT) && near_star1[near_var_index] == 0)
		{
			temp_move(total_sym, rec_sym, total_sym - rec_sym);
			total_sym += total_sym - rec_sym;
			TEMP[total_sym].type = CONLONG;
			if (near_var_type1[near_var_index] == P_INT)
				TEMP[total_sym].val = 2;
			else
				TEMP[total_sym].val = 4;
			total_sym++;
			TEMP[total_sym].type = TK_ADD;
			total_sym++;
			TEMP[total_sym].type = TK_LET;
			total_sym++;
		}
		else
		{
			TEMP[total_sym].type = TK_inc;
			total_sym++;
		}
		near_var_index--;
	}
	else if (tok.name[0] == DEC)
	{
		rec_sym = total_sym;
		near_var_index++;
		near_star1[near_var_index] = 0;
		near_var_type1[near_var_index] = 0;
		lv0();
		if ((near_var_type1[near_var_index] >= P_INT && near_var_type1[near_var_index] <= P_FLOAT) && near_star1[near_var_index] == 0)
		{
			temp_move(total_sym, rec_sym, total_sym - rec_sym);
			total_sym += total_sym - rec_sym;
			TEMP[total_sym].type = CONLONG;
			if (near_var_type1[near_var_index] == P_INT)
				TEMP[total_sym].val = 2;
			else
				TEMP[total_sym].val = 4;
			total_sym++;
			TEMP[total_sym].type = TK_SUB;
			total_sym++;
			TEMP[total_sym].type = TK_LET;
			total_sym++;
		}
		else
		{
			TEMP[total_sym].type = TK_dec;
			total_sym++;
		}
		near_var_index--;
	}
	else if (tok.name[0] == '~')
	{
		lv0();
		TEMP[total_sym].type = TK_not;
		total_sym++;
	}
	else if (tok.name[0] == '!')
	{
		lv0();
		TEMP[total_sym].type = TK_NOT;
		total_sym++;
	}
	else if (tok.name[0] == '*')
	{
		is_read_ptr = 1;
		is_star = 1;
		near_star1[near_var_index] = 1;
		near_star2 = 1;
		get_token();
		if (tok.name[0] == '(')
		{
			is_star = 2;
			goto LABEL_PTR;
		}
		lv0_is_inc = 0;
		if (tok.name[0] == INC || tok.name[0] == DEC)
		{
			lv0_is_inc = 1;
			get_token();
		}
		lv0_tmp = find_var(tok.name);
		if (lv0_tmp != -1)
		{
			lv0_tmp = lv0_tmp & ~0x4000;
			lv0_tmp = var[lv0_tmp].type0;
		}
		put_token();
		if (lv0_is_inc)
			put_token();
		lv0();
		if (lv0_tmp == P_INT)
		{
			if (is_lava1)
			{
				TEMP[total_sym].type = GINT;
				TEMP[total_sym].val = 0;
			}
			else
			{
				TEMP[total_sym].type = TK_IPTR;
			}
			total_sym++;
		}
		else if (lv0_tmp == P_LONG)
		{
			if (is_lava1)
			{
				TEMP[total_sym].type = GLONG;
				TEMP[total_sym].val = 0;
			}
			else
			{
				TEMP[total_sym].type = TK_LPTR;
			}
			total_sym++;
		}
		else if (lv0_tmp == P_FLOAT)
		{
			TEMP[total_sym].type = TK_FPTR;
			total_sym++;
		}
		else
		{
			if (lv0_tmp != P_CHAR)
			{
				if (lv0_tmp == 0)
					swarning(71, tok.line);
				else
					swarning(70, tok.line);
			}
			TEMP[total_sym].type = TK_PTR;
			total_sym++;
		}
		is_star = 0;
	}
	else if (tok.name[0] == '(')
	{
		is_read_ptr = 0;
	LABEL_PTR:
		get_token();
		if (tok.type == TYPE)
		{
			t = tok.name[0];
			if (is_read_ptr)
			{
				if (t >= P_CHAR && t <= P_FLOAT)
					goto LABEL_PTR_TYPE;
			}
			if (t == P_CHAR)
				goto LABEL_PTR_TYPE;
			get_token();
			if (tok.name[0] == '*')
			{
			LABEL_PTR_TYPE:
				if (find_var_type == -1)
					find_var_type = t;
				get_token();
				if (tok.name[0] != ')')
					serror(6, tok.line);
				if (is_read_ptr == 0)
				{
					if (t >= XCHAR && t <= XLONG)
						t = t - XCHAR + P_CHAR;
					else if (t == XFLOAT)
						t = P_FLOAT;
					if (t >= P_CHAR && t <= P_FLOAT)
					{
						if (first_ptr == 0)
							first_ptr = t;
						if (_arg_ptr[expr_lev & 255] == 0)
							_arg_ptr[expr_lev & 255] = t;
					}
					goto LABEL_CONVERT_TYPE;
				}
				lv0();
				is_read_ptr = 0;
				if (t == P_CHAR || t == XCHAR)
				{
					TEMP[total_sym].type = TK_PTR;
					total_sym++;
				}
				else if (t == P_INT || t == XINT)
				{
					if (is_lava1)
					{
						TEMP[total_sym].type = GINT;
						TEMP[total_sym].val = 0;
					}
					else
					{
						TEMP[total_sym].type = TK_IPTR;
					}
					total_sym++;
				}
				else if (t == P_LONG || t == XLONG)
				{
					if (is_lava1)
					{
						TEMP[total_sym].type = GLONG;
						TEMP[total_sym].val = 0;
					}
					else
					{
						TEMP[total_sym].type = TK_LPTR;
					}
					total_sym++;
				}
				else if (t == XFLOAT)
				{
					TEMP[total_sym].type = TK_FPTR;
					total_sym++;
				}
				else
				{
					serror(63, tok.line);
				}
				is_star = 0;
				return;
			}
			else
			{
				if (find_var_type == -1)
				{
					find_var_type = t;
				}
			}
		LABEL_CONVERT_TYPE:
			if (tok.name[0] != ')')
				serror(6, tok.line);
			lv0();
			if (is_read_ptr)
			{
				is_read_ptr = 0;
				if (t != P_CHAR)
				{
					swarning(70, tok.line);
				}
				TEMP[total_sym].type = TK_PTR;
				total_sym++;
			}
			else
			{
				if (t == XFLOAT)
				{
					TEMP[total_sym].type = T_FLOAT;
					total_sym++;
				}
				else if (t == XLONG)
				{
					TEMP[total_sym].type = T_LONG;
					total_sym++;
				}
				else if (t == XCHAR)
				{
					TEMP[total_sym].type = T_CHAR;
					total_sym++;
				}
				else if (t == XINT)
				{
					TEMP[total_sym].type = T_INT;
					total_sym++;
				}
				else if (t == P_CHAR)
				{
					TEMP[total_sym].type = T_LONG;
					total_sym++;
				}
				else if (t == P_INT)
				{
					TEMP[total_sym].type = T_LONG;
					total_sym++;
				}
				else if (t == P_LONG)
				{
					TEMP[total_sym].type = T_LONG;
					total_sym++;
				}
				else if (t == P_FLOAT)
				{
					TEMP[total_sym].type = T_LONG;
					total_sym++;
				}
				else
				{
					serror(63, tok.line);
				}
			}
			is_star = 0;
			return;
		}
		else
		{
			find_var_type = -1;
			put_token();
			expr();
			get_token();
			while (tok.name[0] == ',')
			{
				first_ptr = 0;
				TEMP[total_sym].type = TK_pop;
				total_sym++;
				expr();
				get_token();
			}
			if (tok.name[0] != ')')
				serror(6, tok.line);
			if (is_read_ptr)
			{
				is_read_ptr = 0;
				if (find_var_type == P_INT)
				{
					serror(68, tok.line);
				}
				else if (find_var_type == P_LONG)
				{
					serror(68, tok.line);
				}
				else if (find_var_type == P_FLOAT)
				{
					serror(68, tok.line);
				}
				else
				{
					if (find_var_type != P_CHAR)
					{
						swarning(70, tok.line);
					}
					TEMP[total_sym].type = TK_PTR;
					total_sym++;
				}
			}
			is_star = 0;
			find_var_type = 0;
		}
	}
	else if (tok.name[0] == SIZEOF)
	{
		t = 0;
		get_token();
		if (tok.name[0] == '(')
		{
			get_token();
			t++;
		}
		if (tok.name[0] == STRUCT)
		{
			get_token();
			if (tok.type != ID)
				serror(7, tok.line);
			t2 = find_struct(tok.name);
			if (t2 == -1)
				serror(53, tok.line);
			TEMP[total_sym].type = CONLONG;
			TEMP[total_sym].val = dstruct[t2].bytes;
			total_sym++;
		}
		else if (tok.name[0] == XCHAR)
		{
			TEMP[total_sym].type = CONLONG;
			TEMP[total_sym].val = 1;
			total_sym++;
		}
		else if (tok.name[0] == XINT)
		{
			TEMP[total_sym].type = CONLONG;
			TEMP[total_sym].val = 2;
			total_sym++;
		}
		else if (tok.name[0] == XLONG)
		{
			TEMP[total_sym].type = CONLONG;
			TEMP[total_sym].val = 4;
			total_sym++;
		}
		else if (tok.name[0] == XFLOAT)
		{
			TEMP[total_sym].type = CONLONG;
			TEMP[total_sym].val = 4;
			total_sym++;
		}
		else if (tok.name[0] >= P_CHAR && tok.name[0] <= P_VOID)
		{
			TEMP[total_sym].type = CONLONG;
			TEMP[total_sym].val = 4;
			total_sym++;
		}
		else if (tok.type == ID)
		{
			lv0_member = 0;
			v = find_var(tok.name);
			if (v == -1)
				serror(7, tok.line);
			v = v & 0x3fff;
			if (var[v].type >= 0x100)
			{
				get_token();
				if (tok.name[0] == '.')
				{
					lv0_member = 1;
				}
				else if (tok.name[0] == '-')
				{
					get_token();
					if (tok.name[0] == '>')
					{
						lv0_member = 1;
					}
					else
					{
						serror(53, tok.line);
					}
				}
				else
				{
					put_token();
				}
			}
			if (lv0_member == 0)
			{
				len = var[v].bytes;
				t2 = var[v].param[0];
				i = 0;
				for (; i < t2; i++)
				{
					get_token();
					if (tok.name[0] == '[')
					{
						get_token();
						get_token();
						if (tok.name[0] != ']')
							serror(6, tok.line);
					}
					else
					{
						put_token();
						break;
					}
				}
				if (i > 0 && i == t2 && var[v].attrib[0] == 1)
				{
					if (var[v].type0 == P_CHAR)
						len = 1;
					else if (var[v].type0 == P_INT)
						len = 2;
					else if (var[v].type0 == P_LONG)
						len = 4;
					else if (var[v].type0 == P_FLOAT)
						len = 4;
				}
				for (; i < t2; i++)
				{
					len = len * var[v].param[i + 1];
				}
			}
			else
			{
				lv0_cs = var[v].type & 0xff;
				get_token();
				if (tok.type != ID)
					serror(54, tok.line);
				lv0_member = find_member(tok.name, lv0_cs);
				if (lv0_member == -1)
				{
					serror(54, tok.line);
					return;
				}
				len = dstruct[lv0_cs].member[lv0_member].bytes;
				t2 = dstruct[lv0_cs].member[lv0_member].param[0];
				i = 0;
				for (; i < t2; i++)
				{
					get_token();
					if (tok.name[0] == '[')
					{
						get_token();
						get_token();
						if (tok.name[0] != ']')
							serror(6, tok.line);
					}
					else
					{
						put_token();
						break;
					}
				}
				for (; i < t2; i++)
				{
					len = len * dstruct[lv0_cs].member[lv0_member].param[i + 1];
				}
			}
			TEMP[total_sym].type = CONLONG;
			TEMP[total_sym].val = len;
			total_sym++;
		}
		else
			serror(7, tok.line);
		get_token();
		if (tok.name[0] == '*')
		{
			TEMP[total_sym - 1].type = CONLONG;
			TEMP[total_sym - 1].val = 4;
		}
		else
		{
			put_token();
		}
		if (t)
		{
			get_token();
			if (tok.name[0] != ')')
				serror(6, tok.line);
		}
	}
	else
	{
		serror(7, tok.line);
	}
	get_token();
	if (tok.name[0] == INC)
	{
		last_type = TEMP[total_sym - 1].type;
		need_hack = near_var_type2 >= P_INT && near_var_type2 <= P_FLOAT;
		if (last_type == GINT || last_type == GLONG || last_type == TK_IPTR || last_type == TK_LPTR || last_type == TK_FPTR)
		{
			need_hack = 0;
		}
		if (need_hack)
		{
			r_inc[r_inc_index].sym = total_sym;
			r_inc[r_inc_index].len = total_sym - last_sym;
			if (near_var_type2 == P_INT)
				r_inc[r_inc_index].val = 2;
			else
				r_inc[r_inc_index].val = 4;
			r_inc[r_inc_index].type = TK_ADD;
			r_inc_index++;
			temp_move(total_sym, last_sym, total_sym - last_sym);
			total_sym += total_sym - last_sym;
			TEMP[total_sym].type = CONLONG;
			if (near_var_type2 == P_INT)
				TEMP[total_sym].val = 2;
			else
				TEMP[total_sym].val = 4;
			total_sym++;
			TEMP[total_sym].type = TK_ADD;
			total_sym++;
			TEMP[total_sym].type = TK_LET;
			total_sym++;
			TEMP[total_sym].type = CONLONG;
			if (near_var_type2 == P_INT)
				TEMP[total_sym].val = 2;
			else
				TEMP[total_sym].val = 4;
			total_sym++;
			TEMP[total_sym].type = TK_SUB;
			total_sym++;
		}
		else
		{
			r_inc[r_inc_index].sym = total_sym;
			r_inc[r_inc_index].len = total_sym - last_sym;
			r_inc[r_inc_index].val = 1;
			r_inc[r_inc_index].type = TK_INC;
			r_inc_index++;
			TEMP[total_sym].type = TK_INC;
			total_sym++;
		}
	}
	else if (tok.name[0] == DEC)
	{
		last_type = TEMP[total_sym - 1].type;
		need_hack = near_var_type2 >= P_INT && near_var_type2 <= P_FLOAT;
		if (last_type == GINT || last_type == GLONG || last_type == TK_IPTR || last_type == TK_LPTR || last_type == TK_FPTR)
		{
			need_hack = 0;
		}
		if (need_hack)
		{
			r_inc[r_inc_index].sym = total_sym;
			r_inc[r_inc_index].len = total_sym - last_sym;
			if (near_var_type2 == P_INT)
				r_inc[r_inc_index].val = 2;
			else
				r_inc[r_inc_index].val = 4;
			r_inc[r_inc_index].type = TK_SUB;
			r_inc_index++;
			temp_move(total_sym, last_sym, total_sym - last_sym);
			total_sym += total_sym - last_sym;
			TEMP[total_sym].type = CONLONG;
			if (near_var_type2 == P_INT)
				TEMP[total_sym].val = 2;
			else
				TEMP[total_sym].val = 4;
			total_sym++;
			TEMP[total_sym].type = TK_SUB;
			total_sym++;
			TEMP[total_sym].type = TK_LET;
			total_sym++;
			TEMP[total_sym].type = CONLONG;
			if (near_var_type2 == P_INT)
				TEMP[total_sym].val = 2;
			else
				TEMP[total_sym].val = 4;
			total_sym++;
			TEMP[total_sym].type = TK_ADD;
			total_sym++;
		}
		else
		{
			r_inc[r_inc_index].sym = total_sym;
			r_inc[r_inc_index].len = total_sym - last_sym;
			r_inc[r_inc_index].val = 1;
			r_inc[r_inc_index].type = TK_DEC;
			r_inc_index++;
			TEMP[total_sym].type = TK_DEC;
			total_sym++;
		}
	}
	else
		put_token();
}

void lv1()
{
	long ptr1;
	long type;

	_arg_ptr[expr_lev & 255] = 0;
	lv0();
	ptr1 = _arg_ptr[expr_lev & 255];
lv1x:
	get_token();
	if (tok.name[0] == '*')
		type = TK_MUL;
	else if (tok.name[0] == '/')
		type = TK_DIV;
	else if (tok.name[0] == '%')
		type = TK_MOD;
	else
	{
		put_token();
		return;
	}
	_arg_ptr[expr_lev & 255] = 0;
	lv0();
	TEMP[total_sym].type = type;
	total_sym++;
	check_ptr(ptr1, _arg_ptr[expr_lev & 255]);
	goto lv1x;
}

void lv2()
{
	long ptr1;
	long type;

	_arg_ptr[expr_lev & 255] = 0;
	lv1();
	ptr1 = _arg_ptr[expr_lev & 255];
lv2x:
	get_token();
	if (tok.name[0] == '+')
		type = TK_ADD;
	else if (tok.name[0] == '-')
		type = TK_SUB;
	else
	{
		put_token();
		return;
	}
	_arg_ptr[expr_lev & 255] = 0;
	lv1();
	TEMP[total_sym].type = type;
	total_sym++;
	check_ptr(ptr1, _arg_ptr[expr_lev & 255]);
	goto lv2x;
}

void lv3()
{
	long ptr1;
	long type;

	_arg_ptr[expr_lev & 255] = 0;
	lv2();
	ptr1 = _arg_ptr[expr_lev & 255];
lv3x:
	get_token();
	if (tok.name[0] == LSHIFT)
		type = TK_LSHIFT;
	else if (tok.name[0] == RSHIFT)
		type = TK_RSHIFT;
	else
	{
		put_token();
		return;
	}
	_arg_ptr[expr_lev & 255] = 0;
	lv2();
	TEMP[total_sym].type = type;
	total_sym++;
	check_ptr(ptr1, _arg_ptr[expr_lev & 255]);
	goto lv3x;
}

void lv4()
{
	long type;

	lv3();
lv4x:
	get_token();
	if (tok.name[0] == EQL)
		type = TK_EQL;
	else if (tok.name[0] == NEQ)
		type = TK_NEQ;
	else if (tok.name[0] == LEQ)
		type = TK_LEQ;
	else if (tok.name[0] == GEQ)
		type = TK_GEQ;
	else if (tok.name[0] == '>')
		type = TK_GT;
	else if (tok.name[0] == '<')
		type = TK_LS;
	else
	{
		put_token();
		return;
	}
	first_ptr = 0;
	near_star2 = 0;
	near_var_type2 = 0;
	lv3();
	TEMP[total_sym].type = type;
	total_sym++;
	goto lv4x;
}

void lv5()
{
	long type;

	lv4();
lv5x:
	get_token();
	if (tok.name[0] == '&')
		type = TK_and;
	else if (tok.name[0] == '|')
		type = TK_or;
	else if (tok.name[0] == '^')
		type = TK_xor;
	else
	{
		put_token();
		return;
	}
	lv4();
	TEMP[total_sym].type = type;
	total_sym++;
	goto lv5x;
}

void lv6()
{
	long type;

	lv5();
lv6x:
	get_token();
	if (tok.name[0] == AND)
		type = TK_AND;
	else if (tok.name[0] == OR)
		type = TK_OR;
	else
	{
		put_token();
		return;
	}
	first_ptr = 0;
	near_star2 = 0;
	near_var_type2 = 0;
	lv5();
	TEMP[total_sym].type = type;
	total_sym++;
	goto lv6x;
}

void lv6_5()
{
	long type;

	lv6();
	get_token();
	while (tok.name[0] == '?')
	{
		first_ptr = 0;
		near_star2 = 0;
		near_var_type2 = 0;
		TEMP[total_sym].type = TK_JMPE;
		total_sym++;
		expr();
		get_token();
		if (tok.name[0] != ':')
		{
			serror(84, tok.line);
		}
		TEMP[total_sym].type = TK_JMP;
		total_sym++;
		expr();
		TEMP[total_sym].type = TK_JMPN;
		total_sym++;
		get_token();
	}
	put_token();
	return;
}

void lv7()
{
	long type;
	long j, num, i;
	long last_type;
	long pos[256];
	long ptr[256];
	char flag[256];

	j = 0;
	num = 0;
	ptr[0] = 0;
	pos[0] = total_sym;
	flag[0] = 0;
	lv6_5();
lv7x:
	near_star2 = 0;
	near_var_type2 = 0;
	get_token();
	if (tok.name[0] == '=')
	{
		r_inc_count = r_inc_index;
		for (i = r_inc_pos; i < r_inc_count; i++)
		{
			if (r_inc[i].type == TK_INC || r_inc[i].type == TK_DEC)
			{
				if (tok.name[1])
				{
					temp_move(r_inc[i].sym, r_inc[i].sym + 1, total_sym - r_inc[i].sym - 1);
					total_sym -= 1;
				}
				else
				{
					r_inc[i].len = 0;
				}
			}
			else
			{
				temp_move(r_inc[i].sym, r_inc[i].sym + r_inc[i].len + 5, total_sym - r_inc[i].sym - r_inc[i].len - 5);
				total_sym -= r_inc[i].len + 5;
			}
		}
		r_inc_pos = r_inc_count;
		last_type = TEMP[total_sym - 1].type;
		if (last_type == GINT || last_type == GLONG || last_type == TK_IPTR || last_type == TK_LPTR || last_type == TK_FPTR)
		{
			first_ptr = 0;
		}
		if (tok.name[1])
		{
			flag[num] = tok.name[1];
			temp_move(total_sym, pos[j], total_sym - pos[j]);
			total_sym += total_sym - pos[j];
			j++;
			pos[j] = total_sym;
		}
		else
		{
			flag[num] = 0;
		}
		ptr[num] = first_ptr;
		first_ptr = 0;
		near_star2 = 0;
		near_var_type2 = 0;
		type = TK_LET;
	}
	else
	{
		put_token();
		if (num > 0)
		{
			for (i = num - 1; i >= 0; i--)
			{
				long ttype;
				ttype = ptr[i];
				if (flag[i])
				{
					if (ttype >= P_INT && ttype <= P_FLOAT)
					{
						if (flag[i] == TK_ADD || flag[i] == TK_SUB)
						{
							if (first_ptr != 0)
							{
								serror(74, tok.line);
							}
							TEMP[total_sym].type = CONLONG;
							if (ttype == P_INT)
								TEMP[total_sym].val = 1;
							else
								TEMP[total_sym].val = 2;
							total_sym++;
							TEMP[total_sym].type = TK_LSHIFT;
							total_sym++;
						}
						else
						{
							serror(72, tok.line);
						}
					}
					TEMP[total_sym].type = flag[i];
					total_sym++;
				}
				else if (ttype >= P_INT && ttype <= P_FLOAT)
				{
					if (TEMP[total_sym - 1].type == CONLONG && TEMP[total_sym - 1].val == 0)
					{
					}
					else if (ttype != first_ptr)
					{
						serror(74, tok.line);
					}
				}
				TEMP[total_sym].type = type;
				total_sym++;
			}
		}
		if (tok.name[0] == ';' || tok.name[0] == ':' || tok.name[0] == '{' || tok.name[0] == '}' || (expr_lev == 1 && tok.name[0] == ')'))
		{
			first_ptr = 0;
		}
		if (tok.name[0] == ';' || tok.name[0] == ':' || tok.name[0] == ',' || tok.name[0] == '{' || tok.name[0] == '}' || (expr_lev == 1 && tok.name[0] == ')'))
		{
			for (i = 0; i < r_inc_count; i++)
			{
				if (r_inc[i].type == TK_INC || r_inc[i].type == TK_DEC)
				{
					if (r_inc[i].len > 0)
					{
						temp_move(total_sym, r_inc[i].sym - r_inc[i].len, r_inc[i].len);
						total_sym += r_inc[i].len;
						TEMP[total_sym].type = r_inc[i].type;
						total_sym++;
						TEMP[total_sym].type = TK_pop;
						total_sym++;
					}
				}
				else
				{
					temp_move(total_sym, r_inc[i].sym - r_inc[i].len, r_inc[i].len);
					total_sym += r_inc[i].len;
					temp_move(total_sym, r_inc[i].sym - r_inc[i].len, r_inc[i].len);
					total_sym += r_inc[i].len;
					TEMP[total_sym].type = CONLONG;
					TEMP[total_sym].val = r_inc[i].val;
					total_sym++;
					TEMP[total_sym].type = r_inc[i].type;
					total_sym++;
					TEMP[total_sym].type = TK_LET;
					total_sym++;
					TEMP[total_sym].type = TK_pop;
					total_sym++;
				}
			}
			r_inc_pos = 0;
			r_inc_count = 0;
			r_inc_index = 0;
		}
		pos[j] = total_sym;
		return;
	}
	lv6_5();
	num++;
	goto lv7x;
}

void expr()
{
	expr_lev++;
	lv7();
	expr_lev--;
}
