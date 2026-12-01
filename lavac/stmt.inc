/*
 * Control-flow statements, ported from lc's stmt.c.
 */

void _switch()
{
	long switch_id;
	long switch_var;
	long gotoaddr;
	long i, t;
	long case_vadr;
	long case_val;

	get_token();
	if (tok.name[0] != '(')
		serror(7, tok.line);
	switch_id = tok.line;
	sprintf(var[cur_var].name, "_switch%d", switch_id);
	var[cur_var].type = LVLONG;
	var[cur_var].bytes = 4;
	tvar_addr = edit_addr(tvar_addr, 4);
	if (cur_var >= MAX_VAR)
		serror(15, tok.line);
	var[cur_var].vadr = tvar_addr;
	switch_var = tvar_addr;
	var[cur_var].attrib[0] = 0;
	var[cur_var].type0 = XLONG;
	var[cur_var].func_id = cur_funcid;
	var[cur_var].param[0] = 0;
	tvar_addr += 4;
	if (RamBits == 16 && tvar_addr + var_addr > VAR_END_ADDR)
		serror(15, tok.line);
	cur_var++;
	total_sym = 0;
	TEMP[total_sym].type = LVLONG;
	TEMP[total_sym].val = switch_var;
	total_sym++;
	expr();
	TEMP[total_sym].type = TK_LET;
	total_sym++;
	exp_make_code();
	opcode[curr_op] = TK_pop;
	curr_op++;
	get_token();
	if (tok.name[0] != ')')
		serror(12, tok.line);
	opcode[curr_op] = TK_JMP;
	curr_op++;
	gotoaddr = curr_op;
	curr_op += 3;
	if (switch_level >= 10)
		serror(78, tok.line);
	if (cur_label >= MAX_LABEL)
		serror(55, tok.line);
	clabel[cur_label][0] = 0;
	blabel[cur_label][0] = 0;
	case_id[switch_level][0] = 0;
	case_addr[switch_level][0] = 0;
	case_addr[switch_level][MAX_CASE_ID - 1] = 0;
	switch_level++;
	cur_label++;
	switch_check = cur_label;
	code();
	opcode[curr_op] = TK_JMP;
	curr_op++;
	t = blabel[cur_label - 1][0];
	t++;
	blabel[cur_label - 1][0] = t;
	blabel[cur_label - 1][t] = curr_op;
	curr_op += 3;
	opcode[gotoaddr] = curr_op;
	opcode[gotoaddr + 1] = curr_op >> 8;
	opcode[gotoaddr + 2] = curr_op >> 16;
	cur_label--;
	switch_level--;
	if (switch_level < 0)
		serror(6, tok.line);
	if (switch_level > 0)
		switch_check = cur_label;
	else
		switch_check = 0;
	t = case_addr[switch_level][0];
	for (i = 1; i <= t; i++)
	{
		long cv;
		cv = case_addr[switch_level][i];
		case_val = case_id[switch_level][i];
		opcode[curr_op] = LVLONG;
		curr_op++;
		opcode[curr_op] = switch_var;
		curr_op++;
		opcode[curr_op] = switch_var >> 8;
		curr_op++;
		if (RamBits > 16)
		{
			opcode[curr_op] = switch_var >> 16;
			curr_op++;
		}
		if (case_val >= -32768 && case_val < 32768)
		{
			opcode[curr_op] = TK_QEQU;
			curr_op++;
			opcode[curr_op] = case_val;
			curr_op++;
			opcode[curr_op] = case_val >> 8;
			curr_op++;
		}
		else
		{
			opcode[curr_op] = CONLONG;
			curr_op++;
			opcode[curr_op] = case_val;
			curr_op++;
			opcode[curr_op] = case_val >> 8;
			curr_op++;
			opcode[curr_op] = case_val >> 16;
			curr_op++;
			opcode[curr_op] = case_val >> 24;
			curr_op++;
			opcode[curr_op] = TK_EQL;
			curr_op++;
		}
		opcode[curr_op] = TK_pop;
		curr_op++;
		opcode[curr_op] = TK_JMPN;
		curr_op++;
		opcode[curr_op] = cv;
		curr_op++;
		opcode[curr_op] = cv >> 8;
		curr_op++;
		opcode[curr_op] = cv >> 16;
		curr_op++;
	}
	if (case_addr[switch_level][MAX_CASE_ID - 1])
	{
		case_vadr = case_addr[switch_level][MAX_CASE_ID - 1];
		opcode[curr_op] = TK_JMP;
		curr_op++;
		opcode[curr_op] = case_vadr;
		curr_op++;
		opcode[curr_op] = case_vadr >> 8;
		curr_op++;
		opcode[curr_op] = case_vadr >> 16;
		curr_op++;
	}
	t = blabel[cur_label][0];
	for (i = 1; i <= t; i++)
	{
		opcode[blabel[cur_label][i]] = curr_op;
		opcode[blabel[cur_label][i] + 1] = curr_op >> 8;
		opcode[blabel[cur_label][i] + 2] = curr_op >> 16;
	}
	if (last_addr < curr_op)
	{
		last_addr = curr_op;
	}
}

void _case()
{
	long t, val, i;

	if (!switch_level)
		serror(76, tok.line);
	if (get_const_eval(0) != 0)
	{
		serror(77, tok.line);
	}
	val = ce_val;
	get_token();
	if (tok.name[0] != ':')
		serror(7, tok.line);
	t = case_id[switch_level - 1][0];
	for (i = 1; i <= t; i++)
	{
		if (val == case_id[switch_level - 1][i])
		{
			serror(46, tok.line);
		}
	}
	t = case_id[switch_level - 1][0];
	t++;
	case_id[switch_level - 1][0] = t;
	if (t >= MAX_CASE_ID - 1)
		serror(79, tok.line);
	case_id[switch_level - 1][t] = val;
	t = case_addr[switch_level - 1][0];
	t++;
	case_addr[switch_level - 1][0] = t;
	case_addr[switch_level - 1][t] = curr_op;
}

void _default()
{
	if (!switch_level)
		serror(76, tok.line);
	get_token();
	if (tok.name[0] != ':')
		serror(7, tok.line);
	if (case_addr[switch_level - 1][MAX_CASE_ID - 1])
	{
		serror(46, tok.line);
	}
	case_addr[switch_level - 1][MAX_CASE_ID - 1] = curr_op;
}

void keyfor()
{
	long have2, have3;
	long s2, s3, blank2, loopaddr, i, t;
	long t_currop, t_len;

	get_token();
	if (tok.name[0] != '(')
		serror(7, tok.line);
	get_token();
	if (tok.name[0] != ';')
	{
		if (tok.type == TYPE)
		{
			declvar(0);
		}
		else
		{
			put_token();
			can_local_var = 1;
			if (allow_local_anywhere)
				can_local_var = 2;
			do
			{
				is_eval_alone = 1;
				eval();
				is_eval_alone = 0;
			} while (tok.name[0] == ',');
		}
		if (tok.name[0] != ';')
			serror(12, tok.line);
	}
	get_token();
	s2 = curr_op;
	if (tok.name[0] != ';')
	{
		have2 = 1;
		put_token();
		eval();
		if (tok.name[0] != ';')
			serror(12, tok.line);
		opcode[curr_op] = TK_JMPE;
		curr_op++;
		blank2 = curr_op;
		curr_op += 3;
	}
	else
	{
		have2 = 0;
	}
	get_token();
	if (tok.name[0] != ')')
	{
		have3 = 1;
		t_currop = curr_op;
		cur_for++;
		curr_op = MAX_CODE - cur_for * 1024;
		put_token();
		do
		{
			is_eval_alone = 1;
			eval();
			is_eval_alone = 0;
		} while (tok.name[0] == ',');
		if (tok.name[0] != ')')
			serror(12, tok.line);
		t_len = curr_op - (MAX_CODE - cur_for * 1024);
		curr_op = t_currop;
	}
	else
	{
		have3 = 0;
	}
	if (cur_label >= MAX_LABEL)
		serror(55, tok.line);
	clabel[cur_label][0] = 0;
	blabel[cur_label][0] = 0;
	cur_label++;
	s3 = curr_op;
	code();
	if (have3)
	{
		loopaddr = curr_op;
		for (i = 0; i < t_len; i++)
			opcode[curr_op + i] = opcode[MAX_CODE - cur_for * 1024 + i];
		curr_op += t_len;
		cur_for--;
	}
	else
	{
		if (have2)
			loopaddr = s2;
		else
			loopaddr = s3;
	}
	last_goto = curr_op;
	opcode[curr_op] = TK_JMP;
	curr_op++;
	opcode[curr_op] = s2;
	curr_op++;
	opcode[curr_op] = s2 >> 8;
	curr_op++;
	opcode[curr_op] = s2 >> 16;
	curr_op++;
	if (have2)
	{
		opcode[blank2] = curr_op;
		opcode[blank2 + 1] = curr_op >> 8;
		opcode[blank2 + 2] = curr_op >> 16;
	}
	cur_label--;
	t = clabel[cur_label][0];
	for (i = 1; i <= t; i++)
	{
		opcode[clabel[cur_label][i]] = loopaddr;
		opcode[clabel[cur_label][i] + 1] = loopaddr >> 8;
		opcode[clabel[cur_label][i] + 2] = loopaddr >> 16;
	}
	t = blabel[cur_label][0];
	for (i = 1; i <= t; i++)
	{
		opcode[blabel[cur_label][i]] = curr_op;
		opcode[blabel[cur_label][i] + 1] = curr_op >> 8;
		opcode[blabel[cur_label][i] + 2] = curr_op >> 16;
	}
	if (have2 || t >= 1)
	{
		if (last_addr < curr_op)
		{
			last_addr = curr_op;
		}
	}
}

void keywhile()
{
	long ifaddr, loopaddr, i, t;
	long val;

	get_token();
	if (tok.name[0] != '(')
		serror(7, tok.line);
	loopaddr = curr_op;
	if (get_const_eval(1) == 0)
	{
		val = ce_val;
		curr_op = loopaddr;
		get_token();
		if (tok.name[0] != ')')
			serror(12, tok.line);
		ifaddr = 0;
		if (val == 0)
		{
			opcode[curr_op] = TK_JMP;
			curr_op++;
			ifaddr = curr_op;
			curr_op += 3;
		}
	}
	else
	{
		opcode[curr_op] = TK_pop;
		curr_op++;
		get_token();
		if (tok.name[0] != ')')
			serror(12, tok.line);
		val = 0;
		opcode[curr_op] = TK_JMPE;
		curr_op++;
		ifaddr = curr_op;
		curr_op += 3;
	}
	if (cur_label >= MAX_LABEL)
		serror(55, tok.line);
	clabel[cur_label][0] = 0;
	blabel[cur_label][0] = 0;
	cur_label++;
	code();
	last_goto = curr_op;
	opcode[curr_op] = TK_JMP;
	curr_op++;
	opcode[curr_op] = loopaddr;
	curr_op++;
	opcode[curr_op] = loopaddr >> 8;
	curr_op++;
	opcode[curr_op] = loopaddr >> 16;
	curr_op++;
	if (ifaddr)
	{
		opcode[ifaddr] = curr_op;
		opcode[ifaddr + 1] = curr_op >> 8;
		opcode[ifaddr + 2] = curr_op >> 16;
	}
	cur_label--;
	t = clabel[cur_label][0];
	for (i = 1; i <= t; i++)
	{
		opcode[clabel[cur_label][i]] = loopaddr;
		opcode[clabel[cur_label][i] + 1] = loopaddr >> 8;
		opcode[clabel[cur_label][i] + 2] = loopaddr >> 16;
	}
	t = blabel[cur_label][0];
	for (i = 1; i <= t; i++)
	{
		opcode[blabel[cur_label][i]] = curr_op;
		opcode[blabel[cur_label][i] + 1] = curr_op >> 8;
		opcode[blabel[cur_label][i] + 2] = curr_op >> 16;
	}
	if (ifaddr || t >= 1)
	{
		if (last_addr < curr_op)
		{
			last_addr = curr_op;
		}
	}
}

void keydo()
{
	long loopaddr, cmpaddr, i, t;
	long val, rec_addr;

	loopaddr = curr_op;
	if (cur_label >= MAX_LABEL)
		serror(55, tok.line);
	clabel[cur_label][0] = 0;
	blabel[cur_label][0] = 0;
	cur_label++;
	code();
	cmpaddr = curr_op;
	get_token();
	if (tok.name[0] != WHILE)
		serror(7, tok.line);
	get_token();
	if (tok.name[0] != '(')
		serror(7, tok.line);
	rec_addr = curr_op;
	if (get_const_eval(1) == 0)
	{
		val = ce_val;
		curr_op = rec_addr;
		get_token();
		if (tok.name[0] != ')')
			serror(12, tok.line);
		if (val)
		{
			last_goto = curr_op;
			opcode[curr_op] = TK_JMP;
			curr_op++;
			opcode[curr_op] = loopaddr;
			curr_op++;
			opcode[curr_op] = loopaddr >> 8;
			curr_op++;
			opcode[curr_op] = loopaddr >> 16;
			curr_op++;
		}
	}
	else
	{
		opcode[curr_op] = TK_pop;
		curr_op++;
		get_token();
		if (tok.name[0] != ')')
			serror(12, tok.line);
		val = 0;
		opcode[curr_op] = TK_JMPN;
		curr_op++;
		opcode[curr_op] = loopaddr;
		curr_op++;
		opcode[curr_op] = loopaddr >> 8;
		curr_op++;
		opcode[curr_op] = loopaddr >> 16;
		curr_op++;
	}
	cur_label--;
	t = clabel[cur_label][0];
	for (i = 1; i <= t; i++)
	{
		opcode[clabel[cur_label][i]] = cmpaddr;
		opcode[clabel[cur_label][i] + 1] = cmpaddr >> 8;
		opcode[clabel[cur_label][i] + 2] = cmpaddr >> 16;
	}
	t = blabel[cur_label][0];
	for (i = 1; i <= t; i++)
	{
		opcode[blabel[cur_label][i]] = curr_op;
		opcode[blabel[cur_label][i] + 1] = curr_op >> 8;
		opcode[blabel[cur_label][i] + 2] = curr_op >> 16;
	}
	if (val == 0 || t >= 1)
	{
		if (last_addr < curr_op)
		{
			last_addr = curr_op;
		}
	}
}

void keyif()
{
	long ifaddr, elseaddr;

	get_token();
	if (tok.name[0] != '(')
		serror(7, tok.line);
	eval();
	if (tok.name[0] != ')')
		serror(12, tok.line);
	opcode[curr_op] = TK_JMPE;
	curr_op++;
	ifaddr = curr_op;
	curr_op += 3;
	code();
	get_token();
	if (tok.name[0] == ELSE)
	{
		opcode[curr_op] = TK_JMP;
		curr_op++;
		elseaddr = curr_op;
		curr_op += 3;
		opcode[ifaddr] = curr_op;
		opcode[ifaddr + 1] = curr_op >> 8;
		opcode[ifaddr + 2] = curr_op >> 16;
		code();
		opcode[elseaddr] = curr_op;
		opcode[elseaddr + 1] = curr_op >> 8;
		opcode[elseaddr + 2] = curr_op >> 16;
	}
	else
	{
		put_token();
		opcode[ifaddr] = curr_op;
		opcode[ifaddr + 1] = curr_op >> 8;
		opcode[ifaddr + 2] = curr_op >> 16;
	}
	if (last_addr < curr_op)
	{
		last_addr = curr_op;
	}
}

void keygoto()
{
	long t;

	get_token();
	if (tok.type != ID)
		serror(7, tok.line);
	opcode[curr_op] = TK_JMP;
	curr_op++;
	t = find_xvar(tok.name);
	if (t == -1)
	{
		strcpy(xlabel[cur_xlabel].name, tok.name);
		xlabel[cur_xlabel].vadr = curr_op;
		xlabel[cur_xlabel].line = tok.line;
		cur_xlabel++;
		curr_op += 3;
	}
	else
	{
		last_goto = curr_op - 1;
		opcode[curr_op] = xvar[t].vadr;
		curr_op++;
		opcode[curr_op] = xvar[t].vadr >> 8;
		curr_op++;
		opcode[curr_op] = xvar[t].vadr >> 16;
		curr_op++;
		if (last_addr < xvar[t].vadr)
		{
			last_addr = xvar[t].vadr;
		}
	}
	get_token();
	if (tok.name[0] != ';')
		serror(12, tok.line);
}
