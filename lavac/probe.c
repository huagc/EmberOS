/* Language probe for the self-hosted LavaX compiler.
 *
 * Exercises the constructs the compiler port needs: global struct arrays,
 * 32-bit long arithmetic, float bit punning, array/struct-member arguments,
 * recursion and file I/O. Writes results to result.bin (little-endian longs).
 */
#width 320
#height 240
#color 8
#ram24

struct P
{
	int a;
	long b;
	char name[8];
};

struct P ps[4];
long out[16];
char buf[64];
int fp;
int idx;

float i2f(long i)
{
	return *(float*)&i;
}

long f2i(float f)
{
	return *(long*)&f;
}

long add(long x, long y)
{
	return x + y;
}

long fact(long n)
{
	if (n <= 1)
		return 1;
	return n * fact(n - 1);
}

void put(long v)
{
	out[idx] = v;
	idx++;
}

void main()
{
	long v;
	int i;

	idx = 0;
	for (i = 0; i < 16; i++)
		out[i] = 0;

	ps[2].a = 7;
	ps[2].b = 0x12345678;
	strcpy(ps[2].name, "hello");

	put(ps[2].a);
	put(ps[2].b);
	put(add(0x7fffffff, 1));
	put(add(0x7fffffff, 0));
	put(0x12345678 >> 8);
	put((long)(0x12345678 & 0xffff));
	put(strcmp(ps[2].name, "hello"));
	put(sizeof(struct P));

	v = i2f(0x3fc00000);
	put(v);
	put(f2i(1.5));
	put(f2i(2.25));

	put(fact(5));

	fp = fopen("probe.bin", "wb");
	if (fp)
	{
		for (i = 0; i < 8; i++)
			buf[i] = 65 + i;
		fwrite(buf, 1, 8, fp);
		fclose(fp);
	}
	fp = fopen("probe.bin", "rb");
	if (fp)
	{
		fread(buf, 1, 8, fp);
		fclose(fp);
	}
	put(buf[0] + buf[7]);

	fp = fopen("result.bin", "wb");
	if (fp)
	{
		fwrite(out, 1, 64, fp);
		fclose(fp);
	}
}
