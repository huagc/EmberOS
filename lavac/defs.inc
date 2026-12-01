/*
 * lavac - the LavaX compiler, written in LavaX.
 *
 * A faithful port of lc's lavaCC front end (reference/lcc/lavaCC, GPLv3).
 * Every integer is a 32-bit LavaX long so the arithmetic matches the C
 * original's 32-bit int; char arrays hold source bytes and strings exactly
 * like the C code's unsigned char buffers.
 *
 * Buffer sizes are smaller than lc's where that cannot change emitted
 * bytecode for programs that fit. The tables that decide opcode values and
 * system-call numbers are generated from lc's own headers (opcodes.inc,
 * tables.inc).
 */

#include "opcodes.inc"

#ifdef LAVAC_DEVICE
#define MAX_TOK          24
#define MAX_CON          64
#define MAX_CODE         24576
#define MAX_VAR          96
#define MAX_XVAR         8
#define MAX_STRUCT       1
#define MAX_BBLANK       32
#define MAX_WATCH        1
#define MAX_CASE_ID      16
#define MAX_LABEL        8
#define MAX_LABEL_ENTRY  4
#define MAX_PROG         32768
#define TOKEN_NAME       128
#define TEMP_MAX         64
#define TEMP_POOL        2048
#define VAR_PARAM_MAX    6
#define MEMBER_PARAM_MAX 6
#define CON_NAME         24
#define XVAR_NAME        24
#define INITVAR_MAX      1024
#define PRESET_MAX       512
#else
#define MAX_TOK          24
#define MAX_CON          512
#define MAX_CODE         131072
#define MAX_VAR          384
#define MAX_XVAR         128
#define MAX_STRUCT       12
#define MAX_BBLANK       512
#define MAX_WATCH        16
#define MAX_CASE_ID      128
#define MAX_LABEL        32
#define MAX_LABEL_ENTRY  64
#define MAX_PROG         262144
#define TOKEN_NAME       256
#define TEMP_MAX         256
#define TEMP_POOL        32768
#define VAR_PARAM_MAX    10
#define MEMBER_PARAM_MAX 10
#define CON_NAME         32
#define XVAR_NAME        32
#define INITVAR_MAX      16384
#define PRESET_MAX       4096
#endif
#define TOK_TEXT_MAX     (TOKEN_NAME - 4)

#define VAR_START_ADDR   0x2000
#define VAR_END_ADDR     0xf000
#define RAM_END_ADDR     0x6C00

struct Token
{
	long type;
	long val;
	long line;
	long cur_inc;
	char name[TOKEN_NAME];
};

struct Symbol
{
	long val;
	long type;
	long name_off;
	long flags;
};

struct Var
{
	long type;
	long bytes;
	long vadr;
	long func_id;
	long param[VAR_PARAM_MAX];
	long attrib[VAR_PARAM_MAX];
	char name[32];
	long type0;
};

struct XVar
{
	char name[XVAR_NAME];
	long vadr;
	long line;
};

struct StructMember
{
	long type;
	long bytes;
	long vadr;
	long param[MEMBER_PARAM_MAX];
	char name[32];
	long type0;
};

struct StructDef
{
	struct StructMember member[32];
	long bytes;
	long members;
	char name[32];
};

struct BackBlank
{
	long blank;
	long var;
};

struct Watch
{
	char name[65];
	char format[8];
	long vadr;
	long bytes;
};

struct Con
{
	char name[CON_NAME];
	long val;
	long type;
};

struct RInc
{
	long type;
	long sym;
	long len;
	long val;
};

#include "tables.inc"

/* ---- global tables ---------------------------------------------------- */

struct Token toks[MAX_TOK];
struct Token tok;
struct Symbol temp_guard[4];
struct Symbol TEMP[TEMP_MAX];
struct Var var[MAX_VAR];
struct XVar xvar[MAX_XVAR];
struct XVar xlabel[MAX_XVAR];
struct StructDef dstruct[MAX_STRUCT];
struct BackBlank bblank[MAX_BBLANK];
struct Watch watch[MAX_WATCH];
struct Con con[MAX_CON];
struct RInc r_inc[16];
struct Symbol temp_syms[TEMP_MAX];
long temp_rec[TEMP_MAX];
char temp_str_pool[TEMP_POOL];
long temp_str_top;

char prog[MAX_PROG];
char initvar[INITVAR_MAX];
char preset_string[PRESET_MAX];
char opcode[MAX_CODE];
long gbk_fp;
long gbk_loaded;

/* Double-float state used by the lexer to reproduce lc's double parsing. */
float dd_xh, dd_xl;
float dd_yh, dd_yl;
float dd_ah, dd_al;
float lex_fh, lex_fl;
float lex_dh, lex_dl;
float dd_p32, dd_n32, dd_p100, dd_n100, dd_inf;

long case_id[10][MAX_CASE_ID];
long case_addr[10][MAX_CASE_ID];
long clabel[MAX_LABEL][MAX_LABEL_ENTRY];
long blabel[MAX_LABEL][MAX_LABEL_ENTRY];
long que_jmp[10];
long que_jmpe[10];
long _arg_ptr[256];
long near_var_type1[32];
long near_star1[32];

char func_name[32];

/* ---- compiler state --------------------------------------------------- */

long debug;
long debug_verbose;
long generate_ldb;
long have_err;

long curr_op;
long cur_label;
long curr_line;
long cur_for;

long all_in_ram;
long have_set_graph;
long ScreenWidth;
long ScreenHeight;
long ColorBit;
long PenType;
long RamBits;
long AutoScreen;

long endcode;
long have_func;
long in_func;
long allow_local_anywhere;

long last_addr;
long last_goto;

long is_eval_alone;
long is_pfunc;
long can_local_var;

long main_addr;
long main_blank;
long cur_func;
long load_blank;

long var_addr;
long tvar_addr;
long cur_var;
long cur_xvar;
long cur_xlabel;
long cur_struct;
long cur_funcid;
long cur_bblank;

long golbal_var_op;
long initvar_op;
long max_preset_len;
long max_total_sym;
long max_tok_name;
long local_var_op;

long total_sym;

long preset_length;
long source_encoding;
long is_lava1;

long in_pre;
long is_include;
long cur_con;
long sys_cons;
long cur_watch;

long switch_level;
long switch_check;

long qsub_qadd_op;
long _ff;
long ce_val;

long con_cal_f;
long emit_str_vadr;
float i2f(long i);
long f2i(float f);
long fold_lshift(long xx, long yy);
long fold_rshift(long xx, long yy);
long utf8_to_gb(char utf8[], char gb[]);
void copy_tail(char dst[], char src[], long from);

/* emit_target: 0 = opcode/curr_op, 1 = initvar/initvar_op */
long emit_to_init;
long eop;

/* exp.c state */
long find_var_type;
long near_var_index;
long near_var_type2;
long near_star2;
long first_ptr;
long is_star;
long expr_lev;
long r_inc_index;
long r_inc_pos;
long r_inc_count;
long que_level;
long sif[20];
long cur_sif;
long sif_flag;

/* lexer state */
long rcp;
long cur_tok;
long tok_num;
long line;
long cur_inc;

/* ---- prototypes ------------------------------------------------------- */

void lavac_init();
void serror(long err, long errline);
void swarning(long err, long errline);
void debugline();
void cexit();
void code();
void lavac_main();

long read_token(long i);
void token_init();
void put_token();
void del_token();
void get_tokenx();
void get_token();
void get_tokenv();
void include();
void set_line(long v);

long find_con(char name[]);
void del_con(long t);
void con_init();
long con_token();
void conlv0();
void conlv1();
void conlv2();
void conlv3();
void conlv4();
void conlv5();
void conlv6();
void conexpr();
long coneval();
long con_cal(long a, long b, long fa, long fb, long c);
void pre_ctrl();
long find_else();

long edit_addr(long vadr, long bytes);
void debugfunc();
void eput(long v);
void epoke(long pos, long v);
long eget(long pos);
long emit_preset_data(long vadr, char data[], long len);
long copy_literal_bytes(char buf[], long buf_size);
long emit_char_array_literal_bytes(long limit, long grow_array);
long emit_global_string_literal();
long emit_global_ptr_value(long vadr, long val);
void emit_local_ptr_array_assign(long var_id, long index);
void emit_string_temp_from_token();
void emit_const_long_temp_from_token();
long count_brace_init_items();
void init_local_ptr_array(long var_id, long unsized_array);
long find_struct(char name[]);
long find_member(char name[], long snum);
long find_var(char name[]);
void del_local();
long find_xvar(char name[]);
void golbal_var_update();
void local_var_update();
void keyfunc();
void decvar();
long declvar(long flag);
void declare();
void sdefine();
long keystruct(long flag);

void _switch();
void _case();
void _default();
void keyfor();
void keywhile();
void keydo();
void keyif();
void keygoto();

long get_bytes(long val);
long sys_func(char name[]);
long get_system_func(char name[]);
long get_math_func(char name[]);
void val_in_func(long fnum);
void val_system_func(long fnum);
void val_math_func(long fnum);
long val_out_func(long fnum);
void xstruct(long count, long var_id, long flag);
void struct_var(long t, long flag);
void struct_lvar(long t, long flag);
void suzu_var(long t, long flag);
void suzu_lvar(long t, long flag);
long is_n2(long x);
long get_ptr(long t);
void cvar(long flag);
void lv0();
void lv1();
void lv2();
void lv3();
void lv4();
void lv5();
void lv6();
void lv6_5();
void lv7();
void expr();
void eval();
void eval0();
void symdel(long x);
void jianhua();
void jiasu();
void let();
void ins_sym(long id, long sym);
void sym_cal(long a, long b, long c);
void sym_cal0(long a, long c);
void type_change();
void temp_copy(long dst, long src);
void temp_store_string(char s[], long len);
void temp_move(long dst, long src, long count);
void check_ptr(long arg1, long arg2);
void lex_int_dd(long start, long stop);
long f_special(float a);
void dd_split_a(float a);
void dd_split_b(float a);
void dd_add(float ah, float al, float bh, float bl);
void dd_mul_small(float ah, float al, long n);
void dd_div10(float ah, float al);
void arm_youhua();
void exp_make_code();
long get_const_eval(long makecode);
void void_in_func(long fnum);
long void_out_func(long fnum);
