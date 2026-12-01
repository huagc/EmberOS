/*
 * Preprocessor directives and constant-expression evaluation, ported from
 * lc's pre.c.
 */

void copy_con(long dst, long src)
{
	long i;
	for (i = 0; i < 32; i++)
		con[dst].name[i] = con[src].name[i];
	con[dst].val = con[src].val;
	con[dst].type = con[src].type;
}

long find_con(char name[])
{
	long i;
	for (i = 0; i < cur_con; i++)
	{
		if (strcmp(con[i].name, name) == 0)
			return i;
	}
	return -1;
}

void del_con(long t)
{
	if (t < sys_cons)
	{
		if (t != sys_cons - 1)
			copy_con(t, sys_cons - 1);
		sys_cons--;
		t = sys_cons;
	}
	if (t < cur_con)
	{
		if (t != cur_con - 1)
			copy_con(t, cur_con - 1);
		cur_con--;
	}
}

void con_init()
{
	long i;

	for (i = 0; ; i++)
	{
		if (sysc[i][0] == '0')
			break;
		strcpy(con[i].name, sysc[i]);
		con[i].val = syscon[i];
		con[i].type = 0;
	}
	cur_con = i;
	sys_cons = i;
	in_pre = 0;
}

long con_token()
{
	long t;

	if (in_pre == 2)
		return 0;
	t = find_con(tok.name);
	if (t != -1)
	{
		tok.type = ICON;
		tok.val = con[t].val;
		tok.name[0] = 0;
		tok.name[1] = con[t].type;
		return 1;
	}
	return 0;
}

float i2f(long i)
{
	return *(float*)&i;
}

long f2i(float f)
{
	return *(long*)&f;
}

/*
 * lc is built on x86-64, so its "long" locals are 64-bit. Constant folding
 * shifts therefore operate on sign-extended 64-bit values and the result is
 * truncated to int afterwards. These helpers reproduce the low 32 bits.
 */
long fold_lshift(long xx, long yy)
{
	long n;
	n = yy & 63;
	if (n == 0)
		return xx;
	if (n < 32)
		return xx << n;
	return 0;
}

long fold_rshift(long xx, long yy)
{
	long n;
	n = yy & 63;
	if (n == 0)
		return xx;
	if (xx >= 0)
	{
		if (n < 32)
			return (xx >> n) & 0xffffffff;
		return 0;
	}
	if (n < 32)
		return (xx >> n) | (0xffffffff << (32 - n));
	/* n in 33..63: low 32 bits come from the sign-extension ones. */
	return 0xffffffff >> (n - 32);
}

long con_cal(long a, long b, long fa, long fb, long c)
{
	float x, y, tf;
	long xx, yy, ret;
	long f;

	f = 1;
	if (fa)
	{
		x = i2f(a);
		if (fb)
			y = i2f(b);
		else
			y = (float)b;
	}
	else
	{
		if (fb)
		{
			x = (float)a;
			y = i2f(b);
		}
		else
		{
			f = 0;
			xx = a;
			yy = b;
		}
	}
	switch (c)
	{
	case TK_ADD:
		if (f)
		{
			tf = x + y;
			ret = f2i(tf);
		}
		else
			ret = xx + yy;
		break;
	case TK_SUB:
		if (f)
		{
			tf = x - y;
			ret = f2i(tf);
		}
		else
			ret = xx - yy;
		break;
	case TK_MUL:
		if (f)
		{
			tf = x * y;
			ret = f2i(tf);
		}
		else
			ret = xx * yy;
		break;
	case TK_DIV:
		if (f)
		{
			if (y == 0)
				serror(11, tok.line);
			tf = x / y;
			ret = f2i(tf);
		}
		else
		{
			if (yy == 0)
				serror(11, tok.line);
			ret = xx / yy;
		}
		break;
	case TK_MOD:
		if (yy == 0)
			serror(11, tok.line);
		ret = xx % yy;
		break;
	case TK_LSHIFT:
		if (yy < 0)
			ret = 0;
		else
			ret = fold_lshift(xx, yy);
		break;
	case TK_RSHIFT:
		if (yy < 0)
			ret = 0;
		else
			ret = fold_rshift(xx, yy);
		break;
	case TK_and:
		ret = xx & yy;
		break;
	case TK_or:
		ret = xx | yy;
		break;
	case TK_xor:
		ret = xx ^ yy;
		break;
	case TK_LS:
		if (f)
		{
			if (x < y)
				ret = LTRUE;
			else
				ret = LFALSE;
		}
		else
		{
			if (xx < yy)
				ret = LTRUE;
			else
				ret = LFALSE;
		}
		f = 0;
		break;
	case TK_GT:
		if (f)
		{
			if (x > y)
				ret = LTRUE;
			else
				ret = LFALSE;
		}
		else
		{
			if (xx > yy)
				ret = LTRUE;
			else
				ret = LFALSE;
		}
		f = 0;
		break;
	case TK_EQL:
		if (f)
		{
			if (x == y)
				ret = LTRUE;
			else
				ret = LFALSE;
		}
		else
		{
			if (xx == yy)
				ret = LTRUE;
			else
				ret = LFALSE;
		}
		f = 0;
		break;
	case TK_NEQ:
		if (f)
		{
			if (x != y)
				ret = LTRUE;
			else
				ret = LFALSE;
		}
		else
		{
			if (xx != yy)
				ret = LTRUE;
			else
				ret = LFALSE;
		}
		f = 0;
		break;
	case TK_LEQ:
		if (f)
		{
			if (x <= y)
				ret = LTRUE;
			else
				ret = LFALSE;
		}
		else
		{
			if (xx <= yy)
				ret = LTRUE;
			else
				ret = LFALSE;
		}
		f = 0;
		break;
	case TK_GEQ:
		if (f)
		{
			if (x >= y)
				ret = LTRUE;
			else
				ret = LFALSE;
		}
		else
		{
			if (xx >= yy)
				ret = LTRUE;
			else
				ret = LFALSE;
		}
		f = 0;
		break;
	case TK_AND:
		if (f)
		{
			if (x && y)
				ret = LTRUE;
			else
				ret = LFALSE;
		}
		else
		{
			if (xx && yy)
				ret = LTRUE;
			else
				ret = LFALSE;
		}
		f = 0;
		break;
	case TK_OR:
		if (f)
		{
			if (x || y)
				ret = LTRUE;
			else
				ret = LFALSE;
		}
		else
		{
			if (xx || yy)
				ret = LTRUE;
			else
				ret = LFALSE;
		}
		f = 0;
		break;
	}
	if (f)
	{
		if ((((ret >> 23) & 0xff)) == 0xff)
			serror(60, tok.line);
		/* lc's ret is a 64-bit long here, so its 0x80000000 (-0.0) check
		 * never matches a sign-extended f2i() result; keep the bits. */
	}
	con_cal_f = f;
	return ret;
}

void conlv0()
{
lv0x:
	get_tokenv();
	del_token();
	if (tok.type == ICON)
	{
		TEMP[total_sym].type = CONLONG;
		TEMP[total_sym].val = tok.val;
		TEMP[total_sym].flags = tok.name[1];
		total_sym++;
	}
	else if (tok.type == ID)
	{
		serror(42, tok.line);
	}
	else if (tok.name[0] == '+')
	{
		goto lv0x;
	}
	else if (tok.name[0] == '-')
	{
		conlv0();
		TEMP[total_sym].type = TK_sub;
		total_sym++;
	}
	else if (tok.name[0] == '~')
	{
		conlv0();
		TEMP[total_sym].type = TK_not;
		total_sym++;
	}
	else if (tok.name[0] == '!')
	{
		conlv0();
		TEMP[total_sym].type = TK_NOT;
		total_sym++;
	}
	else if (tok.name[0] == '(')
	{
		conexpr();
		get_tokenv();
		del_token();
		if (tok.name[0] != ')')
			serror(6, tok.line);
	}
	else
	{
		serror(7, tok.line);
	}
}

void conlv1()
{
	long type;

	conlv0();
lv1x:
	get_tokenv();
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
	del_token();
	conlv0();
	TEMP[total_sym].type = type;
	total_sym++;
	goto lv1x;
}

void conlv2()
{
	long type;

	conlv1();
lv2x:
	get_tokenv();
	if (tok.name[0] == '+')
		type = TK_ADD;
	else if (tok.name[0] == '-')
		type = TK_SUB;
	else
	{
		put_token();
		return;
	}
	del_token();
	conlv1();
	TEMP[total_sym].type = type;
	total_sym++;
	goto lv2x;
}

void conlv3()
{
	long type;

	conlv2();
lv3x:
	get_tokenv();
	if (tok.name[0] == LSHIFT)
		type = TK_LSHIFT;
	else if (tok.name[0] == RSHIFT)
		type = TK_RSHIFT;
	else
	{
		put_token();
		return;
	}
	del_token();
	conlv2();
	TEMP[total_sym].type = type;
	total_sym++;
	goto lv3x;
}

void conlv4()
{
	long type;

	conlv3();
lv4x:
	get_tokenv();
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
	del_token();
	conlv3();
	TEMP[total_sym].type = type;
	total_sym++;
	goto lv4x;
}

void conlv5()
{
	long type;

	conlv4();
lv5x:
	get_tokenv();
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
	del_token();
	conlv4();
	TEMP[total_sym].type = type;
	total_sym++;
	goto lv5x;
}

void conlv6()
{
	long type;

	conlv5();
lv6x:
	get_tokenv();
	if (tok.name[0] == AND)
		type = TK_AND;
	else if (tok.name[0] == OR)
		type = TK_OR;
	else
	{
		put_token();
		return;
	}
	del_token();
	conlv5();
	TEMP[total_sym].type = type;
	total_sym++;
	goto lv6x;
}

void conexpr()
{
	conlv6();
}

long coneval()
{
	long id[64], f[64];
	long i, s_top;

	total_sym = 0;
	conexpr();
	s_top = 0;
	for (i = 0; i < 64; i++)
	{
		id[i] = 0;
		f[i] = 0;
	}
	for (i = 0; i < total_sym; i++)
	{
		if (TEMP[i].type == CONLONG)
		{
			f[s_top] = TEMP[i].flags;
			id[s_top] = TEMP[i].val;
			s_top++;
			if (s_top >= 64)
				serror(10, tok.line);
		}
		else if (TEMP[i].type == TK_sub)
		{
			if (f[s_top - 1])
				id[s_top - 1] = f2i(0 - i2f(id[s_top - 1]));
			else
				id[s_top - 1] = 0 - id[s_top - 1];
		}
		else if (TEMP[i].type == TK_not)
		{
			if (f[s_top - 1])
				serror(62, tok.line);
			id[s_top - 1] = id[s_top - 1] ^ 0xffffffff;
		}
		else if (TEMP[i].type == TK_NOT)
		{
			if (id[s_top - 1])
				id[s_top - 1] = LFALSE;
			else
				id[s_top - 1] = LTRUE;
			f[s_top - 1] = 0;
		}
		else if (TEMP[i].type == TK_ADD ||
				 TEMP[i].type == TK_SUB ||
				 TEMP[i].type == TK_MUL ||
				 TEMP[i].type == TK_DIV ||
				 TEMP[i].type == TK_EQL ||
				 TEMP[i].type == TK_NEQ ||
				 TEMP[i].type == TK_LEQ ||
				 TEMP[i].type == TK_GEQ ||
				 TEMP[i].type == TK_GT ||
				 TEMP[i].type == TK_LS ||
				 TEMP[i].type == TK_AND ||
				 TEMP[i].type == TK_OR)
		{
			s_top--;
			id[s_top - 1] = con_cal(id[s_top - 1], id[s_top], f[s_top - 1], f[s_top], TEMP[i].type);
			f[s_top - 1] = con_cal_f;
		}
		else if (TEMP[i].type == TK_MOD ||
				 TEMP[i].type == TK_LSHIFT ||
				 TEMP[i].type == TK_RSHIFT ||
				 TEMP[i].type == TK_and ||
				 TEMP[i].type == TK_or ||
				 TEMP[i].type == TK_xor)
		{
			s_top--;
			if (f[s_top] || f[s_top - 1])
				serror(62, tok.line);
			id[s_top - 1] = con_cal(id[s_top - 1], id[s_top], f[s_top - 1], f[s_top], TEMP[i].type);
			f[s_top - 1] = con_cal_f;
		}
		else
		{
			serror(7, tok.line);
		}
	}
	if (s_top != 1)
		serror(7, tok.line);
	_ff = f[0];
	if (f[0])
	{
		if ((((id[0] >> 23) & 0xff)) == 0xff)
			serror(60, tok.line);
	}
	return id[0];
}

long find_else()
{
	long t;
	long tif[20];

	t = 0;
	for (;;)
	{
		get_tokenv();
		del_token();
		if (tok.type == FEND)
			serror(64, tok.line);
		if (tok.type != LINEHEAD)
			continue;
		for (;;)
		{
			get_tokenv();
			del_token();
			if (tok.type != LINEHEAD)
				break;
		}
		if (tok.name[0] == '#')
		{
			get_tokenv();
			del_token();
			if (tok.name[0] == IF || strcmp((char*)tok.name, "ifdef") == 0 || strcmp((char*)tok.name, "ifndef") == 0)
			{
				t++;
				tif[t] = 0;
			}
			else if (strcmp((char*)tok.name, "endif") == 0)
			{
				if (t == 0)
					return 0;
				t--;
			}
			else if (tok.name[0] == ELSE)
			{
				if (t == 0)
					return 1;
				if (tif[t])
					serror(64, tok.line);
				else
					tif[t] = 1;
			}
		}
	}
}

void pre_ctrl()
{
	long t, id, cnt, len, i;
	if (sif_flag == 0)
	{
		cur_sif = 0;
		sif_flag = 1;
	}
	in_pre = 1;
	get_tokenv();
	if (strcmp((char*)tok.name, "define") == 0)
	{
		in_pre = 2;
		get_tokenv();
		in_pre = 1;
		if (tok.type != ID)
			serror(42, tok.line);
		id = find_con(tok.name);
		if (id >= sys_cons)
			serror(16, tok.line);
		if (id >= 0)
			del_con(id);
		if (cur_con >= MAX_CON)
			serror(18, tok.line);
		strcpy(con[cur_con].name, tok.name);
		id = cur_con;
		cur_con++;
		con[id].val = 1;
		con[id].type = 0;
		del_token();
		del_token();
		get_tokenv();
		put_token();
		if (tok.type == LINEHEAD)
			;
		else
		{
			t = coneval();
			con[id].val = t;
			con[id].type = _ff;
		}
	}
	else if (strcmp((char*)tok.name, "undef") == 0)
	{
		in_pre = 2;
		get_tokenv();
		in_pre = 1;
		if (tok.type != ID)
			serror(7, tok.line);
		del_token();
		del_token();
		t = find_con(tok.name);
		if (t != -1)
			del_con(t);
	}
	else if (strcmp((char*)tok.name, "include") == 0)
	{
		del_token();
		include();
	}
	else if (strcmp((char*)tok.name, "watch") == 0)
	{
		cnt = 1;
	NEXT_WATCH:
		in_pre = 2;
		get_tokenv();
		cnt++;
		t = 0;
		if (tok.name[0] == '*')
		{
			t = 1;
			get_tokenv();
			cnt++;
		}
		in_pre = 1;
		if (tok.type != ID)
			serror(14, tok.line);
		if (cur_watch >= MAX_WATCH)
			serror(80, tok.line);
		id = cur_watch;
		cur_watch++;
		len = strlen(tok.name);
		if (len >= 31)
			len = 31;
		if (t == 0)
		{
			for (i = 0; i < len; i++)
				watch[id].name[i] = tok.name[i];
		}
		else
		{
			watch[id].name[0] = '*';
			for (i = 0; i < len; i++)
				watch[id].name[i + 1] = tok.name[i];
			len++;
		}
		watch[id].name[len] = 0;
		watch[id].format[0] = 0;
		watch[id].vadr = 0;
		watch[id].bytes = 0;
	CHECK_LINEHEAD:
		while (cnt > 0)
		{
			cnt--;
			del_token();
		}
		get_tokenv();
		cnt++;
		if (tok.type == LINEHEAD)
		{
			put_token();
		}
		else if (tok.type == DELIMITER)
		{
			t = tok.name[0];
			if (t == '.')
			{
				in_pre = 2;
				get_tokenv();
				cnt++;
				in_pre = 1;
				if (tok.type != ID)
					serror(14, tok.line);
				watch[id].name[len] = '.';
				for (i = 0; i < 31; i++)
					watch[id].name[len + 1 + i] = tok.name[i];
				watch[id].name[len + 1 + 31] = 0;
				goto CHECK_LINEHEAD;
			}
			if (t == '%')
			{
				t = prog[rcp];
				rcp++;
				if (t == 'x' || t == 'X' || t == 'd' || t == 'f' || t == 'c' || t == 's')
				{
					watch[id].format[0] = '%';
					watch[id].format[1] = t;
					watch[id].format[2] = 0;
					t = prog[rcp];
					rcp++;
				}
				else
				{
					serror(81, tok.line);
				}
			}
			if (t == ',')
			{
				while (cnt > 0)
				{
					cnt--;
					del_token();
				}
				goto NEXT_WATCH;
			}
			if (t == '\r' || t == '\n')
			{
				rcp--;
			}
			else
			{
				serror(81, tok.line);
			}
		}
		else
		{
			serror(81, tok.line);
		}
	}
	else if (strcmp((char*)tok.name, "secret") == 0)
	{
		del_token();
		t = coneval();
		if (_ff)
			serror(62, tok.line);
	}
	else if (strcmp((char*)tok.name, "loadall") == 0)
	{
		del_token();
		if (RamBits == 16)
		{
			all_in_ram = 1;
		}
	}
	else if (strcmp((char*)tok.name, "bigram") == 0)
	{
		del_token();
		RamBits = 32;
		is_lava1 = 0;
		all_in_ram = 0;
	}
	else if (strcmp((char*)tok.name, "ram24") == 0)
	{
		del_token();
		RamBits = 24;
		is_lava1 = 0;
		all_in_ram = 0;
	}
	else if (strcmp((char*)tok.name, "width") == 0)
	{
		del_token();
		ScreenWidth = coneval() >> 4;
		if (ScreenWidth > 160 / 16)
			is_lava1 = 0;
		if (_ff)
			serror(62, tok.line);
	}
	else if (strcmp((char*)tok.name, "height") == 0)
	{
		del_token();
		ScreenHeight = coneval() >> 4;
		if (ScreenHeight > 80 / 16)
			is_lava1 = 0;
		if (_ff)
			serror(62, tok.line);
	}
	else if (strcmp((char*)tok.name, "color") == 0)
	{
		del_token();
		ColorBit = coneval();
		if (_ff)
			serror(62, tok.line);
	}
	else if (strcmp((char*)tok.name, "pen") == 0)
	{
		del_token();
		PenType = coneval();
		if (_ff)
			serror(62, tok.line);
	}
	else if (strcmp((char*)tok.name, "autoscreen") == 0)
	{
		del_token();
		AutoScreen = coneval();
		if (_ff)
			serror(62, tok.line);
	}
	else if (strcmp((char*)tok.name, "ifdef") == 0)
	{
		in_pre = 2;
		get_tokenv();
		in_pre = 1;
		if (tok.type != ID)
			serror(7, tok.line);
		del_token();
		del_token();
		if (find_con(tok.name) != -1)
		{
			cur_sif++;
			sif[cur_sif] = 0;
		}
		else
		{
			if (find_else())
			{
				cur_sif++;
				sif[cur_sif] = 1;
			}
		}
	}
	else if (strcmp((char*)tok.name, "ifndef") == 0)
	{
		in_pre = 2;
		get_tokenv();
		in_pre = 1;
		if (tok.type != ID)
			serror(7, tok.line);
		del_token();
		del_token();
		if (find_con(tok.name) == -1)
		{
			cur_sif++;
			sif[cur_sif] = 0;
		}
		else
		{
			if (find_else())
			{
				cur_sif++;
				sif[cur_sif] = 1;
			}
		}
	}
	else if (tok.name[0] == IF)
	{
		del_token();
		t = coneval();
		if (t)
		{
			cur_sif++;
			sif[cur_sif] = 0;
		}
		else
		{
			if (find_else())
			{
				cur_sif++;
				sif[cur_sif] = 1;
			}
		}
	}
	else if (tok.name[0] == ELSE)
	{
		del_token();
		if (cur_sif == 0 || sif[cur_sif])
			serror(64, tok.line);
		if (find_else())
			serror(64, tok.line);
		cur_sif--;
	}
	else if (strcmp((char*)tok.name, "endif") == 0)
	{
		del_token();
		if (cur_sif == 0)
			serror(64, tok.line);
		cur_sif--;
	}
	else if (strcmp((char*)tok.name, "line") == 0)
	{
		long new_line;
		is_include = 1;
		del_token();
		new_line = coneval() - 1;
		get_tokenv();
		if (tok.type == STRING)
		{
			/* Filename is only used by diagnostics; lc parses and drops it. */
		}
		else
			serror(7, tok.line);
		del_token();
		set_line(new_line);
		is_include = 0;
	}
	else if (strcmp((char*)tok.name, "encoding") == 0)
	{
		del_token();
		get_tokenv();
		if (tok.type != ID)
			serror(7, tok.line);
		if (strcmp((char*)tok.name, "utf8") == 0 || strcmp((char*)tok.name, "utf-8") == 0)
		{
			source_encoding = 1;
		}
		else if (strcmp((char*)tok.name, "gbk") == 0 || strcmp((char*)tok.name, "gb2312") == 0)
		{
			source_encoding = 0;
		}
		else
		{
			serror(7, tok.line);
		}
		del_token();
	}
	else
		serror(7, tok.line);
	in_pre = 0;
}
