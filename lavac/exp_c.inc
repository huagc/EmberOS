/*
 * let() stack tracking and type_change() conversion pass. Ported from exp.c.
 */

void let()
{
	long id_pad[16];
	long id[80];
	long i, s_top, t, st;

	if (total_sym > max_total_sym)
		max_total_sym = total_sym;

	s_top = 0;
	for (i = 0; i < 80; i++)
		id[i] = -1;
	for (i = 0; i < total_sym; i++)
	{
		t = TEMP[i].type;
		if (t == TK_PASS)
		{
			s_top--;
		}
		else if (t == TK_IcF || t == TK_FcI || t == TK_LcC || t == TK_LcI || t == TK_f0)
		{
			;
		}
		else if (t == CONCHAR || t == CONINT || t == CONLONG || t == LLONG)
		{
			id[s_top] = -1;
			s_top++;
			if (s_top >= 64)
				serror(10, tok.line);
		}
		else if (t == VCHAR || t == VINT || t == VLONG || t == LVCHAR || t == LVINT || t == LVLONG)
		{
			id[s_top] = i;
			s_top++;
			if (s_top >= 64)
				serror(10, tok.line);
		}
		else if (t == GCHAR || t == GINT || t == GLONG || t == LGCHAR || t == LGINT || t == LGLONG)
		{
			id[s_top - 1] = i + 1000;
		}
		else if (t == CONSTRING)
		{
			id[s_top] = i + 3000;
			s_top++;
			if (s_top >= 64)
				serror(10, tok.line);
		}
		else if (t == TK_sub || t == TK_subf || t == TK_not || t == TK_NOT || t == OFFSET || t == LOFFSET)
		{
			if (id[s_top - 1] >= 3000)
				serror(38, tok.line);
			id[s_top - 1] = -1;
		}
		else if (t == TK_CALL)
		{
			st = TEMP[i].val;
			if (RamBits == 16)
				s_top -= var[st].param[0] & 0xff;
			id[s_top] = -1;
			s_top++;
			if (s_top >= 64)
				serror(10, tok.line);
		}
		else if (t == TK_PTR)
		{
			if (id[s_top - 1] >= 3000)
				serror(38, tok.line);
			id[s_top - 1] = i + 2000;
		}
		else if (t == TK_IPTR)
		{
			if (id[s_top - 1] >= 3000)
				serror(38, tok.line);
			id[s_top - 1] = i + 2300;
		}
		else if (t == TK_LPTR)
		{
			if (id[s_top - 1] >= 3000)
				serror(38, tok.line);
			id[s_top - 1] = i + 2600;
		}
		else if (t == TK_inc || t == TK_dec || t == TK_INC || t == TK_DEC)
		{
			st = id[s_top - 1];
			if (st < 0)
				serror(44, tok.line);
			if (st < 1000)
			{
				if (RamBits > 16)
				{
					if (TEMP[st].type == VCHAR)
						TEMP[i].val = 1;
					else if (TEMP[st].type == VINT)
						TEMP[i].val = 2;
					else if (TEMP[st].type == VLONG)
						TEMP[i].val = 0;
					else if (TEMP[st].type == LVCHAR)
						TEMP[i].val = 0x81;
					else if (TEMP[st].type == LVINT)
						TEMP[i].val = 0x82;
					else if (TEMP[st].type == LVLONG)
						TEMP[i].val = 0x80;
					else
						serror(44, tok.line);
					if (TEMP[i].type == TK_inc)
						TEMP[i].val = TEMP[i].val | 0;
					else if (TEMP[i].type == TK_dec)
						TEMP[i].val = TEMP[i].val | 0x20;
					else if (TEMP[i].type == TK_INC)
						TEMP[i].val = TEMP[i].val | 0x40;
					else if (TEMP[i].type == TK_DEC)
						TEMP[i].val = TEMP[i].val | 0x60;
					TEMP[i].type = TK_IDX;
				}
				else
				{
					if (TEMP[st].type == VCHAR)
						TEMP[st].val = TEMP[st].val | 0x10000;
					else if (TEMP[st].type == VINT)
						TEMP[st].val = TEMP[st].val | 0x20000;
					else if (TEMP[st].type == VLONG)
						TEMP[st].val = TEMP[st].val | 0x40000;
					else if (TEMP[st].type == LVCHAR)
						TEMP[st].val = TEMP[st].val | 0x810000;
					else if (TEMP[st].type == LVINT)
						TEMP[st].val = TEMP[st].val | 0x820000;
					else if (TEMP[st].type == LVLONG)
						TEMP[st].val = TEMP[st].val | 0x840000;
					else
						serror(44, tok.line);
				}
				TEMP[st].type = CONLONG;
			}
			else if (st < 2000)
			{
				st = st - 1000;
				if (RamBits > 16)
				{
					if (TEMP[st].type == GCHAR)
						TEMP[i].val = 1;
					else if (TEMP[st].type == GINT)
						TEMP[i].val = 2;
					else if (TEMP[st].type == GLONG)
						TEMP[i].val = 0;
					else if (TEMP[st].type == LGCHAR)
						TEMP[i].val = 0x81;
					else if (TEMP[st].type == LGINT)
						TEMP[i].val = 0x82;
					else if (TEMP[st].type == LGLONG)
						TEMP[i].val = 0x80;
					if (TEMP[i].type == TK_inc)
						TEMP[i].val = TEMP[i].val | 0;
					else if (TEMP[i].type == TK_dec)
						TEMP[i].val = TEMP[i].val | 0x20;
					else if (TEMP[i].type == TK_INC)
						TEMP[i].val = TEMP[i].val | 0x40;
					else if (TEMP[i].type == TK_DEC)
						TEMP[i].val = TEMP[i].val | 0x60;
					TEMP[i].type = TK_IDX;
					TEMP[st].type = TK_AX;
				}
				else
				{
					if (TEMP[st].type == GCHAR)
						TEMP[st].type = ACHAR;
					else if (TEMP[st].type == GINT)
						TEMP[st].type = AINT;
					else if (TEMP[st].type == GLONG)
						TEMP[st].type = ALONG;
					else if (TEMP[st].type == LGCHAR)
						TEMP[st].type = LACHAR;
					else if (TEMP[st].type == LGINT)
						TEMP[st].type = LAINT;
					else if (TEMP[st].type == LGLONG)
						TEMP[st].type = LALONG;
				}
			}
			else if (st < 3000)
			{
				if (RamBits > 16)
				{
					if (st < 2300)
					{
						st = st - 2000;
						TEMP[i].val = 1;
					}
					else if (st < 2600)
					{
						st = st - 2300;
						TEMP[i].val = 2;
					}
					else
					{
						st = st - 2600;
						TEMP[i].val = 0;
					}
					if (TEMP[i].type == TK_inc)
						TEMP[i].val = TEMP[i].val | 0;
					else if (TEMP[i].type == TK_dec)
						TEMP[i].val = TEMP[i].val | 0x20;
					else if (TEMP[i].type == TK_INC)
						TEMP[i].val = TEMP[i].val | 0x40;
					else if (TEMP[i].type == TK_DEC)
						TEMP[i].val = TEMP[i].val | 0x60;
					TEMP[i].type = TK_IDX;
					TEMP[st].type = TK_NOP;
				}
				else
				{
					if (st < 2300)
					{
						st = st - 2000;
						TEMP[st].type = TK_CPTR;
					}
					else if (st < 2600)
					{
						st = st - 2300;
						TEMP[st].type = TK_CIPTR;
					}
					else
					{
						st = st - 2600;
						TEMP[st].type = TK_CLPTR;
					}
				}
			}
			else
				serror(8, tok.line);
		}
		else if (t == TK_pop)
		{
			s_top--;
		}
		else if (t == TK_LET)
		{
			s_top--;
			st = id[s_top - 1];
			id[s_top - 1] = -1;
			if (st < 0)
				serror(8, tok.line);
			if (st < 1000)
			{
				if (RamBits > 16)
				{
					if (TEMP[st].type == VCHAR)
						TEMP[i].val = 1;
					else if (TEMP[st].type == VINT)
						TEMP[i].val = 2;
					else if (TEMP[st].type == VLONG)
						TEMP[i].val = 0;
					else if (TEMP[st].type == LVCHAR)
						TEMP[i].val = 0x81;
					else if (TEMP[st].type == LVINT)
						TEMP[i].val = 0x82;
					else if (TEMP[st].type == LVLONG)
						TEMP[i].val = 0x80;
					TEMP[i].type = TK_LETX;
				}
				else
				{
					if (TEMP[st].type == VCHAR)
						TEMP[st].val = TEMP[st].val | 0x10000;
					else if (TEMP[st].type == VINT)
						TEMP[st].val = TEMP[st].val | 0x20000;
					else if (TEMP[st].type == VLONG)
						TEMP[st].val = TEMP[st].val | 0x40000;
					else if (TEMP[st].type == LVCHAR)
						TEMP[st].val = TEMP[st].val | 0x810000;
					else if (TEMP[st].type == LVINT)
						TEMP[st].val = TEMP[st].val | 0x820000;
					else if (TEMP[st].type == LVLONG)
						TEMP[st].val = TEMP[st].val | 0x840000;
				}
				TEMP[st].type = CONLONG;
			}
			else if (st < 2000)
			{
				st = st - 1000;
				if (RamBits > 16)
				{
					if (TEMP[st].type == GCHAR)
						TEMP[i].val = 1;
					else if (TEMP[st].type == GINT)
						TEMP[i].val = 2;
					else if (TEMP[st].type == GLONG)
						TEMP[i].val = 0;
					else if (TEMP[st].type == LGCHAR)
						TEMP[i].val = 0x81;
					else if (TEMP[st].type == LGINT)
						TEMP[i].val = 0x82;
					else if (TEMP[st].type == LGLONG)
						TEMP[i].val = 0x80;
					TEMP[i].type = TK_LETX;
					TEMP[st].type = TK_AX;
				}
				else
				{
					if (TEMP[st].type == GCHAR)
						TEMP[st].type = ACHAR;
					else if (TEMP[st].type == GINT)
						TEMP[st].type = AINT;
					else if (TEMP[st].type == GLONG)
						TEMP[st].type = ALONG;
					else if (TEMP[st].type == LGCHAR)
						TEMP[st].type = LACHAR;
					else if (TEMP[st].type == LGINT)
						TEMP[st].type = LAINT;
					else if (TEMP[st].type == LGLONG)
						TEMP[st].type = LALONG;
				}
			}
			else if (st < 3000)
			{
				if (RamBits > 16)
				{
					if (st < 2300)
					{
						st = st - 2000;
						TEMP[i].val = 1;
					}
					else if (st < 2600)
					{
						st = st - 2300;
						TEMP[i].val = 2;
					}
					else
					{
						st = st - 2600;
						TEMP[i].val = 0;
					}
					TEMP[i].type = TK_LETX;
					TEMP[st].type = TK_NOP;
				}
				else
				{
					if (st < 2300)
					{
						st = st - 2000;
						TEMP[st].type = TK_CPTR;
					}
					else if (st < 2600)
					{
						st = st - 2300;
						TEMP[st].type = TK_CIPTR;
					}
					else
					{
						st = st - 2600;
						TEMP[st].type = TK_CLPTR;
					}
				}
			}
			else
				serror(8, tok.line);
		}
		else if (t == TK_JMPE)
		{
			s_top--;
		}
		else if (t == TK_JMP)
		{
			s_top--;
		}
		else if (t == TK_JMPN)
		{
			;
		}
		else
		{
			if (t < TK_PUTCHAR)
			{
				if (id[s_top - 1] >= 3000)
					serror(38, tok.line);
				if (id[s_top - 2] >= 3000)
					serror(38, tok.line);
				s_top--;
				id[s_top - 1] = -1;
			}
			else
			{
				if (RamBits > 16)
				{
					if (t == TK_SYSTEM)
						t = 1;
					else if (t == TK_MATH)
						t = 1;
					else
						t = 0;
					s_top -= (t - 1);
				}
				else
				{
					if (t == TK_SYSTEM)
						t = osfnum[TEMP[i - 1].val] + 1;
					else if (t == TK_MATH)
						t = mathfnum[TEMP[i - 1].val] + 1;
					else
						t = sysfnum[t - TK_PUTCHAR];
					s_top -= (t - 1);
				}
				if (s_top >= 64)
					serror(10, tok.line);
				id[s_top - 1] = -1;
			}
		}
	}
}

void type_change()
{
	long id_pad[16];
	long id[80], f[80], c[80];
	long i, s_top, t;

	if (total_sym > max_total_sym)
		max_total_sym = total_sym;

sss:
	s_top = 0;
	for (i = 0; i < 80; i++)
	{
		id[i] = 0;
		f[i] = 0;
		c[i] = 0;
	}
	for (i = 0; i < total_sym; i++)
	{
		t = TEMP[i].type;
		if (t == CONCHAR || t == CONINT || t == CONLONG)
		{
			c[s_top] = 1;
			f[s_top] = 0;
			id[s_top] = i;
			s_top++;
		}
		else if (t == CONFLOAT)
		{
			c[s_top] = 1;
			f[s_top] = 1;
			id[s_top] = i;
			s_top++;
		}
		else if (t == VCHAR || t == VINT || t == VLONG || t == LVCHAR || t == LVINT || t == LVLONG || t == LLONG || t == CONSTRING)
		{
			c[s_top] = 0;
			f[s_top] = 0;
			id[s_top] = i;
			s_top++;
		}
		else if (t == VFLOAT || t == LVFLOAT)
		{
			c[s_top] = 0;
			f[s_top] = 1;
			id[s_top] = i;
			s_top++;
		}
		else if (t == GCHAR || t == GINT || t == GLONG || t == LGCHAR || t == LGINT || t == LGLONG || t == OFFSET || t == LOFFSET)
		{
			c[s_top - 1] = 0;
			f[s_top - 1] = 0;
			id[s_top - 1] = i;
		}
		else if (t == GFLOAT || t == LGFLOAT)
		{
			c[s_top - 1] = 0;
			f[s_top - 1] = 1;
			id[s_top - 1] = i;
		}
		else if (t == TK_ADD)
		{
			s_top--;
			if (c[s_top - 1] && c[s_top])
			{
				sym_cal(id[s_top - 1], id[s_top], i);
				goto sss;
			}
			else
			{
				c[s_top - 1] = 0;
				if (f[s_top - 1])
				{
					if (f[s_top])
						TEMP[i].type = TK_ADDff;
					else
						TEMP[i].type = TK_ADDf;
				}
				else if (f[s_top])
				{
					TEMP[i].type = TK_ADD0f;
					f[s_top - 1] = 1;
				}
			}
			id[s_top - 1] = i;
		}
		else if (t == TK_SUB)
		{
			s_top--;
			if (c[s_top - 1] && c[s_top])
			{
				sym_cal(id[s_top - 1], id[s_top], i);
				goto sss;
			}
			else
			{
				c[s_top - 1] = 0;
				if (f[s_top - 1])
				{
					if (f[s_top])
						TEMP[i].type = TK_SUBff;
					else
						TEMP[i].type = TK_SUBf;
				}
				else if (f[s_top])
				{
					TEMP[i].type = TK_SUB0f;
					f[s_top - 1] = 1;
				}
			}
			id[s_top - 1] = i;
		}
		else if (t == TK_MUL)
		{
			s_top--;
			if (c[s_top - 1] && c[s_top])
			{
				sym_cal(id[s_top - 1], id[s_top], i);
				goto sss;
			}
			else
			{
				c[s_top - 1] = 0;
				if (f[s_top - 1])
				{
					if (f[s_top])
						TEMP[i].type = TK_MULff;
					else
						TEMP[i].type = TK_MULf;
				}
				else if (f[s_top])
				{
					TEMP[i].type = TK_MUL0f;
					f[s_top - 1] = 1;
				}
			}
			id[s_top - 1] = i;
		}
		else if (t == TK_DIV)
		{
			s_top--;
			if (c[s_top - 1] && c[s_top])
			{
				sym_cal(id[s_top - 1], id[s_top], i);
				goto sss;
			}
			else
			{
				c[s_top - 1] = 0;
				if (f[s_top - 1])
				{
					if (f[s_top])
						TEMP[i].type = TK_DIVff;
					else
						TEMP[i].type = TK_DIVf;
				}
				else if (f[s_top])
				{
					TEMP[i].type = TK_DIV0f;
					f[s_top - 1] = 1;
				}
			}
			id[s_top - 1] = i;
		}
		else if (t == TK_MOD)
		{
			s_top--;
			if (f[s_top - 1] || f[s_top])
				serror(62, tok.line);
			if (c[s_top - 1] && c[s_top])
			{
				sym_cal(id[s_top - 1], id[s_top], i);
				goto sss;
			}
			else
			{
				c[s_top - 1] = 0;
			}
			id[s_top - 1] = i;
		}
		else if (t == TK_LS)
		{
			s_top--;
			if (c[s_top - 1] && c[s_top])
			{
				sym_cal(id[s_top - 1], id[s_top], i);
				goto sss;
			}
			else
			{
				c[s_top - 1] = 0;
				if (f[s_top - 1])
				{
					TEMP[i].type = TK_LSf;
					if (!f[s_top])
					{
						ins_sym(id[s_top] + 1, TK_IcF);
						goto sss;
					}
				}
				else if (f[s_top])
				{
					TEMP[i].type = TK_LSf;
					ins_sym(id[s_top - 1] + 1, TK_IcF);
					goto sss;
				}
			}
			f[s_top - 1] = 0;
			id[s_top - 1] = i;
		}
		else if (t == TK_GT)
		{
			s_top--;
			if (c[s_top - 1] && c[s_top])
			{
				sym_cal(id[s_top - 1], id[s_top], i);
				goto sss;
			}
			else
			{
				c[s_top - 1] = 0;
				if (f[s_top - 1])
				{
					TEMP[i].type = TK_GTf;
					if (!f[s_top])
					{
						ins_sym(id[s_top] + 1, TK_IcF);
						goto sss;
					}
				}
				else if (f[s_top])
				{
					TEMP[i].type = TK_GTf;
					ins_sym(id[s_top - 1] + 1, TK_IcF);
					goto sss;
				}
			}
			f[s_top - 1] = 0;
			id[s_top - 1] = i;
		}
		else if (t == TK_EQL)
		{
			s_top--;
			if (c[s_top - 1] && c[s_top])
			{
				sym_cal(id[s_top - 1], id[s_top], i);
				goto sss;
			}
			else
			{
				c[s_top - 1] = 0;
				if (f[s_top - 1])
				{
					TEMP[i].type = TK_EQLf;
					if (!f[s_top])
					{
						ins_sym(id[s_top] + 1, TK_IcF);
						goto sss;
					}
				}
				else if (f[s_top])
				{
					TEMP[i].type = TK_EQLf;
					ins_sym(id[s_top - 1] + 1, TK_IcF);
					goto sss;
				}
			}
			f[s_top - 1] = 0;
			id[s_top - 1] = i;
		}
		else if (t == TK_NEQ)
		{
			s_top--;
			if (c[s_top - 1] && c[s_top])
			{
				sym_cal(id[s_top - 1], id[s_top], i);
				goto sss;
			}
			else
			{
				c[s_top - 1] = 0;
				if (f[s_top - 1])
				{
					TEMP[i].type = TK_NEQf;
					if (!f[s_top])
					{
						ins_sym(id[s_top] + 1, TK_IcF);
						goto sss;
					}
				}
				else if (f[s_top])
				{
					TEMP[i].type = TK_NEQf;
					ins_sym(id[s_top - 1] + 1, TK_IcF);
					goto sss;
				}
			}
			f[s_top - 1] = 0;
			id[s_top - 1] = i;
		}
		else if (t == TK_LEQ)
		{
			s_top--;
			if (c[s_top - 1] && c[s_top])
			{
				sym_cal(id[s_top - 1], id[s_top], i);
				goto sss;
			}
			else
			{
				c[s_top - 1] = 0;
				if (f[s_top - 1])
				{
					TEMP[i].type = TK_LEQf;
					if (!f[s_top])
					{
						ins_sym(id[s_top] + 1, TK_IcF);
						goto sss;
					}
				}
				else if (f[s_top])
				{
					TEMP[i].type = TK_LEQf;
					ins_sym(id[s_top - 1] + 1, TK_IcF);
					goto sss;
				}
			}
			f[s_top - 1] = 0;
			id[s_top - 1] = i;
		}
		else if (t == TK_GEQ)
		{
			s_top--;
			if (c[s_top - 1] && c[s_top])
			{
				sym_cal(id[s_top - 1], id[s_top], i);
				goto sss;
			}
			else
			{
				c[s_top - 1] = 0;
				if (f[s_top - 1])
				{
					TEMP[i].type = TK_GEQf;
					if (!f[s_top])
					{
						ins_sym(id[s_top] + 1, TK_IcF);
						goto sss;
					}
				}
				else if (f[s_top])
				{
					TEMP[i].type = TK_GEQf;
					ins_sym(id[s_top - 1] + 1, TK_IcF);
					goto sss;
				}
			}
			f[s_top - 1] = 0;
			id[s_top - 1] = i;
		}
		else if (t == TK_AND || t == TK_OR)
		{
			s_top--;
			if (c[s_top - 1] && c[s_top])
			{
				sym_cal(id[s_top - 1], id[s_top], i);
				goto sss;
			}
			else
			{
				if (f[s_top - 1])
				{
					if (c[s_top - 1])
					{
						TEMP[id[s_top - 1]].type = CONLONG;
						if (TEMP[id[s_top - 1]].val == 0x80000000)
							TEMP[id[s_top - 1]].val = 0;
					}
					else
					{
						ins_sym(id[s_top - 1] + 1, TK_f0);
						goto sss;
					}
				}
				if (f[s_top])
				{
					if (c[s_top])
					{
						TEMP[id[s_top]].type = CONLONG;
						if (TEMP[id[s_top]].val == 0x80000000)
							TEMP[id[s_top]].val = 0;
					}
					else
					{
						ins_sym(id[s_top] + 1, TK_f0);
						goto sss;
					}
				}
				c[s_top - 1] = 0;
			}
			f[s_top - 1] = 0;
			id[s_top - 1] = i;
		}
		else if (t == TK_NOT)
		{
			if (c[s_top - 1])
			{
				sym_cal0(id[s_top - 1], i);
				goto sss;
			}
			else
			{
				if (f[s_top - 1])
				{
					ins_sym(id[s_top - 1] + 1, TK_f0);
					goto sss;
				}
			}
			f[s_top - 1] = 0;
			id[s_top - 1] = i;
		}
		else if (t == TK_LSHIFT || t == TK_RSHIFT || t == TK_and || t == TK_or || t == TK_xor)
		{
			s_top--;
			if (f[s_top - 1] || f[s_top])
				serror(62, tok.line);
			if (c[s_top - 1] && c[s_top])
			{
				sym_cal(id[s_top - 1], id[s_top], i);
				goto sss;
			}
			else
			{
				c[s_top - 1] = 0;
			}
			id[s_top - 1] = i;
		}
		else if (t == TK_not)
		{
			if (f[s_top - 1])
				serror(62, tok.line);
			if (c[s_top - 1])
			{
				sym_cal0(id[s_top - 1], i);
				goto sss;
			}
			id[s_top - 1] = i;
		}
		else if (t == TK_INC || t == TK_inc || t == TK_DEC || t == TK_dec)
		{
			if (f[s_top - 1])
				serror(62, tok.line);
			if (c[s_top - 1])
				serror(44, tok.line);
			id[s_top - 1] = i;
		}
		else if (t == TK_PTR || t == TK_IPTR || t == TK_LPTR)
		{
			if (f[s_top - 1])
				serror(62, tok.line);
			c[s_top - 1] = 0;
			id[s_top - 1] = i;
		}
		else if (t == TK_FPTR)
		{
			if (f[s_top - 1])
				serror(62, tok.line);
			c[s_top - 1] = 0;
			f[s_top - 1] = 1;
			id[s_top - 1] = i;
		}
		else if (t == TK_sub)
		{
			if (c[s_top - 1])
			{
				sym_cal0(id[s_top - 1], i);
				goto sss;
			}
			else
			{
				if (f[s_top - 1])
				{
					TEMP[i].type = TK_subf;
				}
			}
			id[s_top - 1] = i;
		}
		else if (t == TK_ADDff || t == TK_ADDf || t == TK_ADD0f ||
				 t == TK_SUBff || t == TK_SUBf || t == TK_SUB0f ||
				 t == TK_MULff || t == TK_MULf || t == TK_MUL0f ||
				 t == TK_DIVff || t == TK_DIVf || t == TK_DIV0f)
		{
			s_top--;
			c[s_top - 1] = 0;
			f[s_top - 1] = 1;
			id[s_top - 1] = i;
		}
		else if (t == TK_subf)
		{
			c[s_top - 1] = 0;
			f[s_top - 1] = 1;
			id[s_top - 1] = i;
		}
		else if (t == TK_LSf || t == TK_GTf || t == TK_EQLf || t == TK_NEQf || t == TK_LEQf || t == TK_GEQf)
		{
			s_top--;
			c[s_top - 1] = 0;
			f[s_top - 1] = 0;
			id[s_top - 1] = i;
		}
		else if (t == TK_f0)
		{
			c[s_top - 1] = 0;
			f[s_top - 1] = 0;
			id[s_top - 1] = i;
		}
		else if (t == TK_LET)
		{
			s_top--;
			if (c[s_top])
			{
				if (f[s_top - 1])
				{
					if (!f[s_top])
					{
						TEMP[id[s_top]].val = f2i((float)TEMP[id[s_top]].val);
					}
				}
				else if (f[s_top])
				{
					TEMP[id[s_top]].val = (long)i2f(TEMP[id[s_top]].val);
				}
			}
			else
			{
				if (f[s_top - 1])
				{
					if (!f[s_top])
					{
						ins_sym(id[s_top] + 1, TK_IcF);
						goto sss;
					}
				}
				else if (f[s_top])
				{
					ins_sym(id[s_top] + 1, TK_FcI);
					goto sss;
				}
			}
			c[s_top - 1] = 0;
			id[s_top - 1] = i;
		}
		else if (t == TK_IcF)
		{
			c[s_top - 1] = 0;
			f[s_top - 1] = 1;
			id[s_top - 1] = i;
		}
		else if (t == TK_FcI || t == TK_LcC || t == TK_LcI)
		{
			c[s_top - 1] = 0;
			f[s_top - 1] = 0;
			id[s_top - 1] = i;
		}
		else if (t == TK_CALL)
		{
			t = TEMP[i].val;
			s_top -= (var[t].param[0] & 0xff) - 1;
			c[s_top - 1] = 0;
			if (var[t].type == VFLOAT)
				f[s_top - 1] = 1;
			else
				f[s_top - 1] = 0;
			id[s_top - 1] = i;
		}
		else if (t == T_FLOAT)
		{
			if (f[s_top - 1])
			{
				symdel(i);
				goto sss;
			}
			else if (c[s_top - 1])
			{
				TEMP[id[s_top - 1]].val = f2i((float)TEMP[id[s_top - 1]].val);
				symdel(i);
				goto sss;
			}
			else
			{
				TEMP[i].type = TK_IcF;
				f[s_top - 1] = 1;
			}
			id[s_top - 1] = i;
		}
		else if (t == T_LONG)
		{
			if (!f[s_top - 1])
			{
				symdel(i);
				goto sss;
			}
			else if (c[s_top - 1])
			{
				TEMP[id[s_top - 1]].val = (long)i2f(TEMP[id[s_top - 1]].val);
				symdel(i);
				goto sss;
			}
			else
			{
				TEMP[i].type = TK_FcI;
				f[s_top - 1] = 0;
			}
			id[s_top - 1] = i;
		}
		else if (t == T_CHAR)
		{
			if (!f[s_top - 1])
			{
				if (USE_YH && i > 0)
				{
					if (TEMP[i - 1].type == CONCHAR ||
						((TEMP[i - 1].type == CONINT || TEMP[i - 1].type == CONLONG) && (TEMP[i - 1].val >= 0 && TEMP[i - 1].val <= 255)))
					{
						symdel(i);
						goto sss;
					}
				}
				TEMP[i].type = TK_LcC;
			}
			else if (c[s_top - 1])
			{
				TEMP[id[s_top - 1]].val = ((long)i2f(TEMP[id[s_top - 1]].val)) & 0xff;
				symdel(i);
				goto sss;
			}
			else
			{
				TEMP[i].type = TK_FcI;
				f[s_top - 1] = 0;
				ins_sym(i + 1, TK_LcC);
				goto sss;
			}
			id[s_top - 1] = i;
		}
		else if (t == T_INT)
		{
			if (!f[s_top - 1])
			{
				TEMP[i].type = TK_LcI;
			}
			else if (c[s_top - 1])
			{
				TEMP[id[s_top - 1]].val = ((long)i2f(TEMP[id[s_top - 1]].val)) & 0xffff;
				if (TEMP[id[s_top - 1]].val & 0x8000)
					TEMP[id[s_top - 1]].val = TEMP[id[s_top - 1]].val | 0xffff0000;
				symdel(i);
				goto sss;
			}
			else
			{
				TEMP[i].type = TK_FcI;
				f[s_top - 1] = 0;
				ins_sym(i + 1, TK_LcI);
				goto sss;
			}
			id[s_top - 1] = i;
		}
		else if (t >= TK_PUTCHAR)
		{
			if (t == TK_SYSTEM)
				t = osfnum[TEMP[i - 1].val] + 1;
			else if (t == TK_MATH)
				t = mathfnum[TEMP[i - 1].val] + 1;
			else
				t = sysfnum[t - TK_PUTCHAR];
			s_top -= (t - 1);
			c[s_top - 1] = 0;
			if (TEMP[i].type == TK_MATH)
				f[s_top - 1] = 1;
			else
				f[s_top - 1] = 0;
			id[s_top - 1] = i;
		}
	}

	for (i = 0; i < total_sym; i++)
	{
		if (TEMP[i].type == CONFLOAT)
			TEMP[i].type = CONLONG;
		else if (TEMP[i].type == VFLOAT)
			TEMP[i].type = VLONG;
		else if (TEMP[i].type == LVFLOAT)
			TEMP[i].type = LVLONG;
		else if (TEMP[i].type == GFLOAT)
			TEMP[i].type = GLONG;
		else if (TEMP[i].type == LGFLOAT)
			TEMP[i].type = LGLONG;
		else if (TEMP[i].type == TK_FPTR)
			TEMP[i].type = TK_LPTR;
	}
}
