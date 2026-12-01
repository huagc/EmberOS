/*
 * Top-level statement dispatcher, ported from lc's main.c code().
 */

void code()
{
	long t;

	get_token();
	if (tok.name[0] == '{')
	{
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
		return;
	}
	if (tok.type == FEND)
	{
		endcode = 1;
		return;
	}
	if (tok.name[0] == ';')
		return;
	curr_line = tok.line;
	if (tok.type == TYPE || (tok.type == KEYWORD || tok.name[0] == STRUCT))
	{
		;
	}
	else
	{
		if (can_local_var != 2)
			can_local_var = 0;
	}
	if (tok.type == DELIMITER || tok.type == ICON || tok.type == ID)
	{
		if (!in_func)
			serror(25, tok.line);
		if (tok.type == ID)
		{
			get_token();
			put_token();
			if (tok.name[0] == ':')
			{
				put_token();
				get_token();
				if (find_xvar(tok.name) != -1)
					serror(46, tok.line);
				if (cur_xvar >= MAX_XVAR)
					serror(55, tok.line);
				strcpy(xvar[cur_xvar].name, tok.name);
				xvar[cur_xvar].vadr = curr_op;
				cur_xvar++;
				get_token();
				return;
			}
			put_token();
			get_token();
			t = find_var(tok.name);
			if (t == -1)
			{
				t = sys_func(tok.name);
				if (t)
				{
					if (sysvoid[t - TK_PUTCHAR])
					{
						debugline();
						void_in_func(t);
						get_token();
						if (tok.name[0] != ';')
							serror(12, tok.line);
						return;
					}
				}
				else
					serror(17, tok.line);
			}
			else if (t < 0x4000)
			{
				if (var[t].param[0] >= 0x100 && var[t].type == 0)
				{
					debugline();
					void_out_func(t);
					get_token();
					if (tok.name[0] != ';')
						serror(12, tok.line);
					return;
				}
			}
		}
		put_token();
		debugline();
		do
		{
			is_eval_alone = 1;
			eval();
			is_eval_alone = 0;
		} while (tok.name[0] == ',');
		if (tok.name[0] != ';')
			serror(12, tok.line);
		return;
	}
	if (tok.type == TYPE)
	{
		if (in_func)
		{
			if (!can_local_var)
			{
				serror(39, tok.line);
			}
			declvar(0);
			if (tok.name[0] != ';')
				serror(12, tok.line);
		}
		else
			declare();
		return;
	}
	if (tok.type == KEYWORD)
	{
		debugline();
		if (tok.name[0] == SWITCH)
		{
			if (!in_func)
				serror(25, tok.line);
			_switch();
		}
		else if (tok.name[0] == CASE)
		{
			if (!in_func)
				serror(25, tok.line);
			_case();
		}
		else if (tok.name[0] == DEFAULT)
		{
			if (!in_func)
				serror(25, tok.line);
			_default();
		}
		else if (tok.name[0] == FOR)
		{
			if (!in_func)
				serror(25, tok.line);
			keyfor();
		}
		else if (tok.name[0] == WHILE)
		{
			if (!in_func)
				serror(25, tok.line);
			keywhile();
		}
		else if (tok.name[0] == DO)
		{
			if (!in_func)
				serror(25, tok.line);
			keydo();
		}
		else if (tok.name[0] == RETURN)
		{
			if (!in_func)
				serror(25, tok.line);
			if (var[cur_func].type)
			{
				get_token();
				if (tok.name[0] == ';')
					serror(41, tok.line);
				put_token();
				eval0();
				get_token();
				if (tok.name[0] != ';')
					serror(12, tok.line);
				if (!strcmp(var[cur_func].name, "main"))
				{
					opcode[curr_op] = TK_EXIT;
					curr_op++;
				}
				else
				{
					opcode[curr_op] = TK_SUBBP;
					curr_op++;
				}
			}
			else
			{
				get_token();
				if (tok.name[0] != ';')
					serror(40, tok.line);
				if (!strcmp(var[cur_func].name, "main"))
				{
					opcode[curr_op] = TK_EXIT;
					curr_op++;
				}
				else
				{
					opcode[curr_op] = TK_SUBBP;
					curr_op++;
				}
			}
		}
		else if (tok.name[0] == CONTINUE)
		{
			if (!in_func)
				serror(25, tok.line);
			if (cur_label < 1)
				serror(31, tok.line);
			if (switch_check > 0 && switch_check == cur_label)
				serror(31, tok.line);
			opcode[curr_op] = TK_JMP;
			curr_op++;
			t = clabel[cur_label - 1][0];
			t++;
			clabel[cur_label - 1][0] = t;
			clabel[cur_label - 1][t] = curr_op;
			curr_op += 3;
			get_token();
			if (tok.name[0] != ';')
				serror(12, tok.line);
		}
		else if (tok.name[0] == BREAK)
		{
			if (!in_func)
				serror(25, tok.line);
			if (cur_label < 1)
				serror(67, tok.line);
			opcode[curr_op] = TK_JMP;
			curr_op++;
			t = blabel[cur_label - 1][0];
			t++;
			blabel[cur_label - 1][0] = t;
			blabel[cur_label - 1][t] = curr_op;
			curr_op += 3;
			get_token();
			if (tok.name[0] != ';')
				serror(12, tok.line);
		}
		else if (tok.name[0] == IF)
		{
			if (!in_func)
				serror(25, tok.line);
			keyif();
		}
		else if (tok.name[0] == GOTO)
		{
			if (!in_func)
				serror(25, tok.line);
			keygoto();
		}
		else if (tok.name[0] == STRUCT)
		{
			if (in_func)
			{
				if (!can_local_var)
				{
					serror(39, tok.line);
				}
				keystruct(1);
			}
			else
			{
				keystruct(0);
			}
		}
		else if (tok.name[0] == PUSH_ARGS)
		{
			get_token();
			if (tok.name[0] != '(')
				serror(7, tok.line);
			do
			{
				eval0();
				get_token();
			} while (tok.name[0] == ',');
			if (tok.name[0] != ')')
				serror(6, tok.line);
			get_token();
			if (tok.name[0] != ';')
				serror(12, tok.line);
		}
		else if (tok.name[0] == PFUNC)
		{
			if (in_func)
			{
				serror(45, tok.line);
			}
			else
			{
				get_token();
				is_pfunc = 1;
				declare();
				is_pfunc = 0;
			}
		}
		else if (tok.name[0] == EXTERN)
		{
			;
		}
		else
		{
			serror(7, tok.line);
		}
		return;
	}
	serror(5, tok.line);
}
