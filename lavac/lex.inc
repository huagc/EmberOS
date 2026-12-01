/*
 * Tokenizer, ported from lc's lex.c.
 *
 * The C version walks a byte pointer (rcp); this port walks an index into
 * prog[]. Character classes replace lex.c's map[256] table.
 */

long ch_class(long c)
{
	long v;

	v = 0;
	if (c == 0x09 || c == 0x20)
		v = v | 1; /* BLANK */
	else if (c == 0x0a)
		v = v | 2; /* NEWLINE */
	if (c >= '0' && c <= '9')
		v = v | 8; /* DIGIT */
	else if (c >= 'A' && c <= 'F')
		v = v | 4 | 0x10; /* LETTER | HEX */
	else if (c >= 'G' && c <= 'Z')
		v = v | 4;
	else if (c == '_')
		v = v | 4;
	else if (c >= 'a' && c <= 'f')
		v = v | 4 | 0x10;
	else if (c >= 'g' && c <= 'z')
		v = v | 4;
	return v;
}

long is_char(long c)
{
	if (c >= ' ')
		return 1;
	return 0;
}

long is_hex(long c)
{
	if (c >= '0' && c <= '9')
		return c - '0';
	if (c >= 'A' && c <= 'F')
		return c - 'A' + 10;
	if (c >= 'a' && c <= 'f')
		return c - 'a' + 10;
	return -1;
}

long is_oct(long c)
{
	if (c >= '0' && c <= '7')
		return c - '0';
	return -1;
}

void copy_name(char dst[], char src[])
{
	/* One VM memcpy instead of a TOKEN_NAME-byte LavaX loop: this
	   function runs for every token copy and was 80% of the compile time. */
	memcpy(dst, src, TOKEN_NAME);
}

void tok_to(long idx)
{
	toks[idx].type = tok.type;
	toks[idx].val = tok.val;
	toks[idx].line = tok.line;
	toks[idx].cur_inc = tok.cur_inc;
	copy_name(toks[idx].name, tok.name);
}

void tok_from(long idx)
{
	tok.type = toks[idx].type;
	tok.val = toks[idx].val;
	tok.line = toks[idx].line;
	tok.cur_inc = toks[idx].cur_inc;
	copy_name(tok.name, toks[idx].name);
}

void copy_token(long dst, long src)
{
	toks[dst].type = toks[src].type;
	toks[dst].val = toks[src].val;
	toks[dst].line = toks[src].line;
	toks[dst].cur_inc = toks[src].cur_inc;
	copy_name(toks[dst].name, toks[src].name);
}

/* Read one token from prog[rcp] into toks[i]. */
long f_special(float a)
{
	float z;

	z = a * 0.0;
	if (z != z)
		return 1;
	return 0;
}

void dd_split_a(float a)
{
	float x, sc, c;

	if (a == 0.0)
	{
		dd_xh = 0.0;
		dd_xl = 0.0;
		return;
	}
	x = a;
	sc = 1.0;
	if (a >= dd_p100 || a <= 0.0 - dd_p100)
	{
		x = a / dd_p32;
		sc = dd_p32;
	}
	else if (a <= dd_n100 && a >= 0.0 - dd_n100)
	{
		x = a * dd_p32;
		sc = dd_n32;
	}
	c = x * 4097.0;
	dd_xh = c - (c - x);
	dd_xl = x - dd_xh;
	dd_xh = dd_xh * sc;
	dd_xl = dd_xl * sc;
}

void dd_split_b(float a)
{
	float x, sc, c;

	if (a == 0.0)
	{
		dd_yh = 0.0;
		dd_yl = 0.0;
		return;
	}
	x = a;
	sc = 1.0;
	if (a >= dd_p100 || a <= 0.0 - dd_p100)
	{
		x = a / dd_p32;
		sc = dd_p32;
	}
	else if (a <= dd_n100 && a >= 0.0 - dd_n100)
	{
		x = a * dd_p32;
		sc = dd_n32;
	}
	c = x * 4097.0;
	dd_yh = c - (c - x);
	dd_yl = x - dd_yh;
	dd_yh = dd_yh * sc;
	dd_yl = dd_yl * sc;
}

void dd_add(float ah, float al, float bh, float bl)
{
	float s, bb, e, s2;

	if (f_special(ah) || f_special(bh))
	{
		s = ah + bh;
		if (s != s)
			s = dd_inf;
		dd_ah = s;
		dd_al = 0.0;
		return;
	}
	s = ah + bh;
	bb = s - ah;
	e = (ah - (s - bb)) + (bh - bb);
	e = e + (al + bl);
	s2 = s + e;
	dd_al = e - (s2 - s);
	dd_ah = s2;
}

void dd_mul_small(float ah, float al, long n)
{
	float fn, p, e, l2, h1, l1, q, s2;

	fn = (float)n;
	if (f_special(ah))
	{
		dd_ah = ah;
		dd_al = 0.0;
		return;
	}
	p = ah * fn;
	if (f_special(p))
	{
		dd_ah = p;
		dd_al = 0.0;
		return;
	}
	dd_split_a(ah);
	dd_split_b(fn);
	e = (((dd_xh * dd_yh - p) + dd_xh * dd_yl) + dd_xl * dd_yh) + dd_xl * dd_yl;
	h1 = p + e;
	l1 = e - (h1 - p);
	l2 = al * fn;
	q = l1 + l2;
	s2 = h1 + q;
	dd_al = q - (s2 - h1);
	dd_ah = s2;
}

void dd_div10(float ah, float al)
{
	float q1, p, e, rh, r, q2, s2, l;

	if (f_special(ah))
	{
		dd_ah = ah;
		dd_al = 0.0;
		return;
	}
	q1 = ah / 10.0;
	p = q1 * 10.0;
	dd_split_a(q1);
	e = (dd_xh * 10.0 - p) + dd_xl * 10.0;
	rh = ah - p;
	r = (rh - e) + al;
	q2 = r / 10.0;
	s2 = q1 + q2;
	l = q2 - (s2 - q1);
	dd_ah = s2;
	dd_al = l;
}

void lex_int_dd(long start, long stop)
{
	long q;

	lex_fh = prog[start] - '0';
	lex_fl = 0.0;
	q = start + 1;
	while (q < stop)
	{
		dd_mul_small(lex_fh, lex_fl, 10);
		lex_fh = dd_ah;
		lex_fl = dd_al;
		dd_add(lex_fh, lex_fl, (float)(prog[q] - '0'), 0.0);
		lex_fh = dd_ah;
		lex_fl = dd_al;
		q++;
	}
}

long read_token(long i)
{
	long j, esc, str_len;
	long temp;
	float ff;
	long fu;
	long n, d, c;
	long sss;
	long rcp_add, line_add;
	long is_float_num;

	toks[i].cur_inc = cur_inc;
	toks[i].name[0] = 0;
	toks[i].name[1] = 0;
	toks[i].val = 0;
	for (;;)
	{
		for (;;)
		{
			if (prog[rcp] == 0)
			{
				toks[i].type = FEND;
				toks[i].line = line;
				return FEND;
			}
			if (ch_class(prog[rcp]) & 1)
				rcp++; /* BLANK */
			else
				break;
		}
		c = prog[rcp];
		rcp++;
		switch (c)
		{
		case '/':
			if (prog[rcp] == '*')
			{
				long cc;
				cc = 0;
				rcp++;
				while (!(prog[rcp] == '/' && cc == '*'))
				{
					if (prog[rcp] == 0)
						serror(4, line);
					if (ch_class(prog[rcp]) & 2)
						line++;
					cc = prog[rcp];
					rcp++;
				}
				rcp++;
				goto next_token;
			}
			else if (prog[rcp] == '/')
			{
				rcp++;
				for (;;)
				{
					if (prog[rcp] == 0)
						break;
					if (ch_class(prog[rcp]) & 2)
						break;
					rcp++;
				}
				goto next_token;
			}
			else
				goto delim;
		case '0':
		case '1':
		case '2':
		case '3':
		case '4':
		case '5':
		case '6':
		case '7':
		case '8':
		case '9':
			n = 0;
			temp = rcp - 1;
			if (prog[temp] == '0' && (prog[rcp] == 'x' || prog[rcp] == 'X'))
			{
				for (;;)
				{
					rcp++;
					if (prog[rcp] == 0)
						break;
					c = prog[rcp];
					if (ch_class(c) & 8)
						d = c - '0';
					else if (c >= 'a' && c <= 'f')
						d = c - 'a' + 10;
					else if (c >= 'A' && c <= 'F')
						d = c - 'A' + 10;
					else
						break;
					n = (n << 4) + d;
				}
				if (rcp - temp <= 2)
					serror(1, line);
			}
			else if (prog[temp] == '0')
			{
				long err;
				err = 0;
				if (prog[rcp] == '.')
					goto xxx;
				while (ch_class(prog[rcp]) & 8)
				{
					if (prog[rcp] == '8' || prog[rcp] == '9')
						err = 1;
					n = (n << 3) + (prog[rcp] - '0');
					rcp++;
				}
				if (err)
					serror(2, line);
			}
			else
			{
			xxx:
				sss = rcp;
				n = prog[temp] - '0';
				while (ch_class(prog[rcp]) & 8)
				{
					d = prog[rcp] - '0';
					rcp++;
					n = 10 * n + d;
				}
				is_float_num = 0;
				if (prog[rcp] == 'e' || prog[rcp] == 'E')
				{
					is_float_num = 1;
					lex_int_dd(temp, rcp);
				}
				else if (prog[rcp] == '.')
				{
					lex_int_dd(temp, rcp);
					rcp = sss;
					while (ch_class(prog[rcp]) & 8)
						rcp++;
					rcp++;
					lex_dh = 0.1;
					lex_dl = -1.4901161193847656e-09;
					while (ch_class(prog[rcp]) & 8)
					{
						d = prog[rcp] - '0';
						rcp++;
						dd_mul_small(lex_dh, lex_dl, d);
						dd_add(lex_fh, lex_fl, dd_ah, dd_al);
						lex_fh = dd_ah;
						lex_fl = dd_al;
						dd_div10(lex_dh, lex_dl);
						lex_dh = dd_ah;
						lex_dl = dd_al;
					}
					is_float_num = 1;
				}
				if (is_float_num)
				{
					if (prog[rcp] == 'e' || prog[rcp] == 'E')
					{
						fu = 0;
						rcp++;
						if (prog[rcp] == '+')
							rcp++;
						else if (prog[rcp] == '-')
						{
							rcp++;
							fu = 1;
						}
						if (!(ch_class(prog[rcp]) & 8))
							serror(61, line);
						n = 0;
						while (ch_class(prog[rcp]) & 8)
						{
							d = prog[rcp] - '0';
							rcp++;
							n = 10 * n + d;
						}
						if (fu)
						{
							while (n)
							{
								dd_div10(lex_fh, lex_fl);
								lex_fh = dd_ah;
								lex_fl = dd_al;
								n--;
							}
						}
						else
						{
							while (n)
							{
								dd_mul_small(lex_fh, lex_fl, 10);
								lex_fh = dd_ah;
								lex_fl = dd_al;
								n--;
							}
						}
					}
					ff = lex_fh + lex_fl;
					n = *(long*)&ff;
					if ((((n >> 23) & 0xff)) == 0xff)
						serror(60, line);
					toks[i].name[1] = 1;
				}
			}
			toks[i].type = ICON;
			toks[i].val = n;
			toks[i].line = line;
			break;
		case 'a':
			if (prog[rcp] == 'd' &&
				prog[rcp + 1] == 'd' &&
				prog[rcp + 2] == 'r' &&
				!(ch_class(prog[rcp + 3]) & 12))
			{
				rcp += 3;
				toks[i].type = TYPE;
				toks[i].name[0] = P_CHAR;
				toks[i].line = line;
				break;
			}
			goto id;
		case 'b':
			if (prog[rcp] == 'r' && prog[rcp + 1] == 'e' && prog[rcp + 2] == 'a' && prog[rcp + 3] == 'k' && !(ch_class(prog[rcp + 4]) & 12))
			{
				rcp += 4;
				toks[i].type = KEYWORD;
				toks[i].name[0] = BREAK;
				toks[i].line = line;
				break;
			}
			goto id;
		case 'c':
			if (prog[rcp] == 'h' &&
				prog[rcp + 1] == 'a' &&
				prog[rcp + 2] == 'r' &&
				!(ch_class(prog[rcp + 3]) & 12))
			{
				rcp += 3;
				toks[i].type = TYPE;
				toks[i].name[0] = XCHAR;
				toks[i].line = line;
				break;
			}
			if (prog[rcp] == 'a' &&
				prog[rcp + 1] == 's' &&
				prog[rcp + 2] == 'e' &&
				!(ch_class(prog[rcp + 3]) & 12))
			{
				rcp += 3;
				toks[i].type = KEYWORD;
				toks[i].name[0] = CASE;
				toks[i].line = line;
				break;
			}
			if (prog[rcp] == 'o' && prog[rcp + 1] == 'n' && prog[rcp + 2] == 't' && prog[rcp + 3] == 'i' && prog[rcp + 4] == 'n' && prog[rcp + 5] == 'u' && prog[rcp + 6] == 'e' && !(ch_class(prog[rcp + 7]) & 12))
			{
				rcp += 7;
				toks[i].type = KEYWORD;
				toks[i].name[0] = CONTINUE;
				toks[i].line = line;
				break;
			}
			goto id;
		case 'd':
			if (prog[rcp] == 'o' && !(ch_class(prog[rcp + 1]) & 12))
			{
				rcp++;
				toks[i].type = KEYWORD;
				toks[i].name[0] = DO;
				toks[i].line = line;
				break;
			}
			if (prog[rcp] == 'e' && prog[rcp + 1] == 'f' && prog[rcp + 2] == 'a' && prog[rcp + 3] == 'u' && prog[rcp + 4] == 'l' && prog[rcp + 5] == 't' && !(ch_class(prog[rcp + 6]) & 12))
			{
				rcp += 6;
				toks[i].type = KEYWORD;
				toks[i].name[0] = DEFAULT;
				toks[i].line = line;
				break;
			}
			goto id;
		case 'e':
			if (prog[rcp] == 'l' && prog[rcp + 1] == 's' && prog[rcp + 2] == 'e' && !(ch_class(prog[rcp + 3]) & 12))
			{
				rcp += 3;
				toks[i].type = KEYWORD;
				toks[i].name[0] = ELSE;
				toks[i].line = line;
				break;
			}
			if (prog[rcp] == 'x' && prog[rcp + 1] == 't' && prog[rcp + 2] == 'e' && prog[rcp + 3] == 'r' && prog[rcp + 4] == 'n' && !(ch_class(prog[rcp + 5]) & 12))
			{
				rcp += 5;
				toks[i].type = KEYWORD;
				toks[i].name[0] = EXTERN;
				toks[i].line = line;
				break;
			}
			goto id;
		case 'f':
			if (prog[rcp] == 'o' &&
				prog[rcp + 1] == 'r' &&
				!(ch_class(prog[rcp + 2]) & 12))
			{
				rcp += 2;
				toks[i].type = KEYWORD;
				toks[i].name[0] = FOR;
				toks[i].line = line;
				break;
			}
			if (prog[rcp] == 'l' && prog[rcp + 1] == 'o' && prog[rcp + 2] == 'a' && prog[rcp + 3] == 't' && !(ch_class(prog[rcp + 4]) & 12))
			{
				rcp += 4;
				toks[i].type = TYPE;
				toks[i].name[0] = XFLOAT;
				toks[i].line = line;
				break;
			}
			goto id;
		case 'g':
			if (prog[rcp] == 'o' &&
				prog[rcp + 1] == 't' &&
				prog[rcp + 2] == 'o' &&
				!(ch_class(prog[rcp + 3]) & 12))
			{
				rcp += 3;
				toks[i].type = KEYWORD;
				toks[i].name[0] = GOTO;
				toks[i].line = line;
				break;
			}
			goto id;
		case 'i':
			if (prog[rcp] == 'f' && !(ch_class(prog[rcp + 1]) & 12))
			{
				rcp += 1;
				toks[i].type = KEYWORD;
				toks[i].name[0] = IF;
				toks[i].line = line;
				break;
			}
			if (prog[rcp] == 'n' &&
				prog[rcp + 1] == 't' &&
				!(ch_class(prog[rcp + 2]) & 12))
			{
				rcp += 2;
				toks[i].type = TYPE;
				toks[i].name[0] = XINT;
				toks[i].line = line;
				break;
			}
			goto id;
		case 'l':
			if (prog[rcp] == 'o' &&
				prog[rcp + 1] == 'n' &&
				prog[rcp + 2] == 'g' &&
				!(ch_class(prog[rcp + 3]) & 12))
			{
				rcp += 3;
				toks[i].type = TYPE;
				toks[i].name[0] = XLONG;
				toks[i].line = line;
				break;
			}
			goto id;
		case 'r':
			if (prog[rcp] == 'e' && prog[rcp + 1] == 't' && prog[rcp + 2] == 'u' && prog[rcp + 3] == 'r' && prog[rcp + 4] == 'n' && !(ch_class(prog[rcp + 5]) & 12))
			{
				rcp += 5;
				toks[i].type = KEYWORD;
				toks[i].name[0] = RETURN;
				toks[i].line = line;
				break;
			}
			goto id;
		case 's':
			if (prog[rcp] == 't' && prog[rcp + 1] == 'r' && prog[rcp + 2] == 'u' && prog[rcp + 3] == 'c' && prog[rcp + 4] == 't' && !(ch_class(prog[rcp + 5]) & 12))
			{
				rcp += 5;
				toks[i].type = KEYWORD;
				toks[i].name[0] = STRUCT;
				toks[i].line = line;
				break;
			}
			if (prog[rcp] == 'i' && prog[rcp + 1] == 'z' && prog[rcp + 2] == 'e' && prog[rcp + 3] == 'o' && prog[rcp + 4] == 'f' && !(ch_class(prog[rcp + 5]) & 12))
			{
				rcp += 5;
				toks[i].type = DELIMITER;
				toks[i].name[0] = SIZEOF;
				toks[i].line = line;
				break;
			}
			if (prog[rcp] == 't' && prog[rcp + 1] == 'a' && prog[rcp + 2] == 't' && prog[rcp + 3] == 'i' && prog[rcp + 4] == 'c' && !(ch_class(prog[rcp + 5]) & 12))
			{
				rcp += 5;
				toks[i].type = TYPE;
				toks[i].name[0] = STATIC;
				toks[i].line = line;
				break;
			}
			if (prog[rcp] == 'w' && prog[rcp + 1] == 'i' && prog[rcp + 2] == 't' && prog[rcp + 3] == 'c' && prog[rcp + 4] == 'h' && !(ch_class(prog[rcp + 5]) & 12))
			{
				rcp += 5;
				toks[i].type = KEYWORD;
				toks[i].name[0] = SWITCH;
				toks[i].line = line;
				break;
			}
			goto id;
		case 'v':
			if (prog[rcp] == 'o' &&
				prog[rcp + 1] == 'i' &&
				prog[rcp + 2] == 'd' &&
				!(ch_class(prog[rcp + 3]) & 12))
			{
				rcp += 3;
				toks[i].type = TYPE;
				toks[i].name[0] = XVOID;
				toks[i].line = line;
				break;
			}
			goto id;
		case 'w':
			if (prog[rcp] == 'h' && prog[rcp + 1] == 'i' && prog[rcp + 2] == 'l' && prog[rcp + 3] == 'e' && !(ch_class(prog[rcp + 4]) & 12))
			{
				rcp += 4;
				toks[i].type = KEYWORD;
				toks[i].name[0] = WHILE;
				toks[i].line = line;
				break;
			}
			goto id;
		case '_':
			if (prog[rcp] == '_' && prog[rcp + 1] == 'P' && prog[rcp + 2] == 'F' && prog[rcp + 3] == 'U' && prog[rcp + 4] == 'N' && prog[rcp + 5] == 'C' && !(ch_class(prog[rcp + 6]) & 12))
			{
				rcp += 6;
				toks[i].type = KEYWORD;
				toks[i].name[0] = PFUNC;
				toks[i].line = line;
				break;
			}
			if (prog[rcp] == 'P' && prog[rcp + 1] == 'U' && prog[rcp + 2] == 'S' && prog[rcp + 3] == 'H' && !(ch_class(prog[rcp + 4]) & 12))
			{
				rcp += 4;
				toks[i].type = KEYWORD;
				toks[i].name[0] = PUSH_ARGS;
				toks[i].line = line;
				break;
			}
			goto id;
		case 'h':
		case 'j':
		case 'k':
		case 'm':
		case 'n':
		case 'o':
		case 'p':
		case 'q':
		case 't':
		case 'u':
		case 'x':
		case 'y':
		case 'z':
		case 'A':
		case 'B':
		case 'C':
		case 'D':
		case 'E':
		case 'F':
		case 'G':
		case 'H':
		case 'I':
		case 'J':
		case 'K':
		case 'L':
		case 'M':
		case 'N':
		case 'O':
		case 'P':
		case 'Q':
		case 'R':
		case 'S':
		case 'T':
		case 'U':
		case 'V':
		case 'W':
		case 'X':
		case 'Y':
		case 'Z':
		id:
			toks[i].name[0] = prog[rcp - 1];
			j = 1;
			while (ch_class(prog[rcp]) & 12)
			{
				if (j < 31)
				{
					toks[i].name[j] = prog[rcp];
					j++;
				}
				rcp++;
			}
			toks[i].name[j] = 0;
			toks[i].type = ID;
			toks[i].line = line;
			break;
		case '<':
			if (prog[rcp] == '=')
			{
				rcp++;
				toks[i].name[0] = LEQ;
				goto delim2;
			}
			if (prog[rcp] == '<')
			{
				rcp++;
				if (prog[rcp] == '=')
				{
					rcp++;
					toks[i].name[0] = '=';
					toks[i].name[1] = TK_LSHIFT;
					goto delim2;
				}
				toks[i].name[0] = LSHIFT;
				goto delim2;
			}
			goto delim;
		case '>':
			if (prog[rcp] == '=')
			{
				rcp++;
				toks[i].name[0] = GEQ;
				goto delim2;
			}
			if (prog[rcp] == '>')
			{
				rcp++;
				if (prog[rcp] == '=')
				{
					rcp++;
					toks[i].name[0] = '=';
					toks[i].name[1] = TK_RSHIFT;
					goto delim2;
				}
				toks[i].name[0] = RSHIFT;
				goto delim2;
			}
			goto delim;
		case '=':
			if (prog[rcp] == '=')
			{
				rcp++;
				toks[i].name[0] = EQL;
				goto delim2;
			}
			goto delim;
		case '!':
			if (prog[rcp] == '=')
			{
				rcp++;
				toks[i].name[0] = NEQ;
				goto delim2;
			}
			goto delim;
		case '&':
			if (prog[rcp] == '&')
			{
				rcp++;
				toks[i].name[0] = AND;
				goto delim2;
			}
			if (prog[rcp] == '=')
			{
				rcp++;
				toks[i].name[0] = '=';
				toks[i].name[1] = TK_and;
				goto delim2;
			}
			goto delim;
		case '|':
			if (prog[rcp] == '|')
			{
				rcp++;
				toks[i].name[0] = OR;
				goto delim2;
			}
			if (prog[rcp] == '=')
			{
				rcp++;
				toks[i].name[0] = '=';
				toks[i].name[1] = TK_or;
				goto delim2;
			}
			goto delim;
		case '+':
			if (prog[rcp] == '+')
			{
				rcp++;
				toks[i].name[0] = INC;
				goto delim2;
			}
			if (prog[rcp] == '=')
			{
				rcp++;
				toks[i].name[0] = '=';
				toks[i].name[1] = TK_ADD;
				goto delim2;
			}
			goto delim;
		case '-':
			if (prog[rcp] == '-')
			{
				rcp++;
				toks[i].name[0] = DEC;
				goto delim2;
			}
			if (prog[rcp] == '=')
			{
				rcp++;
				toks[i].name[0] = '=';
				toks[i].name[1] = TK_SUB;
				goto delim2;
			}
			goto delim;
		case '\'':
			if (prog[rcp] == '\'')
				serror(9, line);
			esc = 0;
			if (prog[rcp] == '\\')
			{
				rcp++;
				c = prog[rcp];
				if (c == 'n')
					esc = '\n';
				else if (c == 't')
					esc = '\t';
				else if (c == 'r')
					esc = '\r';
				else if (c == '\\' || c == '\'' || c == '\"')
					esc = c;
				else if (c == 'x')
				{
					long cc2;
					cc2 = is_hex(prog[rcp + 1]);
					if (cc2 >= 0)
					{
						esc = cc2;
						rcp++;
						cc2 = is_hex(prog[rcp + 1]);
						if (cc2 >= 0)
						{
							esc = (esc << 4) | cc2;
							rcp++;
						}
						if (esc == 0)
							esc = 0x100;
					}
				}
				else
				{
					long cc3;
					cc3 = is_oct(prog[rcp]);
					if (cc3 >= 0)
					{
						esc = cc3;
						cc3 = is_oct(prog[rcp + 1]);
						if (cc3 >= 0)
						{
							esc = (esc << 3) | cc3;
							rcp++;
							cc3 = is_oct(prog[rcp + 1]);
							if (cc3 >= 0)
							{
								esc = (esc << 3) | cc3;
								rcp++;
							}
						}
						if (esc == 0)
							esc = 0x100;
					}
				}
			}
			if (esc)
				toks[i].val = esc & 0xff;
			else
			{
				if (!is_char(prog[rcp]))
					serror(3, line);
				toks[i].val = prog[rcp];
			}
			rcp++;
			toks[i].type = ICON;
			toks[i].line = line;
			if (prog[rcp] != '\'')
				serror(18, line);
			rcp++;
			break;
		case '"':
			if (!is_include && preset_length == -1)
				preset_string[0] = 0;
			toks[i].name[0] = '"';
			str_len = 0;
			j = 1;
			for (;;)
			{
				if (prog[rcp] == '"')
				{
					if (!is_include)
					{
						rcp_add = 0;
						line_add = 0;
						while (prog[rcp + 1] == ' ' || prog[rcp + 1] == '\t' || prog[rcp + 1] == '\\' || prog[rcp + 1] == '\r' || prog[rcp + 1] == '\n')
						{
							if (prog[rcp + 1] == '\n')
							{
								line++;
								line_add++;
							}
							rcp++;
							rcp_add++;
						}
						if (prog[rcp + 1] == '"')
						{
							rcp += 2;
							continue;
						}
						rcp -= rcp_add;
						line -= line_add;
					}
					break;
				}
				esc = 0;
				if (prog[rcp] == '\\')
				{
					rcp++;
					c = prog[rcp];
					if (c == 'n')
						esc = '\n';
					else if (c == 't')
						esc = '\t';
					else if (c == 'r')
						esc = '\r';
					else if (c == '\\' || c == '\'' || c == '\"')
						esc = c;
					else if (c == 'x')
					{
						long cc4;
						cc4 = is_hex(prog[rcp + 1]);
						if (cc4 >= 0)
						{
							esc = cc4;
							rcp++;
							cc4 = is_hex(prog[rcp + 1]);
							if (cc4 >= 0)
							{
								esc = (esc << 4) | cc4;
								rcp++;
							}
							if (esc == 0)
								esc = 0x100;
						}
					}
					else
					{
						long cc5;
						cc5 = is_oct(prog[rcp]);
						if (cc5 >= 0)
						{
							esc = cc5;
							cc5 = is_oct(prog[rcp + 1]);
							if (cc5 >= 0)
							{
								esc = (esc << 3) | cc5;
								rcp++;
								cc5 = is_oct(prog[rcp + 1]);
								if (cc5 >= 0)
								{
									esc = (esc << 3) | cc5;
									rcp++;
								}
							}
							if (esc == 0)
								esc = 0x100;
						}
					}
				}
				if ((prog[rcp] == 0 || esc == 0x100) && str_len == 0)
					str_len = j;
				if (j <= TOK_TEXT_MAX - 1)
				{
					if (esc)
						toks[i].name[j] = esc & 0xff;
					else
					{
						if (!is_char(prog[rcp]))
							serror(3, line);
						toks[i].name[j] = prog[rcp];
					}
				}
				if (!is_include && preset_length == -1)
				{
					if (j > PRESET_MAX)
						serror(37, line);
					if (esc)
						preset_string[(j - 1) & (PRESET_MAX - 1)] = esc & 0xff;
					else
						preset_string[(j - 1) & (PRESET_MAX - 1)] = prog[rcp];
				}
				else if (j >= TOK_TEXT_MAX - 1)
					serror(37, line);
				j++;
				rcp++;
			}
			rcp++;
			if (!is_include && preset_length == -1)
			{
				preset_length = j;
				preset_string[preset_length - 1] = 0;
				if (preset_length > max_preset_len)
					max_preset_len = preset_length;
			}
			if (j > max_tok_name)
				max_tok_name = j;
			if (str_len)
				j = str_len;
			if (j <= TOK_TEXT_MAX)
				toks[i].name[j] = 0;
			else
				toks[i].name[TOK_TEXT_MAX] = 0;
			toks[i].type = STRING;
			toks[i].line = line;
			toks[i].val = j;
			is_include = 0;
			break;
		case '*':
		case '%':
		case '(':
		case ')':
		case ';':
		case ',':
		case '[':
		case ']':
		case '{':
		case '}':
		case '^':
		case '#':
		case ':':
		case '.':
		case '~':
		case '?':
		delim:
		{
			long ch;
			ch = prog[rcp - 1];
			if (ch == '/')
			{
				if (prog[rcp] == '=')
				{
					rcp++;
					toks[i].name[0] = '=';
					toks[i].name[1] = TK_DIV;
					goto delim2;
				}
			}
			else if (ch == '*')
			{
				if (prog[rcp] == '=')
				{
					rcp++;
					toks[i].name[0] = '=';
					toks[i].name[1] = TK_MUL;
					goto delim2;
				}
			}
			else if (ch == '%')
			{
				if (prog[rcp] == '=')
				{
					rcp++;
					toks[i].name[0] = '=';
					toks[i].name[1] = TK_MOD;
					goto delim2;
				}
			}
			else if (ch == '^')
			{
				if (prog[rcp] == '=')
				{
					rcp++;
					toks[i].name[0] = '=';
					toks[i].name[1] = TK_xor;
					goto delim2;
				}
			}
			else if (ch == '{')
			{
				can_local_var = 1;
				if (allow_local_anywhere)
					can_local_var = 2;
			}
		}
			toks[i].name[0] = prog[rcp - 1];
		delim2:
			toks[i].type = DELIMITER;
			toks[i].line = line;
			break;
		case '\r':
			goto next_token;
		case '\n':
			toks[i].type = LINEHEAD;
			toks[i].line = line;
			break;
		default:
			serror(3, line);
		}
		break;
	next_token:;
	}
	return toks[i].type;
}

void token_init()
{
	rcp = 0;
	cur_inc = 0;
	cur_tok = 0;
	tok_num = 0;
	line = 0;
	con_init();
}

void put_token()
{
	cur_tok--;
}

void del_token()
{
	if (cur_tok)
	{
		if (cur_tok == tok_num)
		{
			cur_tok--;
			tok_num--;
		}
	}
}

void get_tokenx()
{
	long ret;
	long i;

	for (;;)
	{
		if (cur_tok >= tok_num)
		{
			ret = read_token(cur_tok);
			if (ret == LINEHEAD)
				line++;
			tok_num++;
		}
		tok_from(cur_tok);
		if (tok.type == ID)
		{
			if (con_token())
				tok_to(cur_tok);
		}
		cur_tok++;
		if (cur_tok >= MAX_TOK)
		{
			for (i = 0; i < MAX_TOK / 2; i++)
				copy_token(i, i + MAX_TOK / 2);
			cur_tok = MAX_TOK / 2;
			tok_num = MAX_TOK / 2;
		}
		return;
	}
}

void get_token()
{
	long again;

	get_tokenx();
	for (;;)
	{
		if (tok.type != LINEHEAD)
			return;
		do
		{
			del_token();
			get_tokenx();
		} while (tok.type == LINEHEAD);
		if (tok.name[0] == '#')
		{
			del_token();
			pre_ctrl();
			get_tokenx();
			if (tok.type == LINEHEAD)
			{
				again = 1;
			}
			else if (tok.type == FEND)
			{
				return;
			}
			else
			{
				serror(7, line);
			}
			if (again)
				continue;
		}
		return;
	}
}

void get_tokenv()
{
	if (in_pre)
		get_tokenx();
	else
		get_token();
}

void set_line(long v)
{
	line = v;
}

/* lpp has already expanded #include directives in the input we consume. */
void include()
{
	serror(66, tok.line);
}
