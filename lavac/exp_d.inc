/*
 * Emission and evaluation: arm_youhua, exp_make_code, eval, get_const_eval,
 * void_in_func, void_out_func. Ported from exp.c.
 */

void sym_to_scratch(long i)
{
	temp_syms[i].val = TEMP[i].val;
	temp_syms[i].type = TEMP[i].type;
	temp_syms[i].name_off = TEMP[i].name_off;
	temp_syms[i].flags = TEMP[i].flags;
}

void scratch_to_sym(long dst, long src)
{
	TEMP[dst].val = temp_syms[src].val;
	TEMP[dst].type = temp_syms[src].type;
	TEMP[dst].name_off = temp_syms[src].name_off;
	TEMP[dst].flags = temp_syms[src].flags;
}

void arm_youhua()
{
	long i, t, maxlev, cur_lev;

	maxlev = 0;
	cur_lev = 0;
	for (i = 0; i < total_sym; i++)
	{
		t = TEMP[i].type;
		if (t < TK_PUTCHAR)
		{
			if (t == CONCHAR || t == CONINT || t == CONLONG || t == LLONG ||
				t == VCHAR || t == VINT || t == VLONG ||
				t == LVCHAR || t == LVINT || t == LVLONG ||
				t == CONSTRING ||
				t == ACHAR || t == AINT || t == ALONG ||
				t == LACHAR || t == LAINT || t == LALONG)
			{
				cur_lev++;
			}
			else if (t == GCHAR || t == GINT || t == GLONG ||
					 t == LGCHAR || t == LGINT || t == LGLONG ||
					 t == OFFSET || t == LOFFSET ||
					 t == TK_sub || t == TK_not || t == TK_NOT || t == TK_PTR ||
					 t == TK_QADD || t == TK_QSUB || t == TK_QMUL || t == TK_QDIV ||
					 t == TK_QMOD || t == TK_QLSHIFT || t == TK_QRSHIFT ||
					 t == TK_QEQU || t == TK_QNEQ || t == TK_QGREAT || t == TK_QLESS ||
					 t == TK_QGE || t == TK_QLE ||
					 t == TK_IPTR || t == TK_LPTR ||
					 t == TK_IcF || t == TK_FcI ||
					 t == TK_subf || t == TK_f0 ||
					 t == TK_LcC || t == TK_LcI ||
					 t == TK_AX || t == TK_IDX ||
					 t == TK_inc || t == TK_dec || t == TK_INC || t == TK_DEC ||
					 t == TK_CPTR || t == TK_CIPTR || t == TK_CLPTR ||
					 t == TK_ADDBP || t == TK_SUBBP ||
					 t == TK_VOID || t == TK_DEBUG || t == TK_FUNCID || t == TK_NOP)
			{
				;
			}
			else if (t == TK_ADD || t == TK_SUB || t == TK_and || t == TK_or || t == TK_xor ||
					 t == TK_AND || t == TK_OR || t == TK_MUL || t == TK_DIV || t == TK_MOD ||
					 t == TK_LSHIFT || t == TK_RSHIFT ||
					 t == TK_EQL || t == TK_NEQ || t == TK_LEQ || t == TK_GEQ || t == TK_GT || t == TK_LS ||
					 t == TK_ADDff || t == TK_ADDf || t == TK_ADD0f ||
					 t == TK_SUBff || t == TK_SUBf || t == TK_SUB0f ||
					 t == TK_MULff || t == TK_MULf || t == TK_MUL0f ||
					 t == TK_DIVff || t == TK_DIVf || t == TK_DIV0f ||
					 t == TK_LSf || t == TK_GTf || t == TK_EQLf || t == TK_NEQf || t == TK_LEQf || t == TK_GEQf ||
					 t == TK_LETX || t == TK_PASS || t == TK_LET || t == TK_pop)
			{
				cur_lev--;
			}
			else if (t == TK_JMP || t == TK_EXIT || t == TK_PRESET || t == TK_SECRET || t == TK_LOADALL)
			{
				;
			}
			else if (t == TK_JMPE || t == TK_JMPN)
			{
				cur_lev--;
			}
			else if (t == TK_SETSP)
			{
				;
			}
			else if (t == TK_CALL)
			{
				cur_lev++;
			}
			else
			{
				printf("line %d: invalid vcode %d\n", tok.line, t);
			}
		}
		else
		{
			if (t == TK_SYSTEM)
			{
				;
			}
			else if (t == TK_MATH)
			{
				;
			}
			else
				cur_lev++;
		}
		if (cur_lev > maxlev)
			maxlev = cur_lev;
	}
	if (maxlev > 5)
		printf("line %d: too many levels %d\n", tok.line, maxlev);
}

void exp_make_code()
{
	long i, j, t;
	long p;
	long jmpe_vadr;
	long jmp_vadr;

	type_change();
	jianhua();
	let();
	jianhua();
	jiasu();
	jianhua();
	if (RamBits > 16)
		arm_youhua();
	p = curr_op;
	for (i = 0; i < total_sym; i++)
	{
		if (TEMP[i].type == 0)
		{
			opcode[p] = 0;
			p++;
		}
		else if (TEMP[i].type <= CONLONG)
		{
			t = get_bytes(TEMP[i].val);
			if (t == 1)
			{
				opcode[p] = CONCHAR;
				p++;
				opcode[p] = TEMP[i].val;
				p++;
			}
			else if (t == 2)
			{
				opcode[p] = CONINT;
				p++;
				opcode[p] = TEMP[i].val;
				p++;
				opcode[p] = TEMP[i].val >> 8;
				p++;
			}
			else
			{
				opcode[p] = CONLONG;
				p++;
				opcode[p] = TEMP[i].val;
				p++;
				opcode[p] = TEMP[i].val >> 8;
				p++;
				opcode[p] = TEMP[i].val >> 16;
				p++;
				opcode[p] = TEMP[i].val >> 24;
				p++;
			}
		}
		else if (TEMP[i].type == CONSTRING)
		{
			opcode[p] = TEMP[i].type;
			p++;
			for (j = 0; j < TEMP[i].val; j++)
			{
				opcode[p] = temp_str_pool[TEMP[i].name_off + j];
				p++;
			}
		}
		else if (TEMP[i].type <= LLONG || TEMP[i].type == TK_AX)
		{
			opcode[p] = TEMP[i].type;
			p++;
			opcode[p] = TEMP[i].val;
			p++;
			opcode[p] = TEMP[i].val >> 8;
			p++;
			if (RamBits > 16)
			{
				opcode[p] = TEMP[i].val >> 16;
				p++;
			}
		}
		else if (TEMP[i].type >= TK_QADD && TEMP[i].type <= TK_QLE)
		{
			if (TEMP[i].type == TK_QSUB || TEMP[i].type == TK_QADD)
			{
				qsub_qadd_op = p;
			}
			opcode[p] = TEMP[i].type;
			p++;
			opcode[p] = TEMP[i].val;
			p++;
			opcode[p] = TEMP[i].val >> 8;
			p++;
		}
		else if (TEMP[i].type == TK_CALL)
		{
			opcode[p] = TEMP[i].type;
			p++;
			t = var[TEMP[i].val].vadr;
			if (t == 0)
			{
				if (cur_bblank >= MAX_BBLANK)
					serror(55, tok.line);
				bblank[cur_bblank].blank = p;
				bblank[cur_bblank].var = TEMP[i].val;
				cur_bblank++;
			}
			opcode[p] = t;
			p++;
			opcode[p] = t >> 8;
			p++;
			opcode[p] = t >> 16;
			p++;
		}
		else if (TEMP[i].type == TK_LETX || TEMP[i].type == TK_IDX || TEMP[i].type == TK_PASS)
		{
			opcode[p] = TEMP[i].type;
			p++;
			opcode[p] = TEMP[i].val;
			p++;
		}
		else if (TEMP[i].type == TK_JMPE)
		{
			opcode[p] = TK_pop;
			p++;
			opcode[p] = TK_JMPE;
			p++;
			que_jmpe[que_level] = p;
			p += 3;
			que_level++;
			if (que_level >= 10)
			{
				serror(85, tok.line);
			}
		}
		else if (TEMP[i].type == TK_JMP)
		{
			que_level--;
			if (que_level < 0)
			{
				serror(86, tok.line);
			}
			opcode[p] = TK_JMP;
			p++;
			que_jmp[que_level] = p;
			p += 3;
			jmpe_vadr = que_jmpe[que_level];
			que_jmpe[que_level] = 0;
			opcode[jmpe_vadr] = p;
			opcode[jmpe_vadr + 1] = p >> 8;
			opcode[jmpe_vadr + 2] = p >> 16;
			que_level++;
		}
		else if (TEMP[i].type == TK_JMPN)
		{
			que_level--;
			if (que_level < 0)
			{
				serror(86, tok.line);
			}
			if (que_jmp[que_level])
			{
				jmp_vadr = que_jmp[que_level];
				que_jmp[que_level] = 0;
				opcode[jmp_vadr] = p;
				opcode[jmp_vadr + 1] = p >> 8;
				opcode[jmp_vadr + 2] = p >> 16;
			}
		}
		else
		{
			opcode[p] = TEMP[i].type;
			p++;
		}
	}
	curr_op = p;
}

void eval0()
{
	total_sym = 0;
	expr();
	exp_make_code();
	first_ptr = 0;
}

void eval()
{
	eval0();
	if (is_eval_alone)
	{
		if (curr_op - 3 == qsub_qadd_op && (opcode[curr_op - 3] == TK_QADD || opcode[curr_op - 3] == TK_QSUB))
		{
			curr_op = qsub_qadd_op;
		}
	}
	opcode[curr_op] = TK_pop;
	curr_op++;
	get_token();
}

long get_const_eval(long makecode)
{
	long t;
	long op;

	op = curr_op;
	_ff = 0;
	total_sym = 0;
	expr();
	exp_make_code();
	first_ptr = 0;
	t = 0;
	if (opcode[op] == CONCHAR)
	{
		t = curr_op - op - 2;
		ce_val = opcode[op + 1];
	}
	else if (opcode[op] == CONINT)
	{
		t = curr_op - op - 3;
		ce_val = opcode[op + 1] | (opcode[op + 2] << 8);
		ce_val = ce_val & 0xffff;
		if (ce_val & 0x8000)
			ce_val = ce_val | 0xffff0000;
	}
	else if (opcode[op] == CONLONG)
	{
		t = curr_op - op - 5;
		ce_val = opcode[op + 1] | (opcode[op + 2] << 8) | (opcode[op + 3] << 16) | (opcode[op + 4] << 24);
	}
	else
		t = -1;
	if (makecode == 0)
	{
		curr_op = op;
	}
	return t;
}

void void_in_func(long fnum)
{
	long rec_op;
	long address, length, is_const;
	long i, num;
	long need_expr;

	rec_op = curr_op;
	address = 0;
	length = 0;
	is_const = 0;
	curr_op = rec_op;
	get_token();
	if (tok.name[0] != '(')
		serror(7, tok.line);
	num = sysfnum[fnum - TK_PUTCHAR];
	total_sym = 0;
	if (num >= 0)
	{
		for (i = 0; i < num; i++)
		{
			need_expr = 1;
			if (fnum == TK_MEMCPY && RamBits <= 16)
			{
				if (i == 0)
				{
					if (get_const_eval(1) == 0)
						is_const = 1;
					else
						is_const = 0;
					address = ce_val;
					total_sym = 0;
					need_expr = 0;
				}
				else if (is_const && i == 1)
				{
					preset_length = -1;
					eval0();
					total_sym = 0;
					need_expr = 0;
					if (preset_length <= 0)
					{
						preset_length = 0;
						is_const = 0;
					}
				}
				else if (is_const && i == 2)
				{
					if (get_const_eval(1) == 0)
						is_const = 1;
					else
						is_const = 0;
					length = ce_val;
					total_sym = 0;
					need_expr = 0;
					if (is_const)
					{
						get_token();
						if (tok.name[0] != ')')
							serror(22, tok.line);
						curr_op = rec_op;
						opcode[curr_op] = TK_PRESET;
						curr_op++;
						opcode[curr_op] = address;
						curr_op++;
						opcode[curr_op] = address >> 8;
						curr_op++;
						if (RamBits > 16)
						{
							opcode[curr_op] = address >> 16;
							curr_op++;
						}
						opcode[curr_op] = length;
						curr_op++;
						opcode[curr_op] = length >> 8;
						curr_op++;
						for (i = 0; i < length; i++)
						{
							opcode[curr_op] = preset_string[i];
							curr_op++;
						}
						preset_length = 0;
						return;
					}
					else if (preset_length > 251)
					{
						serror(37, tok.line);
					}
					preset_length = 0;
				}
			}
			if (need_expr)
			{
				expr();
				if (RamBits > 16)
				{
					TEMP[total_sym].type = TK_PASS;
					TEMP[total_sym].val = i * 4 + 8;
					total_sym++;
				}
			}
			if (i < num - 1)
			{
				get_token();
				if (tok.name[0] != ',')
					serror(29, tok.line);
			}
		}
	}
	else
	{
		for (i = 0; ; i++)
		{
			expr();
			if (RamBits > 16)
			{
				TEMP[total_sym].type = TK_PASS;
				TEMP[total_sym].val = i * 4 + 12;
				total_sym++;
			}
			get_token();
			if (tok.name[0] != ',')
				break;
		}
		TEMP[total_sym].type = CONCHAR;
		TEMP[total_sym].val = i + 1;
		total_sym++;
		if (RamBits > 16)
		{
			TEMP[total_sym].type = TK_PASS;
			TEMP[total_sym].val = 8;
			total_sym++;
		}
		put_token();
	}
	get_token();
	if (tok.name[0] != ')')
		serror(22, tok.line);
	TEMP[total_sym].type = fnum;
	total_sym++;
	exp_make_code();
	if (RamBits > 16)
	{
		opcode[curr_op] = TK_VOID;
		curr_op++;
	}
}

long void_out_func(long fnum)
{
	long i, num, is_va_list;
	long val, jmp_op, call_addr;
	long k;

	get_token();
	if (tok.name[0] != '(')
	{
		put_token();
		return 1;
	}
	num = var[fnum].param[0] & 0xff;
	total_sym = 0;
	is_va_list = var[fnum].param[0] & 0x200;
	for (i = 0; i < num; i++)
	{
		expr();
		if (RamBits > 16)
		{
			TEMP[total_sym].type = TK_PASS;
			TEMP[total_sym].val = i * 4 + 8;
			total_sym++;
		}
		if (i < num - 1 || is_va_list)
		{
			get_token();
			if (tok.name[0] == ')')
			{
				put_token();
				is_va_list = 0;
				break;
			}
			if (tok.name[0] != ',')
				serror(29, tok.line);
		}
	}
	if (is_va_list)
	{
		for (i = 0; ; i++)
		{
			temp_rec[i] = total_sym;
			expr();
			if (RamBits > 16)
			{
				TEMP[total_sym].type = TK_PASS;
				TEMP[total_sym].val = i * 4 + 12;
				total_sym++;
			}
			get_token();
			if (tok.name[0] != ',')
				break;
		}
		num = i + 1;
		temp_rec[num] = total_sym;
		for (i = temp_rec[0]; i < temp_rec[num]; i++)
			sym_to_scratch(i);
		total_sym = temp_rec[0];
		for (i = num - 1; i >= 0; i--)
		{
			for (k = temp_rec[i]; k < temp_rec[i + 1]; k++)
			{
				scratch_to_sym(total_sym, k);
				total_sym++;
			}
		}
		i = num;
		exp_make_code();
		total_sym = 0;
		opcode[curr_op] = TK_JMP;
		curr_op++;
		jmp_op = curr_op;
		curr_op += 3;
		val = (num * 4 + 5) | (num << 16);
		call_addr = curr_op;
		opcode[curr_op] = TK_ADDBP;
		curr_op++;
		opcode[curr_op] = val;
		curr_op++;
		opcode[curr_op] = val >> 8;
		curr_op++;
		opcode[curr_op] = val >> 16;
		curr_op++;
		put_token();
	}
	get_token();
	if (tok.name[0] != ')')
		serror(22, tok.line);
	TEMP[total_sym].type = TK_CALL;
	TEMP[total_sym].val = fnum;
	total_sym++;
	exp_make_code();
	if (is_va_list)
	{
		opcode[curr_op] = TK_SUBBP;
		curr_op++;
		val = curr_op;
		opcode[jmp_op] = val;
		opcode[jmp_op + 1] = val >> 8;
		opcode[jmp_op + 2] = val >> 16;
		val = call_addr;
		opcode[curr_op] = TK_CALL;
		curr_op++;
		opcode[curr_op] = val;
		curr_op++;
		opcode[curr_op] = val >> 8;
		curr_op++;
		opcode[curr_op] = val >> 16;
		curr_op++;
	}
	if (RamBits > 16)
	{
		opcode[curr_op] = TK_VOID;
		curr_op++;
	}
	return 0;
}
