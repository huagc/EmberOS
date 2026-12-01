/*
 * Symbol-stream optimisation: jianhua (peepholes), jiasu (quick ops),
 * let (stack tracking) and constant folding. Ported from lc's exp.c.
 */

void symdel(long x)
{
	long i;

	for (i = x + 1; i < total_sym; i++)
		temp_copy(i - 1, i);
	total_sym--;
}

void jianhua()
{
	long i, t;
	long tmp_opt;

	for (;;)
	{
		for (i = 0; i < total_sym; i++)
		{
			t = 0;
			if (TEMP[i].type == TK_NOP)
			{
				symdel(i);
				t = 1;
			}
			else if (TEMP[i].type == GCHAR || TEMP[i].type == GINT || TEMP[i].type == GLONG)
			{
				if (TEMP[i - 1].type <= CONLONG)
				{
					TEMP[i].val += TEMP[i - 1].val;
					TEMP[i].type -= GCHAR - VCHAR;
					symdel(i - 1);
					t = 1;
				}
				else if (USE_YH && TEMP[i - 1].type == TK_ADD && (TEMP[i - 2].type == LVLONG || TEMP[i - 2].type == VLONG) && TEMP[i - 3].type <= CONLONG)
				{
					tmp_opt = TEMP[i].val + TEMP[i - 3].val;
					if (tmp_opt >= -32768 && tmp_opt <= 32767 || RamBits > 16)
					{
						TEMP[i].val = tmp_opt;
						symdel(i - 3);
						symdel(i - 2);
						t = 1;
					}
				}
				else if (USE_YH && TEMP[i - 1].type == TK_ADD && (TEMP[i - 2].type == LVINT || TEMP[i - 2].type == VINT) && TEMP[i - 3].type <= CONLONG)
				{
					tmp_opt = TEMP[i].val + TEMP[i - 3].val;
					if (tmp_opt >= -32768 && tmp_opt <= 32767 || RamBits > 16)
					{
						TEMP[i].val = tmp_opt;
						symdel(i - 3);
						symdel(i - 2);
						t = 1;
					}
				}
				else if (USE_YH && TEMP[i - 1].type == TK_QADD)
				{
					tmp_opt = TEMP[i].val + TEMP[i - 1].val;
					if (tmp_opt >= -32768 && tmp_opt <= 32767 || RamBits > 16)
					{
						TEMP[i].val = tmp_opt;
						symdel(i - 1);
						t = 1;
					}
				}
			}
			else if (TEMP[i].type == TK_AX)
			{
				if (TEMP[i - 1].type <= CONLONG)
				{
					TEMP[i].val += TEMP[i - 1].val;
					TEMP[i].type = CONLONG;
					symdel(i - 1);
					t = 1;
				}
			}
			else if (TEMP[i].type == ACHAR)
			{
				if (TEMP[i - 1].type <= CONLONG)
				{
					TEMP[i].val += TEMP[i - 1].val;
					if (RamBits > 16)
						TEMP[i].val = (TEMP[i].val & 0xffffff) | 0x1000000;
					else
						TEMP[i].val = (TEMP[i].val & 0xffff) | 0x10000;
					TEMP[i].type = CONLONG;
					symdel(i - 1);
					t = 1;
				}
			}
			else if (TEMP[i].type == AINT)
			{
				if (TEMP[i - 1].type <= CONLONG)
				{
					TEMP[i].val += TEMP[i - 1].val;
					if (RamBits > 16)
						TEMP[i].val = (TEMP[i].val & 0xffffff) | 0x2000000;
					else
						TEMP[i].val = (TEMP[i].val & 0xffff) | 0x20000;
					TEMP[i].type = CONLONG;
					symdel(i - 1);
					t = 1;
				}
				else if (USE_YH && TEMP[i - 1].type == TK_ADD && (TEMP[i - 2].type == LVINT || TEMP[i - 2].type == VINT) && TEMP[i - 3].type <= CONLONG)
				{
					tmp_opt = TEMP[i].val + TEMP[i - 3].val;
					if (tmp_opt >= -32768 && tmp_opt <= 32767 || RamBits > 16)
					{
						TEMP[i].val = tmp_opt;
						symdel(i - 3);
						symdel(i - 2);
						t = 1;
					}
				}
				else if (USE_YH && TEMP[i - 1].type == TK_QADD)
				{
					tmp_opt = TEMP[i].val + TEMP[i - 1].val;
					if (tmp_opt >= -32768 && tmp_opt <= 32767 || RamBits > 16)
					{
						TEMP[i].val = tmp_opt;
						symdel(i - 1);
						t = 1;
					}
				}
			}
			else if (TEMP[i].type == ALONG)
			{
				if (TEMP[i - 1].type <= CONLONG)
				{
					TEMP[i].val += TEMP[i - 1].val;
					if (RamBits > 16)
						TEMP[i].val = (TEMP[i].val & 0xffffff) | 0x4000000;
					else
						TEMP[i].val = (TEMP[i].val & 0xffff) | 0x40000;
					TEMP[i].type = CONLONG;
					symdel(i - 1);
					t = 1;
				}
				else if (USE_YH && TEMP[i - 1].type == TK_ADD && (TEMP[i - 2].type == LVINT || TEMP[i - 2].type == VINT) && TEMP[i - 3].type <= CONLONG)
				{
					tmp_opt = TEMP[i].val + TEMP[i - 3].val;
					if (tmp_opt >= -32768 && tmp_opt <= 32767 || RamBits > 16)
					{
						TEMP[i].val = tmp_opt;
						symdel(i - 3);
						symdel(i - 2);
						t = 1;
					}
				}
				else if (USE_YH && TEMP[i - 1].type == TK_QADD)
				{
					tmp_opt = TEMP[i].val + TEMP[i - 1].val;
					if (tmp_opt >= -32768 && tmp_opt <= 32767 || RamBits > 16)
					{
						TEMP[i].val = tmp_opt;
						symdel(i - 1);
						t = 1;
					}
				}
			}
			else if (TEMP[i].type == LGCHAR || TEMP[i].type == LGINT || TEMP[i].type == LGLONG)
			{
				if (TEMP[i - 1].type <= CONLONG)
				{
					TEMP[i].val += TEMP[i - 1].val;
					TEMP[i].type -= LGCHAR - LVCHAR;
					symdel(i - 1);
					t = 1;
				}
			}
			else if (TEMP[i].type == LACHAR)
			{
				if (TEMP[i - 1].type <= CONLONG)
				{
					TEMP[i].val += TEMP[i - 1].val;
					if (RamBits > 16)
						TEMP[i].val = (TEMP[i].val & 0xffffff) | 0x81000000;
					else
						TEMP[i].val = (TEMP[i].val & 0xffff) | 0x810000;
					TEMP[i].type = CONLONG;
					symdel(i - 1);
					t = 1;
				}
				else if (USE_YH && TEMP[i - 1].type == TK_ADD && (TEMP[i - 2].type == LVINT || TEMP[i - 2].type == VINT) && TEMP[i - 3].type <= CONLONG)
				{
					tmp_opt = TEMP[i].val + TEMP[i - 3].val;
					if (tmp_opt >= -32768 && tmp_opt <= 32767 || RamBits > 16)
					{
						TEMP[i].val = tmp_opt;
						symdel(i - 3);
						symdel(i - 2);
						t = 1;
					}
				}
				else if (USE_YH && TEMP[i - 1].type == TK_QADD)
				{
					tmp_opt = TEMP[i].val + TEMP[i - 1].val;
					if (tmp_opt >= -32768 && tmp_opt <= 32767 || RamBits > 16)
					{
						TEMP[i].val = tmp_opt;
						symdel(i - 1);
						t = 1;
					}
				}
			}
			else if (TEMP[i].type == LAINT)
			{
				if (TEMP[i - 1].type <= CONLONG)
				{
					TEMP[i].val += TEMP[i - 1].val;
					if (RamBits > 16)
						TEMP[i].val = (TEMP[i].val & 0xffffff) | 0x82000000;
					else
						TEMP[i].val = (TEMP[i].val & 0xffff) | 0x820000;
					TEMP[i].type = CONLONG;
					symdel(i - 1);
					t = 1;
				}
				else if (USE_YH && TEMP[i - 1].type == TK_ADD && (TEMP[i - 2].type == LVINT || TEMP[i - 2].type == VINT) && TEMP[i - 3].type <= CONLONG)
				{
					tmp_opt = TEMP[i].val + TEMP[i - 3].val;
					if (tmp_opt >= -32768 && tmp_opt <= 32767 || RamBits > 16)
					{
						TEMP[i].val = tmp_opt;
						symdel(i - 3);
						symdel(i - 2);
						t = 1;
					}
				}
				else if (USE_YH && TEMP[i - 1].type == TK_QADD)
				{
					tmp_opt = TEMP[i].val + TEMP[i - 1].val;
					if (tmp_opt >= -32768 && tmp_opt <= 32767 || RamBits > 16)
					{
						TEMP[i].val = tmp_opt;
						symdel(i - 1);
						t = 1;
					}
				}
			}
			else if (TEMP[i].type == LALONG)
			{
				if (TEMP[i - 1].type <= CONLONG)
				{
					TEMP[i].val += TEMP[i - 1].val;
					if (RamBits > 16)
						TEMP[i].val = (TEMP[i].val & 0xffffff) | 0x84000000;
					else
						TEMP[i].val = (TEMP[i].val & 0xffff) | 0x840000;
					TEMP[i].type = CONLONG;
					symdel(i - 1);
					t = 1;
				}
				else if (USE_YH && TEMP[i - 1].type == TK_ADD && (TEMP[i - 2].type == LVINT || TEMP[i - 2].type == VINT) && TEMP[i - 3].type <= CONLONG)
				{
					tmp_opt = TEMP[i].val + TEMP[i - 3].val;
					if (tmp_opt >= -32768 && tmp_opt <= 32767 || RamBits > 16)
					{
						TEMP[i].val = tmp_opt;
						symdel(i - 3);
						symdel(i - 2);
						t = 1;
					}
				}
				else if (USE_YH && TEMP[i - 1].type == TK_QADD)
				{
					tmp_opt = TEMP[i].val + TEMP[i - 1].val;
					if (tmp_opt >= -32768 && tmp_opt <= 32767 || RamBits > 16)
					{
						TEMP[i].val = tmp_opt;
						symdel(i - 1);
						t = 1;
					}
				}
			}
			else if (TEMP[i].type == TK_LSHIFT)
			{
				if (TEMP[i - 1].type <= CONLONG && TEMP[i - 2].type <= CONLONG)
				{
					TEMP[i - 2].val = TEMP[i - 2].val << TEMP[i - 1].val;
					symdel(i - 1);
					symdel(i - 1);
					t = 1;
				}
			}
			else if (TEMP[i].type == OFFSET)
			{
				if (TEMP[i - 1].type <= CONLONG)
				{
					TEMP[i - 1].val += TEMP[i].val;
					symdel(i);
					t = 1;
				}
			}
			else if (TEMP[i].type == LOFFSET)
			{
				if (TEMP[i - 1].type <= CONLONG)
				{
					TEMP[i - 1].val += TEMP[i].val;
					TEMP[i - 1].type = LLONG;
					symdel(i);
					t = 1;
				}
			}
			else if (TEMP[i].type == TK_sub)
			{
				if (TEMP[i - 1].type <= CONLONG)
				{
					TEMP[i - 1].val = 0 - TEMP[i - 1].val;
					symdel(i);
					t = 1;
				}
			}
			else if (TEMP[i].type == TK_ADD)
			{
				if (TEMP[i - 1].type <= CONLONG && TEMP[i - 2].type <= CONLONG)
				{
					TEMP[i - 2].val += TEMP[i - 1].val;
					symdel(i - 1);
					symdel(i - 1);
					t = 1;
				}
				else if (USE_YH && TEMP[i - 1].type <= CONLONG && TEMP[i - 2].type == LLONG)
				{
					TEMP[i - 2].val += TEMP[i - 1].val;
					symdel(i - 1);
					symdel(i - 1);
					t = 1;
				}
			}
			else if (TEMP[i].type == TK_SUB)
			{
				if (TEMP[i - 1].type <= CONLONG && TEMP[i - 2].type <= CONLONG)
				{
					TEMP[i - 2].val -= TEMP[i - 1].val;
					symdel(i - 1);
					symdel(i - 1);
					t = 1;
				}
				else if (USE_YH && TEMP[i - 1].type <= CONLONG && TEMP[i - 2].type == LLONG)
				{
					TEMP[i - 2].val -= TEMP[i - 1].val;
					symdel(i - 1);
					symdel(i - 1);
					t = 1;
				}
			}
			else if (TEMP[i].type == TK_QADD)
			{
				if (USE_YH && TEMP[i - 1].type == TK_QADD)
				{
					tmp_opt = TEMP[i].val + TEMP[i - 1].val;
					if (tmp_opt >= -32768 && tmp_opt <= 32767)
					{
						TEMP[i].val += TEMP[i - 1].val;
						symdel(i - 1);
						t = 1;
					}
				}
				else if (USE_YH && TEMP[i - 1].type == TK_QSUB)
				{
					tmp_opt = TEMP[i].val - TEMP[i - 1].val;
					if (tmp_opt >= -32768 && tmp_opt <= 32767)
					{
						TEMP[i].val -= TEMP[i - 1].val;
						symdel(i - 1);
						t = 1;
					}
				}
				else if (USE_YH && TEMP[i].val == 0)
				{
					symdel(i);
					t = 1;
				}
			}
			else if (TEMP[i].type == TK_QSUB)
			{
				if (USE_YH && TEMP[i - 1].type == TK_QADD)
				{
					tmp_opt = TEMP[i - 1].val - TEMP[i].val;
					if (tmp_opt >= -32768 && tmp_opt <= 32767)
					{
						TEMP[i - 1].val -= TEMP[i].val;
						symdel(i);
						t = 1;
					}
				}
				else if (USE_YH && TEMP[i - 1].type == TK_QSUB)
				{
					tmp_opt = TEMP[i - 1].val + TEMP[i].val;
					if (tmp_opt >= -32768 && tmp_opt <= 32767)
					{
						TEMP[i - 1].val += TEMP[i].val;
						symdel(i);
						t = 1;
					}
				}
				else if (USE_YH && TEMP[i].val == 0)
				{
					symdel(i);
					t = 1;
				}
			}
			else if (TEMP[i].type == TK_QMUL)
			{
				if (USE_YH && TEMP[i - 1].type == TK_QMUL)
				{
					tmp_opt = TEMP[i - 1].val * TEMP[i].val;
					if (tmp_opt >= -32768 && tmp_opt <= 32767)
					{
						TEMP[i - 1].val *= TEMP[i].val;
						symdel(i);
						t = 1;
					}
				}
				else if (USE_YH && TEMP[i].val == 1)
				{
					symdel(i);
					t = 1;
				}
			}
			else if (TEMP[i].type == TK_QDIV)
			{
				if (USE_YH && TEMP[i].val == 0)
				{
					serror(11, tok.line);
				}
				else if (USE_YH && TEMP[i].val == 1)
				{
					symdel(i);
					t = 1;
				}
				else if (USE_YH && TEMP[i - 1].type == TK_QMUL)
				{
					if (TEMP[i - 1].val >= TEMP[i].val)
					{
						tmp_opt = TEMP[i - 1].val / TEMP[i].val;
						if (TEMP[i - 1].val == TEMP[i].val * tmp_opt && tmp_opt >= -32768 && tmp_opt <= 32767)
						{
							TEMP[i - 1].val = tmp_opt;
							symdel(i);
							t = 1;
						}
					}
					else
					{
						tmp_opt = TEMP[i].val / TEMP[i - 1].val;
						if (TEMP[i].val == TEMP[i - 1].val * tmp_opt && tmp_opt >= -32768 && tmp_opt <= 32767)
						{
							TEMP[i].val = tmp_opt;
							symdel(i - 1);
							t = 1;
						}
					}
				}
				else if (USE_YH && TEMP[i - 1].type == TK_QDIV)
				{
					tmp_opt = TEMP[i - 1].val * TEMP[i].val;
					if (tmp_opt >= -32768 && tmp_opt <= 32767)
					{
						TEMP[i - 1].val = tmp_opt;
						symdel(i);
						t = 1;
					}
				}
			}
			else if (TEMP[i].type == TK_MUL)
			{
				if (TEMP[i - 1].type <= CONLONG && TEMP[i - 2].type <= CONLONG)
				{
					TEMP[i - 2].val *= TEMP[i - 1].val;
					symdel(i - 1);
					symdel(i - 1);
					t = 1;
				}
				else if (USE_YH && (TEMP[i - 1].type <= VLONG || (TEMP[i - 1].type >= LVCHAR && TEMP[i - 1].type <= LVLONG)) && TEMP[i - 2].type <= CONLONG && TEMP[i - 2].val == 0)
				{
					symdel(i - 1);
					symdel(i - 1);
					t = 1;
				}
				else if (USE_YH && (TEMP[i - 2].type <= VLONG || (TEMP[i - 2].type >= LVCHAR && TEMP[i - 2].type <= LVLONG)) && TEMP[i - 1].type <= CONLONG && TEMP[i - 1].val == 0)
				{
					TEMP[i - 2].type = CONLONG;
					TEMP[i - 2].val = 0;
					symdel(i - 1);
					symdel(i - 1);
					t = 1;
				}
			}
			else if (TEMP[i].type == TK_DIV)
			{
				if (TEMP[i - 1].type <= CONLONG && TEMP[i - 2].type <= CONLONG)
				{
					if (TEMP[i - 1].val == 0)
						serror(11, tok.line);
					TEMP[i - 2].val /= TEMP[i - 1].val;
					symdel(i - 1);
					symdel(i - 1);
					t = 1;
				}
				else if (USE_YH && (TEMP[i - 1].type <= VLONG || (TEMP[i - 1].type >= LVCHAR && TEMP[i - 1].type <= LVLONG)) && TEMP[i - 2].type <= CONLONG && TEMP[i - 2].val == 0)
				{
					symdel(i - 1);
					symdel(i - 1);
					t = 1;
				}
			}
			else if (TEMP[i].type == TK_MOD)
			{
				if (TEMP[i - 1].type <= CONLONG && TEMP[i - 2].type <= CONLONG)
				{
					if (TEMP[i - 1].val == 0)
						serror(11, tok.line);
					TEMP[i - 2].val %= TEMP[i - 1].val;
					symdel(i - 1);
					symdel(i - 1);
					t = 1;
				}
				else if (USE_YH && (TEMP[i - 1].type <= VLONG || (TEMP[i - 1].type >= LVCHAR && TEMP[i - 1].type <= LVLONG)) && TEMP[i - 2].type <= CONLONG && TEMP[i - 2].val == 0)
				{
					symdel(i - 1);
					symdel(i - 1);
					t = 1;
				}
			}
			if (t)
			{
				i = 0;
				break;
			}
		}
		if (i)
			break;
	}
}

void jiasu()
{
	long i, t;

	for (;;)
	{
		for (i = 0; i < total_sym; i++)
		{
			t = 0;
			if (TEMP[i].type == TK_ADD)
			{
				if (TEMP[i - 1].type <= CONLONG)
				{
					if (TEMP[i - 1].val < 32768 && TEMP[i - 1].val >= -32768)
					{
						TEMP[i - 1].type = TK_QADD;
						symdel(i);
						t = 1;
					}
				}
			}
			else if (TEMP[i].type == TK_SUB)
			{
				if (TEMP[i - 1].type <= CONLONG)
				{
					if (TEMP[i - 1].val < 32768 && TEMP[i - 1].val >= -32768)
					{
						TEMP[i - 1].type = TK_QSUB;
						symdel(i);
						t = 1;
					}
				}
			}
			else if (TEMP[i].type == TK_MUL)
			{
				if (TEMP[i - 1].type <= CONLONG)
				{
					if (TEMP[i - 1].val < 32768 && TEMP[i - 1].val >= -32768)
					{
						TEMP[i - 1].type = TK_QMUL;
						symdel(i);
						t = 1;
					}
				}
			}
			else if (TEMP[i].type == TK_DIV)
			{
				if (TEMP[i - 1].type <= CONLONG)
				{
					if (TEMP[i - 1].val < 32768 && TEMP[i - 1].val >= -32768)
					{
						if (TEMP[i - 1].val == 0)
							serror(11, tok.line);
						TEMP[i - 1].type = TK_QDIV;
						symdel(i);
						t = 1;
					}
				}
			}
			else if (TEMP[i].type == TK_MOD)
			{
				if (TEMP[i - 1].type <= CONLONG)
				{
					if (TEMP[i - 1].val < 32768 && TEMP[i - 1].val >= -32768)
					{
						if (TEMP[i - 1].val == 0)
							serror(11, tok.line);
						TEMP[i - 1].type = TK_QMOD;
						symdel(i);
						t = 1;
					}
				}
			}
			else if (TEMP[i].type == TK_LSHIFT)
			{
				if (TEMP[i - 1].type <= CONLONG)
				{
					if (TEMP[i - 1].val < 32768 && TEMP[i - 1].val >= -32768)
					{
						TEMP[i - 1].type = TK_QLSHIFT;
						symdel(i);
						t = 1;
					}
				}
			}
			else if (TEMP[i].type == TK_RSHIFT)
			{
				if (TEMP[i - 1].type <= CONLONG)
				{
					if (TEMP[i - 1].val < 32768 && TEMP[i - 1].val >= -32768)
					{
						TEMP[i - 1].type = TK_QRSHIFT;
						symdel(i);
						t = 1;
					}
				}
			}
			else if (TEMP[i].type == TK_EQL)
			{
				if (TEMP[i - 1].type <= CONLONG)
				{
					if (TEMP[i - 1].val < 32768 && TEMP[i - 1].val >= -32768)
					{
						TEMP[i - 1].type = TK_QEQU;
						symdel(i);
						t = 1;
					}
				}
			}
			else if (TEMP[i].type == TK_NEQ)
			{
				if (TEMP[i - 1].type <= CONLONG)
				{
					if (TEMP[i - 1].val < 32768 && TEMP[i - 1].val >= -32768)
					{
						TEMP[i - 1].type = TK_QNEQ;
						symdel(i);
						t = 1;
					}
				}
			}
			else if (TEMP[i].type == TK_GT)
			{
				if (TEMP[i - 1].type <= CONLONG)
				{
					if (TEMP[i - 1].val < 32768 && TEMP[i - 1].val >= -32768)
					{
						TEMP[i - 1].type = TK_QGREAT;
						symdel(i);
						t = 1;
					}
				}
			}
			else if (TEMP[i].type == TK_LS)
			{
				if (TEMP[i - 1].type <= CONLONG)
				{
					if (TEMP[i - 1].val < 32768 && TEMP[i - 1].val >= -32768)
					{
						TEMP[i - 1].type = TK_QLESS;
						symdel(i);
						t = 1;
					}
				}
			}
			else if (TEMP[i].type == TK_GEQ)
			{
				if (TEMP[i - 1].type <= CONLONG)
				{
					if (TEMP[i - 1].val < 32768 && TEMP[i - 1].val >= -32768)
					{
						TEMP[i - 1].type = TK_QGE;
						symdel(i);
						t = 1;
					}
				}
			}
			else if (TEMP[i].type == TK_LEQ)
			{
				if (TEMP[i - 1].type <= CONLONG)
				{
					if (TEMP[i - 1].val < 32768 && TEMP[i - 1].val >= -32768)
					{
						TEMP[i - 1].type = TK_QLE;
						symdel(i);
						t = 1;
					}
				}
			}
			if (t)
			{
				i = 0;
				break;
			}
		}
		if (i)
			break;
	}
}

void ins_sym(long id, long sym)
{
	long i;

	if (total_sym > max_total_sym)
		max_total_sym = total_sym;

	for (i = total_sym - 1; i >= id; i--)
		temp_copy(i + 1, i);
	TEMP[id].type = sym;
	total_sym++;
}

void sym_cal(long a, long b, long c)
{
	float x, y, tf;
	long xx, yy;
	long f;

	if (total_sym > max_total_sym)
		max_total_sym = total_sym;

	if (b != a + 1 || c != b + 1)
		return;
	f = 1;
	if (TEMP[a].type == CONFLOAT)
	{
		x = i2f(TEMP[a].val);
		if (TEMP[b].type == CONFLOAT)
			y = i2f(TEMP[b].val);
		else
			y = (float)TEMP[b].val;
	}
	else
	{
		if (TEMP[b].type == CONFLOAT)
		{
			x = (float)TEMP[a].val;
			y = i2f(TEMP[b].val);
		}
		else
		{
			f = 0;
			xx = TEMP[a].val;
			yy = TEMP[b].val;
		}
	}
	if (TEMP[c].type == TK_ADD)
	{
		if (f)
		{
			tf = x + y;
			TEMP[a].val = f2i(tf);
		}
		else
			TEMP[a].val = xx + yy;
	}
	else if (TEMP[c].type == TK_SUB)
	{
		if (f)
		{
			tf = x - y;
			TEMP[a].val = f2i(tf);
		}
		else
			TEMP[a].val = xx - yy;
	}
	else if (TEMP[c].type == TK_MUL)
	{
		if (f)
		{
			tf = x * y;
			TEMP[a].val = f2i(tf);
		}
		else
			TEMP[a].val = xx * yy;
	}
	else if (TEMP[c].type == TK_DIV)
	{
		if (f)
		{
			if (y == 0)
				serror(11, tok.line);
			tf = x / y;
			TEMP[a].val = f2i(tf);
		}
		else
		{
			if (yy == 0)
				serror(11, tok.line);
			TEMP[a].val = xx / yy;
		}
	}
	else if (TEMP[c].type == TK_MOD)
	{
		if (yy == 0)
			serror(11, tok.line);
		TEMP[a].val = xx % yy;
	}
	else if (TEMP[c].type == TK_LSHIFT)
	{
		if (yy < 0)
			TEMP[a].val = 0;
		else
			TEMP[a].val = fold_lshift(xx, yy);
	}
	else if (TEMP[c].type == TK_RSHIFT)
	{
		if (yy < 0)
			TEMP[a].val = 0;
		else
			TEMP[a].val = fold_rshift(xx, yy);
	}
	else if (TEMP[c].type == TK_and)
	{
		TEMP[a].val = xx & yy;
	}
	else if (TEMP[c].type == TK_or)
	{
		TEMP[a].val = xx | yy;
	}
	else if (TEMP[c].type == TK_xor)
	{
		TEMP[a].val = xx ^ yy;
	}
	else if (TEMP[c].type == TK_LS)
	{
		if (f)
		{
			if (x < y)
				TEMP[a].val = LTRUE;
			else
				TEMP[a].val = LFALSE;
		}
		else
		{
			if (xx < yy)
				TEMP[a].val = LTRUE;
			else
				TEMP[a].val = LFALSE;
		}
		TEMP[a].type = CONLONG;
		f = 0;
	}
	else if (TEMP[c].type == TK_GT)
	{
		if (f)
		{
			if (x > y)
				TEMP[a].val = LTRUE;
			else
				TEMP[a].val = LFALSE;
		}
		else
		{
			if (xx > yy)
				TEMP[a].val = LTRUE;
			else
				TEMP[a].val = LFALSE;
		}
		TEMP[a].type = CONLONG;
		f = 0;
	}
	else if (TEMP[c].type == TK_EQL)
	{
		if (f)
		{
			if (x == y)
				TEMP[a].val = LTRUE;
			else
				TEMP[a].val = LFALSE;
		}
		else
		{
			if (xx == yy)
				TEMP[a].val = LTRUE;
			else
				TEMP[a].val = LFALSE;
		}
		TEMP[a].type = CONLONG;
		f = 0;
	}
	else if (TEMP[c].type == TK_NEQ)
	{
		if (f)
		{
			if (x != y)
				TEMP[a].val = LTRUE;
			else
				TEMP[a].val = LFALSE;
		}
		else
		{
			if (xx != yy)
				TEMP[a].val = LTRUE;
			else
				TEMP[a].val = LFALSE;
		}
		TEMP[a].type = CONLONG;
		f = 0;
	}
	else if (TEMP[c].type == TK_LEQ)
	{
		if (f)
		{
			if (x <= y)
				TEMP[a].val = LTRUE;
			else
				TEMP[a].val = LFALSE;
		}
		else
		{
			if (xx <= yy)
				TEMP[a].val = LTRUE;
			else
				TEMP[a].val = LFALSE;
		}
		TEMP[a].type = CONLONG;
		f = 0;
	}
	else if (TEMP[c].type == TK_GEQ)
	{
		if (f)
		{
			if (x >= y)
				TEMP[a].val = LTRUE;
			else
				TEMP[a].val = LFALSE;
		}
		else
		{
			if (xx >= yy)
				TEMP[a].val = LTRUE;
			else
				TEMP[a].val = LFALSE;
		}
		TEMP[a].type = CONLONG;
		f = 0;
	}
	else if (TEMP[c].type == TK_AND)
	{
		if (f)
		{
			if (x && y)
				TEMP[a].val = LTRUE;
			else
				TEMP[a].val = LFALSE;
		}
		else
		{
			if (xx && yy)
				TEMP[a].val = LTRUE;
			else
				TEMP[a].val = LFALSE;
		}
		TEMP[a].type = CONLONG;
		f = 0;
	}
	else if (TEMP[c].type == TK_OR)
	{
		if (f)
		{
			if (x || y)
				TEMP[a].val = LTRUE;
			else
				TEMP[a].val = LFALSE;
		}
		else
		{
			if (xx || yy)
				TEMP[a].val = LTRUE;
			else
				TEMP[a].val = LFALSE;
		}
		TEMP[a].type = CONLONG;
		f = 0;
	}
	_ff = f;
	if (f)
	{
		if ((((TEMP[a].val >> 23) & 0xff)) == 0xff)
			serror(60, tok.line);
		TEMP[a].type = CONFLOAT;
	}
	symdel(c);
	symdel(b);
}

void sym_cal0(long a, long c)
{
	float x;
	long xx;
	long f;

	if (c != a + 1)
		return;
	f = 1;
	if (TEMP[a].type == CONFLOAT)
	{
		x = i2f(TEMP[a].val);
	}
	else
	{
		f = 0;
		xx = TEMP[a].val;
	}
	if (TEMP[c].type == TK_sub)
	{
		if (f)
		{
			TEMP[a].val = f2i(0 - x);
		}
		else
			TEMP[a].val = 0 - xx;
	}
	else if (TEMP[c].type == TK_not)
	{
		TEMP[a].val = ~xx;
	}
	else if (TEMP[c].type == TK_NOT)
	{
		if (f)
		{
			if (x == 0)
				TEMP[a].val = LTRUE;
			else
				TEMP[a].val = LFALSE;
		}
		else
		{
			if (xx == 0)
				TEMP[a].val = LTRUE;
			else
				TEMP[a].val = LFALSE;
		}
		TEMP[a].type = CONLONG;
		f = 0;
	}
	_ff = f;
	if (f)
	{
		if ((((TEMP[a].val >> 23) & 0xff)) == 0xff)
			serror(60, tok.line);
		TEMP[a].type = CONFLOAT;
	}
	symdel(c);
}
