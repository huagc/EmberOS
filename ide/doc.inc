/*
 * doc.inc - paged document store for the pure-LavaX editor.
 *
 * The document lives in two files next to the tab cache:
 *   tabN.idx : 16-byte header + 8 bytes per line (offset, state, flags)
 *   tabN.dat : 16-byte header + variable-length line records (cap, len, data)
 *
 * Only DOC_CACHE lines are resident in RAM. A line is loaded from the card
 * when it enters the cache and written back when it is evicted, flushed, or
 * the tab is saved. A record that grows is appended at the end of the data
 * file; the old copy becomes garbage and is reclaimed the next time the file
 * is opened. This keeps editing independent of the file size and lets the
 * editor open files much larger than the VM data area.
 */

#define DOC_CACHE 16
#define DOC_LINE_MAX 512
#define DOC_IO_SIZE 512
#define DOC_ENTRY_SIZE 8
#define DOC_ENTRY_BATCH 32
#define DOC_IMP_BUF 1024
#define DOC_MAX_EDIT (DOC_LINE_MAX - 1)

char doc_idx_fp;
char doc_dat_fp;
long doc_lines;
long doc_data_end;
long doc_garbage;
long doc_entry_off;
int doc_entry_state;
int doc_entry_flags;
long doc_cache_line[DOC_CACHE];
int doc_cache_len[DOC_CACHE];
int doc_cache_state[DOC_CACHE];
char doc_cache_dirty[DOC_CACHE];
char doc_cache_trunc[DOC_CACHE];
char doc_cache_text[DOC_CACHE][DOC_LINE_MAX];
addr doc_cache_p;
char doc_io[DOC_IO_SIZE + 1];
addr doc_io_p;
char doc_path_idx[32];
char doc_path_dat[32];
char doc_entry_buf[DOC_ENTRY_SIZE * DOC_ENTRY_BATCH];
addr doc_entry_buf_p;
int doc_entry_n;
long doc_entry_start;
char doc_imp_buf[DOC_IMP_BUF];
addr doc_imp_buf_p;
long doc_imp_base;
int doc_imp_n;
char doc_imp_line[DOC_LINE_MAX];
addr doc_imp_line_p;
char doc_hdr[8];
addr doc_hdr_p;
char doc_chunk[DOC_IO_SIZE];
addr doc_chunk_p;
long doc_imp_rec;
long doc_imp_len;
int doc_imp_long;
int doc_imp_chunk_n;
int doc_dirty_count;
char doc_header_dirty;
int doc_out_n;
char doc_out_buf[DOC_IO_SIZE];
addr doc_out_buf_p;
int doc_import_state;
/* Set when an edit changes a block-comment state; the editor redraws from
 * that line to the bottom of the view so later lines pick up the new colour. */
long doc_state_dirty;

void doc_flush_slot(int slot);
void doc_flush_all();
long doc_record_append(addr text, long len, long cap);
void doc_entry_insert(long n, long off, int state);

/* ------------------------------------------------------------ primitives */

long doc_u32(addr p)
{
    long v;
    long b;

    v = *(p) & 255;
    b = *(p + 1) & 255;
    v = v | (b << 8);
    b = *(p + 2) & 255;
    v = v | (b << 16);
    b = *(p + 3) & 255;
    v = v | (b << 24);
    return v;
}

int doc_u16(addr p)
{
    long v;
    long b;

    v = *(p) & 255;
    b = *(p + 1) & 255;
    v = v | (b << 8);
    return (int)v;
}

void doc_put_u32(addr p, long v)
{
    *(p) = v & 255;
    *(p + 1) = (v >> 8) & 255;
    *(p + 2) = (v >> 16) & 255;
    *(p + 3) = (v >> 24) & 255;
}

void doc_put_u16(addr p, int v)
{
    *(p) = v & 255;
    *(p + 1) = (v >> 8) & 255;
}

int doc_cache_index(long n)
{
    long q;

    q = n / DOC_CACHE;
    return (int)(n - q * DOC_CACHE);
}

int doc_write_all(char fp, addr buf, int len)
{
    int done;
    int n;

    done = 0;
    while (done < len) {
        n = fwrite(buf + done, 1, len - done, fp);
        if (n <= 0) return 0;
        done = done + n;
    }
    return 1;
}

int doc_read_all(char fp, addr buf, int len)
{
    int done;
    int n;

    done = 0;
    while (done < len) {
        n = fread(buf + done, 1, len - done, fp);
        if (n <= 0) return 0;
        done = done + n;
    }
    return 1;
}

addr doc_cache_slot(int slot)
{
    return doc_cache_p + slot * DOC_LINE_MAX;
}

void doc_init()
{
    doc_state_dirty = -1;
    doc_cache_p = doc_cache_text;
    doc_io_p = doc_io;
    doc_entry_buf_p = doc_entry_buf;
    doc_imp_buf_p = doc_imp_buf;
    doc_imp_line_p = doc_imp_line;
    doc_hdr_p = doc_hdr;
    doc_chunk_p = doc_chunk;
    doc_out_buf_p = doc_out_buf;
}

/* --------------------------------------------------------------- storage */

void doc_make_paths(addr base)
{
    strcpy(doc_path_idx, base);
    strcat(doc_path_idx, ".idx");
    strcpy(doc_path_dat, base);
    strcat(doc_path_dat, ".dat");
}

void doc_cache_reset()
{
    int i;

    for (i = 0; i < DOC_CACHE; i++) {
        doc_cache_line[i] = -1;
        doc_cache_len[i] = 0;
        doc_cache_state[i] = 0;
        doc_cache_dirty[i] = 0;
        doc_cache_trunc[i] = 0;
    }
    doc_dirty_count = 0;
}

int doc_store_ok()
{
    if (doc_idx_fp == 0) return 0;
    if (doc_dat_fp == 0) return 0;
    return 1;
}

void doc_header_flush()
{
    if (!doc_store_ok()) return;
    doc_put_u32(doc_io_p, doc_lines);
    doc_put_u32(doc_io_p + 4, doc_data_end);
    doc_put_u32(doc_io_p + 8, doc_garbage);
    fseek(doc_idx_fp, 4, 0);
    doc_write_all(doc_idx_fp, doc_io_p, 12);
    doc_header_dirty = 0;
}

/* A brand-new tab still needs one (empty) line record; otherwise the editor
 * has no line to insert into and nothing to draw. */
void doc_init_empty()
{
    long off;

    if (doc_lines > 0) return;
    off = doc_record_append("", 0, 0);
    doc_entry_insert(0, off, 0);
    doc_header_flush();
}

int doc_store_create(addr base)
{
    int i;

    doc_make_paths(base);
    doc_idx_fp = fopen(doc_path_idx, "wb+");
    if (doc_idx_fp == 0) return 0;
    doc_dat_fp = fopen(doc_path_dat, "wb+");
    if (doc_dat_fp == 0) {
        fclose(doc_idx_fp);
        doc_idx_fp = 0;
        return 0;
    }
    for (i = 0; i < 16; i++) *(doc_io_p + i) = 0;
    *(doc_io_p + 0) = 'I';
    *(doc_io_p + 1) = 'D';
    *(doc_io_p + 2) = 'X';
    *(doc_io_p + 3) = '1';
    doc_put_u32(doc_io_p + 4, 0);
    doc_put_u32(doc_io_p + 8, 16);
    doc_put_u32(doc_io_p + 12, 0);
    fseek(doc_idx_fp, 0, 0);
    fwrite(doc_io_p, 1, 16, doc_idx_fp);

    for (i = 0; i < 16; i++) *(doc_io_p + i) = 0;
    *(doc_io_p + 0) = 'D';
    *(doc_io_p + 1) = 'T';
    *(doc_io_p + 2) = 'X';
    *(doc_io_p + 3) = '1';
    fseek(doc_dat_fp, 0, 0);
    fwrite(doc_io_p, 1, 16, doc_dat_fp);

    doc_lines = 0;
    doc_data_end = 16;
    doc_garbage = 0;
    doc_header_dirty = 0;
    doc_cache_reset();
    return 1;
}

int doc_store_open(addr base)
{
    int n;
    int ok;

    doc_make_paths(base);
    doc_idx_fp = fopen(doc_path_idx, "rb+");
    if (doc_idx_fp == 0) return 0;
    doc_dat_fp = fopen(doc_path_dat, "rb+");
    if (doc_dat_fp == 0) {
        fclose(doc_idx_fp);
        doc_idx_fp = 0;
        return 0;
    }
    ok = 0;
    fseek(doc_idx_fp, 0, 0);
    n = fread(doc_io_p, 1, 16, doc_idx_fp);
    if (n == 16) {
        if (*(doc_io_p + 0) == 'I') {
            if (*(doc_io_p + 1) == 'D') {
                if (*(doc_io_p + 2) == 'X') {
                    if (*(doc_io_p + 3) == '1') ok = 1;
                }
            }
        }
    }
    if (ok) {
        doc_lines = doc_u32(doc_io_p + 4);
        doc_data_end = doc_u32(doc_io_p + 8);
        doc_garbage = doc_u32(doc_io_p + 12);
        fseek(doc_dat_fp, 0, 0);
        n = fread(doc_io_p, 1, 4, doc_dat_fp);
        if (n != 4) ok = 0;
    }
    if (ok) {
        if (*(doc_io_p + 0) != 'D') ok = 0;
        if (*(doc_io_p + 1) != 'T') ok = 0;
        if (*(doc_io_p + 2) != 'X') ok = 0;
        if (*(doc_io_p + 3) != '1') ok = 0;
    }
    if (!ok) {
        fclose(doc_idx_fp);
        fclose(doc_dat_fp);
        doc_idx_fp = 0;
        doc_dat_fp = 0;
        doc_lines = 0;
        return 0;
    }
    doc_header_dirty = 0;
    doc_cache_reset();
    return 1;
}

void doc_store_close()
{
    doc_flush_all();
    if (doc_idx_fp != 0) fclose(doc_idx_fp);
    if (doc_dat_fp != 0) fclose(doc_dat_fp);
    doc_idx_fp = 0;
    doc_dat_fp = 0;
    doc_lines = 0;
    doc_cache_reset();
}

void doc_store_delete(addr base)
{
    doc_make_paths(base);
    DeleteFile(doc_path_idx);
    DeleteFile(doc_path_dat);
}

/* ------------------------------------------------------------ line index */

void doc_entry_load(long n)
{
    int got;

    if (!doc_store_ok()) {
        doc_entry_off = 0;
        doc_entry_state = 0;
        doc_entry_flags = 0;
        return;
    }
    fseek(doc_idx_fp, 16 + n * DOC_ENTRY_SIZE, 0);
    got = fread(doc_io_p, 1, DOC_ENTRY_SIZE, doc_idx_fp);
    if (got != DOC_ENTRY_SIZE) {
        doc_entry_off = 0;
        doc_entry_state = 0;
        doc_entry_flags = 0;
        return;
    }
    doc_entry_off = doc_u32(doc_io_p);
    doc_entry_state = *(doc_io_p + 4) & 255;
    doc_entry_flags = *(doc_io_p + 5) & 255;
}

void doc_entry_store(long n, long off, int state, int flags)
{
    if (!doc_store_ok()) return;
    doc_put_u32(doc_io_p, off);
    *(doc_io_p + 4) = state;
    *(doc_io_p + 5) = flags;
    *(doc_io_p + 6) = 0;
    *(doc_io_p + 7) = 0;
    fseek(doc_idx_fp, 16 + n * DOC_ENTRY_SIZE, 0);
    fwrite(doc_io_p, 1, DOC_ENTRY_SIZE, doc_idx_fp);
}

void doc_entry_shift_right(long n)
{
    long i;
    long chunk;

    i = doc_lines;
    while (i > n) {
        chunk = i - n;
        if (chunk > DOC_ENTRY_BATCH) chunk = DOC_ENTRY_BATCH;
        fseek(doc_idx_fp, 16 + (i - chunk) * DOC_ENTRY_SIZE, 0);
        fread(doc_entry_buf_p, 1, (int)(chunk * DOC_ENTRY_SIZE), doc_idx_fp);
        fseek(doc_idx_fp, 16 + (i - chunk + 1) * DOC_ENTRY_SIZE, 0);
        fwrite(doc_entry_buf_p, 1, (int)(chunk * DOC_ENTRY_SIZE), doc_idx_fp);
        i = i - chunk;
    }
}

void doc_entry_shift_left(long n)
{
    long i;
    long chunk;

    i = n + 1;
    while (i < doc_lines) {
        chunk = doc_lines - i;
        if (chunk > DOC_ENTRY_BATCH) chunk = DOC_ENTRY_BATCH;
        fseek(doc_idx_fp, 16 + i * DOC_ENTRY_SIZE, 0);
        fread(doc_entry_buf_p, 1, (int)(chunk * DOC_ENTRY_SIZE), doc_idx_fp);
        fseek(doc_idx_fp, 16 + (i - 1) * DOC_ENTRY_SIZE, 0);
        fwrite(doc_entry_buf_p, 1, (int)(chunk * DOC_ENTRY_SIZE), doc_idx_fp);
        i = i + chunk;
    }
}

void doc_entry_insert(long n, long off, int state)
{
    if (!doc_store_ok()) return;
    doc_entry_shift_right(n);
    doc_entry_store(n, off, state, 0);
    doc_lines++;
    doc_header_dirty = 1;
}

void doc_entry_delete(long n)
{
    if (!doc_store_ok()) return;
    doc_entry_shift_left(n);
    doc_lines--;
    doc_header_dirty = 1;
}

/* ------------------------------------------------------------------ cache */

void doc_record_append_slack(addr text, long len, long cap)
{
    doc_put_u32(doc_io_p, cap);
    doc_put_u32(doc_io_p + 4, len);
    fseek(doc_dat_fp, doc_data_end, 0);
    fwrite(doc_io_p, 1, 8, doc_dat_fp);
    if (len > 0) fwrite(text, 1, (int)len, doc_dat_fp);
    doc_data_end = doc_data_end + 8 + cap;
    doc_header_dirty = 1;
}

long doc_record_append(addr text, long len, long cap)
{
    long off;

    off = doc_data_end;
    doc_record_append_slack(text, len, cap);
    return off;
}

long doc_record_update(long off, addr text, int len)
{
    long cap;
    long newcap;
    int got;

    fseek(doc_dat_fp, off, 0);
    got = fread(doc_io_p, 1, 8, doc_dat_fp);
    if (got != 8) return doc_record_append(text, len, len + 16);
    cap = doc_u32(doc_io_p);
    if (len <= cap) {
        doc_put_u32(doc_io_p, len);
        fseek(doc_dat_fp, off + 4, 0);
        fwrite(doc_io_p, 1, 4, doc_dat_fp);
        if (len > 0) {
            fseek(doc_dat_fp, off + 8, 0);
            fwrite(text, 1, len, doc_dat_fp);
        }
        return off;
    }
    doc_garbage = doc_garbage + 8 + cap;
    doc_header_dirty = 1;
    newcap = len + 16;
    if (newcap < len + (len / 4)) newcap = len + (len / 4);
    return doc_record_append(text, len, newcap);
}

void doc_flush_slot(int slot)
{
    long n;
    long off;
    long newoff;
    addr p;

    if (slot < 0) return;
    if (slot >= DOC_CACHE) return;
    if (doc_cache_dirty[slot] == 0) return;
    n = doc_cache_line[slot];
    if (n < 0) {
        doc_cache_dirty[slot] = 0;
        return;
    }
    if (doc_cache_trunc[slot] == 0) {
        p = doc_cache_slot(slot);
        doc_entry_load(n);
        off = doc_entry_off;
        newoff = doc_record_update(off, p, doc_cache_len[slot]);
        if (newoff != off) doc_entry_store(n, newoff, doc_entry_state, doc_entry_flags);
    }
    doc_cache_dirty[slot] = 0;
    if (doc_dirty_count > 0) doc_dirty_count--;
}

void doc_flush_line(long n)
{
    doc_flush_slot(doc_cache_index(n));
}

void doc_flush_all()
{
    int i;

    for (i = 0; i < DOC_CACHE; i++) doc_flush_slot(i);
    if (doc_header_dirty) doc_header_flush();
}

int doc_dirty_pending()
{
    if (doc_dirty_count > 0) return 1;
    return 0;
}

addr doc_get_line(long n)
{
    int slot;
    addr p;
    long off;
    long len;
    int want;
    int trunc;
    int got;

    slot = doc_cache_index(n);
    if (doc_cache_line[slot] == n) return doc_cache_slot(slot);
    doc_flush_slot(slot);
    doc_entry_load(n);
    off = doc_entry_off;
    fseek(doc_dat_fp, off, 0);
    got = fread(doc_io_p, 1, 8, doc_dat_fp);
    len = 0;
    if (got == 8) len = doc_u32(doc_io_p + 4);
    want = (int)len;
    trunc = 0;
    if (want > DOC_MAX_EDIT) {
        want = DOC_MAX_EDIT;
        trunc = 1;
    }
    p = doc_cache_slot(slot);
    if (want > 0) fread(p, 1, want, doc_dat_fp);
    *(p + want) = 0;
    doc_cache_line[slot] = n;
    doc_cache_len[slot] = want;
    doc_cache_state[slot] = doc_entry_state;
    doc_cache_dirty[slot] = 0;
    doc_cache_trunc[slot] = trunc;
    return p;
}

/*
 * Load the lines [first, first + count) that are not cached yet with batched
 * index reads and block reads of the data file. The editor calls this with
 * one screenful (plus the line above it, whose end state colours the first
 * visible line). On a freshly imported file the records are contiguous, so
 * a whole page costs one index read and one data read instead of two seeks
 * and three reads per line.
 *
 * doc_entry_buf/doc_imp_buf are shared with import and export; prefetching
 * only happens while the editor draws, so the lifetimes never overlap.
 */
void doc_prefetch(long first, int count)
{
    long last;
    long n;
    long off;
    long pf_base;
    int entries;
    int k;
    int pf_n;
    int len;
    int want;
    int trunc;
    int slot;
    int missing;
    addr dst;
    addr hdr;

    if (!doc_store_ok()) return;
    if (count <= 0) return;
    if (first < 0) first = 0;
    last = first + count - 1;
    if (last >= doc_lines) last = doc_lines - 1;
    if (last < first) return;

    missing = 0;
    n = first;
    while (n <= last) {
        if (doc_cache_line[doc_cache_index(n)] != n) {
            missing = 1;
            break;
        }
        n++;
    }
    if (missing == 0) return;

    pf_base = -1;
    pf_n = 0;
    n = first;
    while (n <= last) {
        entries = (int)(last - n + 1);
        if (entries > 16) entries = 16;
        fseek(doc_idx_fp, 16 + n * DOC_ENTRY_SIZE, 0);
        if (!doc_read_all(doc_idx_fp, doc_entry_buf_p, entries * DOC_ENTRY_SIZE)) {
            return;
        }
        for (k = 0; k < entries; k++) {
            slot = doc_cache_index(n + k);
            if (doc_cache_line[slot] == n + k) continue;
            off = doc_u32(doc_entry_buf_p + k * DOC_ENTRY_SIZE);
            if (pf_base < 0 || off < pf_base || off + 8 > pf_base + pf_n) {
                pf_base = off;
                fseek(doc_dat_fp, off, 0);
                pf_n = fread(doc_imp_buf_p, 1, DOC_IMP_BUF, doc_dat_fp);
            }
            if (pf_n < 8) continue;
            hdr = doc_imp_buf_p + (int)(off - pf_base);
            len = (int)doc_u32(hdr + 4);
            want = len;
            trunc = 0;
            if (want > DOC_MAX_EDIT) {
                want = DOC_MAX_EDIT;
                trunc = 1;
            }
            if (off + 8 + want > pf_base + pf_n) {
                pf_base = off;
                fseek(doc_dat_fp, off, 0);
                pf_n = fread(doc_imp_buf_p, 1, DOC_IMP_BUF, doc_dat_fp);
                if (pf_n < 8 + want) continue;
                hdr = doc_imp_buf_p;
                len = (int)doc_u32(hdr + 4);
                want = len;
                trunc = 0;
                if (want > DOC_MAX_EDIT) {
                    want = DOC_MAX_EDIT;
                    trunc = 1;
                }
                if (pf_n < 8 + want) continue;
            }
            doc_flush_slot(slot);
            dst = doc_cache_slot(slot);
            if (want > 0) memcpy(dst, hdr + 8, want);
            *(dst + want) = 0;
            doc_cache_line[slot] = n + k;
            doc_cache_len[slot] = want;
            doc_cache_state[slot] = *(doc_entry_buf_p + k * DOC_ENTRY_SIZE + 4) & 255;
            doc_cache_dirty[slot] = 0;
            doc_cache_trunc[slot] = trunc;
        }
        n = n + entries;
    }
}

int doc_get_len(long n)
{
    int slot;
    long off;
    long len;
    int got;

    slot = doc_cache_index(n);
    if (doc_cache_line[slot] == n) return doc_cache_len[slot];
    doc_entry_load(n);
    off = doc_entry_off;
    fseek(doc_dat_fp, off, 0);
    got = fread(doc_io_p, 1, 8, doc_dat_fp);
    len = 0;
    if (got == 8) len = doc_u32(doc_io_p + 4);
    if (len > DOC_MAX_EDIT) return DOC_MAX_EDIT;
    return (int)len;
}

int doc_read_line_raw(long n, addr buf, int max)
{
    long off;
    long len;
    int want;
    int got;

    *(buf) = 0;
    if (!doc_store_ok()) return 0;
    doc_entry_load(n);
    off = doc_entry_off;
    fseek(doc_dat_fp, off, 0);
    got = fread(doc_io_p, 1, 8, doc_dat_fp);
    len = 0;
    if (got == 8) len = doc_u32(doc_io_p + 4);
    want = (int)len;
    if (want > max) want = max;
    if (want > 0) fread(buf, 1, want, doc_dat_fp);
    *(buf + want) = 0;
    return want;
}

int doc_get_state(long n)
{
    int slot;

    slot = doc_cache_index(n);
    if (doc_cache_line[slot] == n) return doc_cache_state[slot];
    doc_entry_load(n);
    return doc_entry_state;
}

int doc_is_trunc(long n)
{
    int slot;

    slot = doc_cache_index(n);
    if (doc_cache_line[slot] == n) return doc_cache_trunc[slot];
    return 0;
}

void doc_cache_drop_after(long n)
{
    int i;

    for (i = 0; i < DOC_CACHE; i++) {
        if (doc_cache_line[i] > n) {
            doc_flush_slot(i);
            doc_cache_line[i] = -1;
        }
    }
}

void doc_touch(long n)
{
    int slot;

    slot = doc_cache_index(n);
    if (doc_cache_dirty[slot] == 0) {
        doc_cache_dirty[slot] = 1;
        doc_dirty_count++;
    }
}

/* ------------------------------------------------------------------ state */

void doc_recompute_states(long n)
{
    long i;
    int prev;
    int s;
    int old;
    int slot;
    int changed;
    addr p;

    prev = 0;
    if (n > 0) prev = doc_get_state(n - 1);
    i = n;
    changed = 0;
    while (i < doc_lines) {
        p = doc_get_line(i);
        slot = doc_cache_index(i);
        s = syn_state_after(p, prev);
        old = doc_cache_state[slot];
        if (s == old) break;
        doc_entry_load(i);
        doc_entry_store(i, doc_entry_off, s, doc_entry_flags);
        doc_cache_state[slot] = s;
        prev = s;
        changed = 1;
        i++;
        if (i - n > 512) break;
    }
    if (changed) {
        if (doc_state_dirty < 0 || n < doc_state_dirty) doc_state_dirty = n;
    }
}

/* ----------------------------------------------------------- text editing */

int doc_insert_text(long n, int col, addr s, int len)
{
    addr p;
    int l;
    int i;
    int slot;

    if (len <= 0) return 0;
    slot = doc_cache_index(n);
    p = doc_get_line(n);
    if (doc_cache_trunc[slot]) return 0;
    l = doc_cache_len[slot];
    if (col < 0) col = 0;
    if (col > l) col = l;
    if (l + len > DOC_MAX_EDIT) return 0;
    i = l;
    while (i >= col) {
        *(p + i + len) = *(p + i);
        i--;
    }
    for (i = 0; i < len; i++) *(p + col + i) = *(s + i);
    doc_cache_len[slot] = l + len;
    doc_touch(n);
    doc_recompute_states(n);
    return 1;
}

int doc_delete_text(long n, int col, int len)
{
    addr p;
    int l;
    int i;
    int slot;

    if (len <= 0) return 0;
    slot = doc_cache_index(n);
    p = doc_get_line(n);
    if (doc_cache_trunc[slot]) return 0;
    l = doc_cache_len[slot];
    if (col < 0) col = 0;
    if (col > l) col = l;
    if (col + len > l) len = l - col;
    if (len <= 0) return 0;
    i = col;
    while (i + len <= l) {
        *(p + i) = *(p + i + len);
        i++;
    }
    doc_cache_len[slot] = l - len;
    doc_touch(n);
    doc_recompute_states(n);
    return 1;
}

int doc_split_line(long n, int col)
{
    addr p;
    int l;
    int tail;
    int slot;
    long newoff;
    int state;

    slot = doc_cache_index(n);
    p = doc_get_line(n);
    if (doc_cache_trunc[slot]) return 0;
    l = doc_cache_len[slot];
    if (col < 0) col = 0;
    if (col > l) col = l;
    tail = l - col;
    newoff = doc_record_append(p + col, tail, tail + 16);
    doc_entry_load(n);
    state = doc_entry_state;
    doc_cache_len[slot] = col;
    *(p + col) = 0;
    doc_touch(n);
    doc_flush_slot(slot);
    /* Flush/drop cached lines after n while their line numbers still match
     * the index.  Doing this after doc_entry_insert() would write a dirty
     * cache line into the entry shifted into its slot by the insert. */
    doc_cache_drop_after(n);
    doc_entry_insert(n + 1, newoff, state);
    doc_recompute_states(n);
    return 1;
}

int doc_join_line(long n)
{
    addr p1;
    addr p2;
    int l1;
    int l2;
    int i;
    int slot;
    long off;
    long cap;
    int got;

    if (n + 1 >= doc_lines) return -1;
    slot = doc_cache_index(n);
    p1 = doc_get_line(n);
    if (doc_cache_trunc[slot]) return -1;
    l1 = doc_cache_len[slot];
    p2 = doc_get_line(n + 1);
    if (doc_cache_trunc[doc_cache_index(n + 1)]) return -1;
    l2 = doc_cache_len[doc_cache_index(n + 1)];
    if (l1 + l2 > DOC_MAX_EDIT) return -1;
    for (i = 0; i < l2; i++) *(p1 + l1 + i) = *(p2 + i);
    *(p1 + l1 + l2) = 0;
    doc_cache_len[slot] = l1 + l2;
    doc_touch(n);
    doc_flush_slot(slot);
    /* Flush/drop cached lines after n before the index shifts.  The line
     * being joined is still dirty in cache; flushing it after
     * doc_entry_delete() would target the next line's shifted entry and
     * overwrite that line with the joined line's content. */
    doc_cache_drop_after(n);

    doc_entry_load(n + 1);
    off = doc_entry_off;
    fseek(doc_dat_fp, off, 0);
    got = fread(doc_io_p, 1, 8, doc_dat_fp);
    cap = 0;
    if (got == 8) cap = doc_u32(doc_io_p);
    doc_garbage = doc_garbage + 8 + cap;
    doc_header_dirty = 1;
    doc_entry_delete(n + 1);
    doc_recompute_states(n);
    return l1;
}

/* ---------------------------------------------------------- import/export */

int doc_imp_flush()
{
    int n;

    if (doc_imp_n <= 0) return 1;
    fseek(doc_dat_fp, doc_imp_base, 0);
    if (!doc_write_all(doc_dat_fp, doc_imp_buf_p, doc_imp_n)) return 0;
    doc_imp_base = doc_imp_base + doc_imp_n;
    doc_imp_n = 0;
    return 1;
}

void doc_imp_put(int c)
{
    if (doc_imp_n >= DOC_IMP_BUF) doc_imp_flush();
    *(doc_imp_buf_p + doc_imp_n) = c;
    doc_imp_n++;
}

int doc_imp_append(addr src, int len)
{
    int room;
    int n;

    while (len > 0) {
        room = DOC_IMP_BUF - doc_imp_n;
        if (room <= 0) {
            if (!doc_imp_flush()) return 0;
            room = DOC_IMP_BUF;
        }
        n = len;
        if (n > room) n = room;
        memcpy(doc_imp_buf_p + doc_imp_n, src, n);
        doc_imp_n = doc_imp_n + n;
        src = src + n;
        len = len - n;
    }
    return 1;
}

void doc_entry_append_buf(long off, int state)
{
    int k;

    if (doc_entry_n == 0) doc_entry_start = doc_lines;
    k = doc_entry_n * DOC_ENTRY_SIZE;
    doc_put_u32(doc_entry_buf_p + k, off);
    *(doc_entry_buf_p + k + 4) = state;
    *(doc_entry_buf_p + k + 5) = 0;
    *(doc_entry_buf_p + k + 6) = 0;
    *(doc_entry_buf_p + k + 7) = 0;
    doc_entry_n++;
    if (doc_entry_n >= DOC_ENTRY_BATCH) {
        fseek(doc_idx_fp, 16 + doc_entry_start * DOC_ENTRY_SIZE, 0);
        doc_write_all(doc_idx_fp, doc_entry_buf_p, DOC_ENTRY_BATCH * DOC_ENTRY_SIZE);
        doc_entry_n = 0;
    }
}

void doc_entry_append_flush()
{
    if (doc_entry_n <= 0) return;
    fseek(doc_idx_fp, 16 + doc_entry_start * DOC_ENTRY_SIZE, 0);
    doc_write_all(doc_idx_fp, doc_entry_buf_p, doc_entry_n * DOC_ENTRY_SIZE);
    doc_entry_n = 0;
}

void doc_import_start_line()
{
    doc_imp_len = 0;
    doc_imp_long = 0;
    doc_imp_chunk_n = 0;
}

void doc_import_long_start()
{
    int i;

    doc_imp_flush();
    doc_imp_rec = doc_data_end;
    for (i = 0; i < 8; i++) *(doc_hdr_p + i) = 0;
    fseek(doc_dat_fp, doc_imp_rec, 0);
    fwrite(doc_hdr_p, 1, 8, doc_dat_fp);
    fwrite(doc_imp_line_p, 1, DOC_MAX_EDIT, doc_dat_fp);
    doc_imp_long = 1;
}

int doc_import_finish_line()
{
    long len;
    int copy_len;
    int state;
    int i;

    len = doc_imp_len;
    copy_len = (int)len;
    if (copy_len > DOC_MAX_EDIT) copy_len = DOC_MAX_EDIT;
    *(doc_imp_line_p + copy_len) = 0;
    state = syn_state_after(doc_imp_line_p, doc_import_state);

    if (doc_imp_long) {
        if (doc_imp_chunk_n > 0) {
            fwrite(doc_chunk_p, 1, doc_imp_chunk_n, doc_dat_fp);
            doc_imp_chunk_n = 0;
        }
        doc_put_u32(doc_hdr_p, len);
        doc_put_u32(doc_hdr_p + 4, len);
        fseek(doc_dat_fp, doc_imp_rec, 0);
        fwrite(doc_hdr_p, 1, 8, doc_dat_fp);
        doc_data_end = doc_imp_rec + 8 + len;
        doc_imp_base = doc_data_end;
        doc_imp_n = 0;
        fseek(doc_dat_fp, doc_data_end, 0);
    } else {
        doc_imp_rec = doc_imp_base + doc_imp_n;
        doc_put_u32(doc_hdr_p, len);
        doc_put_u32(doc_hdr_p + 4, len);
        if (!doc_imp_append(doc_hdr_p, 8)) return 0;
        if (!doc_imp_append(doc_imp_line_p, copy_len)) return 0;
        doc_data_end = doc_imp_rec + 8 + len;
    }
    doc_entry_append_buf(doc_imp_rec, state);
    doc_import_state = state;
    doc_lines++;
    return 1;
}

/*
 * Append one segment of source text to the line being imported. Up to 511
 * bytes go into doc_imp_line; the rest switches to the streaming long-line
 * path. memcpy handles the bulk copy, so the import loop runs once per
 * segment rather than once per character.
 */
int doc_imp_text(addr src, int len)
{
    int room;
    int n;

    if (len <= 0) return 1;
    if (doc_imp_long == 0) {
        room = DOC_MAX_EDIT - doc_imp_len;
        if (room > len) room = len;
        if (room > 0) {
            memcpy(doc_imp_line_p + doc_imp_len, src, room);
            doc_imp_len = doc_imp_len + room;
            src = src + room;
            len = len - room;
        }
        if (len <= 0) return 1;
        doc_import_long_start();
        doc_imp_long = 1;
    }
    while (len > 0) {
        room = DOC_IO_SIZE - doc_imp_chunk_n;
        n = len;
        if (n > room) n = room;
        memcpy(doc_chunk_p + doc_imp_chunk_n, src, n);
        doc_imp_chunk_n = doc_imp_chunk_n + n;
        doc_imp_len = doc_imp_len + n;
        src = src + n;
        len = len - n;
        if (doc_imp_chunk_n >= DOC_IO_SIZE) {
            fwrite(doc_chunk_p, 1, DOC_IO_SIZE, doc_dat_fp);
            doc_imp_chunk_n = 0;
        }
    }
    return 1;
}

/* Append bytes up to the next newline, dropping any CR characters. */
int doc_imp_segment(addr src, int len)
{
    addr q;
    int seg;

    if (len <= 0) return 1;
    for (;;) {
        q = strchr(src, '\r');
        if (q == 0) return doc_imp_text(src, len);
        seg = (int)(q - src);
        if (seg >= len) return doc_imp_text(src, len);
        if (!doc_imp_text(src, seg)) return 0;
        src = src + seg + 1;
        len = len - seg - 1;
        if (len <= 0) return 1;
    }
}

int doc_import(addr src, addr base)
{
    char fp;
    int n;
    int i;
    int seg;
    addr q;

    if (!doc_store_create(base)) return 0;
    fp = fopen(src, "rb");
    if (fp == 0) {
        doc_store_close();
        doc_store_delete(base);
        return 0;
    }
    doc_lines = 0;
    doc_data_end = 16;
    doc_garbage = 0;
    doc_imp_base = 16;
    doc_imp_n = 0;
    doc_entry_n = 0;
    doc_import_state = 0;
    doc_state_dirty = -1;
    doc_import_start_line();
    for (;;) {
        n = fread(doc_io_p, 1, DOC_IO_SIZE, fp);
        if (n <= 0) break;
        *(doc_io_p + n) = 0;
        i = 0;
        while (i < n) {
            q = strchr(doc_io_p + i, '\n');
            if (q == 0) {
                seg = n - i;
            } else {
                seg = (int)(q - (doc_io_p + i));
            }
            if (!doc_imp_segment(doc_io_p + i, seg)) goto bad;
            if (q == 0) {
                i = n;
            } else {
                if (!doc_import_finish_line()) goto bad;
                doc_import_start_line();
                i = i + seg + 1;
            }
        }
    }
    if (!doc_import_finish_line()) goto bad;
    if (!doc_imp_flush()) goto bad;
    doc_entry_append_flush();
    doc_header_flush();
    fclose(fp);
    doc_cache_reset();
    return 1;

bad:
    fclose(fp);
    doc_store_close();
    doc_store_delete(base);
    return 0;
}

int doc_out_flush(char fp)
{
    if (doc_out_n <= 0) return 1;
    if (!doc_write_all(fp, doc_out_buf_p, doc_out_n)) return 0;
    doc_out_n = 0;
    return 1;
}

int doc_out_write(char fp, addr buf, int len)
{
    int room;
    int n;

    while (len > 0) {
        room = DOC_IO_SIZE - doc_out_n;
        if (room <= 0) {
            if (!doc_out_flush(fp)) return 0;
            room = DOC_IO_SIZE;
        }
        n = len;
        if (n > room) n = room;
        memcpy(doc_out_buf_p + doc_out_n, buf, n);
        doc_out_n = doc_out_n + n;
        buf = buf + n;
        len = len - n;
    }
    return 1;
}

void doc_out_put(char fp, int c)
{
    if (doc_out_n >= DOC_IO_SIZE) doc_out_flush(fp);
    *(doc_out_buf + doc_out_n) = c;
    doc_out_n++;
}

int doc_export(addr path)
{
    char fp;
    long n;
    long off;
    long len;
    long left;
    long idx_batch_start;
    long data_pos;
    long data_n;
    int idx_count;
    int chunk;
    int avail;
    addr hdr;

    if (!doc_store_ok()) return 0;
    doc_flush_all();
    doc_header_flush();
    doc_cache_reset();
    fp = fopen(path, "wb");
    if (fp == 0) return 0;
    doc_out_n = 0;
    idx_batch_start = -1;
    idx_count = 0;
    data_pos = 0;
    data_n = 0;
    n = 0;
    while (n < doc_lines) {
        if (n > 0) {
            *(doc_hdr_p) = '\n';
            if (!doc_out_write(fp, doc_hdr_p, 1)) { fclose(fp); return 0; }
        }
        if (idx_batch_start < 0 || n < idx_batch_start ||
            n >= idx_batch_start + idx_count) {
            idx_batch_start = n;
            idx_count = (int)(doc_lines - n);
            if (idx_count > 128) idx_count = 128;
            fseek(doc_idx_fp, 16 + n * DOC_ENTRY_SIZE, 0);
            if (!doc_read_all(doc_idx_fp, doc_imp_buf_p, idx_count * DOC_ENTRY_SIZE)) {
                fclose(fp);
                return 0;
            }
        }
        off = doc_u32(doc_imp_buf_p + (n - idx_batch_start) * DOC_ENTRY_SIZE);
        if (data_n == 0 || off < data_pos || off + 8 > data_pos + data_n) {
            data_pos = off;
            fseek(doc_dat_fp, data_pos, 0);
            data_n = fread(doc_cache_p, 1, DOC_CACHE * DOC_LINE_MAX, doc_dat_fp);
            if (data_n < 8) {
                fclose(fp);
                return 0;
            }
        }
        hdr = doc_cache_p + (off - data_pos);
        len = doc_u32(hdr + 4);
        left = len;
        avail = (int)(data_pos + data_n - (off + 8));
        if (avail < 0) avail = 0;
        if (avail > left) avail = (int)left;
        if (avail > 0) {
            if (!doc_out_write(fp, hdr + 8, avail)) { fclose(fp); return 0; }
            left = left - avail;
        }
        if (left > 0) {
            fseek(doc_dat_fp, off + 8 + avail, 0);
            while (left > 0) {
                chunk = DOC_IO_SIZE;
                if (chunk > left) chunk = (int)left;
                if (!doc_read_all(doc_dat_fp, doc_io_p, chunk)) {
                    fclose(fp);
                    return 0;
                }
                if (!doc_out_write(fp, doc_io_p, chunk)) { fclose(fp); return 0; }
                left = left - chunk;
            }
        }
        n++;
    }
    if (!doc_out_flush(fp)) {
        fclose(fp);
        return 0;
    }
    fclose(fp);
    doc_cache_reset();
    return 1;
}
