/*
 * store.inc - read-only LXD1 dictionary queries for pure LavaX.
 *
 * No complete index is loaded into VM data. A 256-entry sampled table is
 * bisected (in RAM when the caller maps it, otherwise on SD), then at most
 * one sample interval is scanned with a 1 KiB buffer. All file offsets are
 * absolute little-endian 32-bit values.
 */

#define STORE_MAX_RESULTS 8
#define STORE_WORD_BYTES 64
#define STORE_SAMPLE_INTERVAL 256
#define STORE_HEADER_BYTES 64
#define STORE_IO_BYTES 1024

char store_words[STORE_MAX_RESULTS][STORE_WORD_BYTES];
long store_offsets[STORE_MAX_RESULTS];
long store_sizes[STORE_MAX_RESULTS];
int store_result_count;
int store_exact_index;
int store_truncated;
int store_ascii_fold;

char store_fp;
char store_header[STORE_HEADER_BYTES];
char store_io[STORE_IO_BYTES];
char store_sample_word[STORE_WORD_BYTES];
char store_scan_word[STORE_WORD_BYTES];
long store_buffer_start;
int store_buffer_len;
int store_buffer_pos;
long store_entry_count;
long store_sample_count;
long store_index_offset;
long store_index_size;
long store_data_offset;
long store_data_size;
long store_file_size;
long store_source_count;
long store_record_offset;
long store_record_size;
long store_query_pos;

/* Optional RAM map of the sampled-offset table. dict.c points this at the
 * 16 KiB article buffer, which is unused while searching: loading 459..3011
 * samples once turns the bisect into RAM reads instead of a dozen 4-byte SD
 * transactions. Without a map the reader falls back to per-sample seeks. */
addr store_sample_map;
int store_sample_map_bytes;
int store_sample_ready;

void store_set_sample_buffer(addr buf, int bytes)
{
    store_sample_map = buf;
    store_sample_map_bytes = bytes;
    store_sample_ready = 0;
}

void store_invalidate_sample_map()
{
    store_sample_ready = 0;
}

long store_u16(addr p)
{
    return (long)(p[0] & 255) | ((long)(p[1] & 255) << 8);
}

long store_u32(addr p)
{
    return (long)(p[0] & 255) |
           ((long)(p[1] & 255) << 8) |
           ((long)(p[2] & 255) << 16) |
           ((long)(p[3] & 255) << 24);
}

int store_fold(int c)
{
    c = c & 255;
    if (store_ascii_fold) {
        if (c >= 'A') if (c <= 'Z') return c + 32;
    }
    return c;
}

int store_compare(addr a, addr b)
{
    int ca;
    int cb;
    int i;

    i = 0;
    for (;;) {
        ca = store_fold(a[i]);
        cb = store_fold(b[i]);
        if (ca < cb) return -1;
        if (ca > cb) return 1;
        if (ca == 0) return 0;
        i++;
    }
    return 0;
}

int store_has_prefix(addr word, addr prefix)
{
    int i;
    int c;

    i = 0;
    while (prefix[i] != 0) {
        if (word[i] == 0) return 0;
        c = store_fold(word[i]);
        if (c != store_fold(prefix[i])) return 0;
        i++;
    }
    return 1;
}

void store_close()
{
    if (store_fp != 0) fclose(store_fp);
    store_fp = 0;
    store_buffer_len = 0;
    store_buffer_pos = 0;
    store_result_count = 0;
    store_exact_index = -1;
    store_sample_ready = 0;
}

int store_seek(long pos)
{
    long got;

    if (store_fp == 0) return -1;
    if (pos < 0) return -1;
    got = fseek(store_fp, pos, 0);
    if (got != pos) return -1;
    store_buffer_start = pos;
    store_buffer_len = 0;
    store_buffer_pos = 0;
    return 0;
}

int store_getc()
{
    if (store_buffer_pos >= store_buffer_len) {
        store_buffer_start = ftell(store_fp);
        store_buffer_len = fread(store_io, 1, STORE_IO_BYTES - 1, store_fp);
        store_buffer_pos = 0;
        if (store_buffer_len <= 0) return -1;
        store_io[store_buffer_len] = 0;
    }
    store_buffer_pos++;
    return store_io[store_buffer_pos - 1] & 255;
}

/* Fill the 1 KiB buffer at an absolute offset. Reserving one byte for a NUL
 * sentinel lets records be parsed with the VM's native strlen/strcpy instead
 * of a per-byte interpreted loop, which dominated candidate scans. */
int store_fill_at(long pos)
{
    if (store_seek(pos) != 0) return -3;
    store_buffer_start = pos;
    store_buffer_len = fread(store_io, 1, STORE_IO_BYTES - 1, store_fp);
    store_buffer_pos = 0;
    if (store_buffer_len <= 0) return -3;
    store_io[store_buffer_len] = 0;
    return 0;
}

int store_read_at(addr out, int bytes, long pos)
{
    int got;

    if (store_seek(pos) != 0) return -1;
    got = fread(out, 1, bytes, store_fp);
    store_buffer_len = 0;
    store_buffer_pos = 0;
    if (got != bytes) return -1;
    return 0;
}

int store_valid_definition(long offset, long size)
{
    if (offset < store_data_offset) return 0;
    if (size < 0) return 0;
    if (size > store_data_size) return 0;
    if (offset > store_file_size) return 0;
    if (offset > store_file_size - size) return 0;
    return 1;
}

/* Read just the word at `pos` without disturbing the scan buffer. Bisect
 * probes only need the word; reading a whole 1 KiB index block per probe was
 * the dominant query cost (~12 probes). */
int store_peek_word(long pos, addr word)
{
    char tmp[64];
    int n;

    if (pos < store_index_offset) return -2;
    if (pos >= store_data_offset) return -2;
    if (store_seek(pos) != 0) return -3;
    n = fread(tmp, 1, 63, store_fp);
    store_buffer_len = 0;
    store_buffer_pos = 0;
    if (n <= 0) return -3;
    tmp[n] = 0;
    if (strlen(tmp) >= STORE_WORD_BYTES) return -2;
    strcpy(word, tmp);
    return 0;
}

/* Return the next record offset, or a negative format/read error.
 * The whole record (word + 9 suffix bytes, at most 63+9) is guaranteed to
 * sit inside the read buffer, so the VM's native strlen/strcpy parse it. */
long store_read_record(long pos, addr word)
{
    long base;
    addr p;
    int len;

    if (pos < store_index_offset) return -2;
    if (pos >= store_data_offset) return -2;
    if (pos < store_buffer_start ||
        pos + 72 > store_buffer_start + store_buffer_len) {
        if (store_fill_at(pos) != 0) return -3;
    }
    base = pos - store_buffer_start;
    p = store_io + base;
    len = strlen(p);
    if (len <= 0) return -2;
    if (len >= STORE_WORD_BYTES) return -2;
    if (base + len + 9 > store_buffer_len) return -2;
    strcpy(word, p);
    store_record_offset = store_u32(p + len + 1);
    store_record_size = store_u32(p + len + 5);
    if (!store_valid_definition(store_record_offset, store_record_size)) {
        return -2;
    }
    return pos + len + 9;
}

long store_sample_offset(int index)
{
    char raw[4];

    if (index < 0) return -2;
    if ((long)index >= store_sample_count) return -2;
    if (store_sample_ready) {
        store_query_pos = store_u32(store_sample_map + (long)index * 4);
    } else {
        if (store_read_at(raw, 4, STORE_HEADER_BYTES + (long)index * 4) != 0) {
            return -3;
        }
        store_query_pos = store_u32(raw);
    }
    if (store_query_pos < store_index_offset) return -2;
    if (store_query_pos >= store_data_offset) return -2;
    return store_query_pos;
}

int store_open(addr path)
{
    long version;
    long header_size;
    long interval;
    long flags;
    long expected_samples;
    long actual_size;
    int i;

    store_close();
    store_fp = fopen(path, "rb");
    if (store_fp == 0) return -1;
    if (fread(store_header, 1, STORE_HEADER_BYTES, store_fp) != STORE_HEADER_BYTES) {
        store_close();
        return -2;
    }
    if (store_header[0] != 'L') goto bad_format;
    if (store_header[1] != 'X') goto bad_format;
    if (store_header[2] != 'D') goto bad_format;
    if (store_header[3] != '1') goto bad_format;
    version = store_u16(store_header + 4);
    header_size = store_u16(store_header + 6);
    flags = store_u32(store_header + 12);
    store_entry_count = store_u32(store_header + 16);
    interval = store_u32(store_header + 20);
    store_sample_count = store_u32(store_header + 24);
    store_index_offset = store_u32(store_header + 28);
    store_index_size = store_u32(store_header + 32);
    store_data_offset = store_u32(store_header + 36);
    store_data_size = store_u32(store_header + 40);
    store_file_size = store_u32(store_header + 44);
    store_source_count = store_u32(store_header + 48);
    if (version != 1) goto bad_format;
    if (header_size != STORE_HEADER_BYTES) goto bad_format;
    if (interval != STORE_SAMPLE_INTERVAL) goto bad_format;
    if (flags > 1) goto bad_format;
    expected_samples = (store_entry_count + STORE_SAMPLE_INTERVAL - 1) /
                       STORE_SAMPLE_INTERVAL;
    if (store_sample_count != expected_samples) goto bad_format;
    if (store_index_offset != STORE_HEADER_BYTES + store_sample_count * 4) {
        goto bad_format;
    }
    if (store_data_offset != store_index_offset + store_index_size) {
        goto bad_format;
    }
    if (store_file_size != store_data_offset + store_data_size) goto bad_format;
    if (store_source_count < store_entry_count) goto bad_format;
    if (fseek(store_fp, 0, 2) < 0) {
        store_close();
        return -3;
    }
    actual_size = ftell(store_fp);
    if (actual_size != store_file_size) goto bad_format;
    store_ascii_fold = flags & 1;
    store_result_count = 0;
    store_exact_index = -1;
    store_sample_ready = 0;
    if (store_sample_map_bytes > 0) {
        long map_bytes;
        map_bytes = store_sample_count * 4;
        if (map_bytes <= store_sample_map_bytes) {
            if (fseek(store_fp, STORE_HEADER_BYTES, 0) == STORE_HEADER_BYTES) {
                if (fread(store_sample_map, 1, map_bytes, store_fp) == map_bytes) {
                    store_sample_ready = 1;
                }
            }
        }
    }
    return 0;

bad_format:
    store_close();
    return -2;
}

int store_query(addr query)
{
    int low;
    int high;
    int middle;
    int scanned;
    int cmp;
    long sample;
    long next;
    long pos;

    store_result_count = 0;
    store_exact_index = -1;
    if (store_fp == 0) return -1;
    low = 0;
    high = store_sample_count;
    sample = store_index_offset;
    while (low < high) {
        middle = (low + high) / 2;
        sample = store_sample_offset(middle);
        if (sample < 0) return sample;
        next = store_peek_word(sample, store_sample_word);
        if (next < 0) return next;
        cmp = store_compare(store_sample_word, query);
        if (cmp < 0) low = middle + 1;
        else high = middle;
    }
    if (low > 0) {
        sample = store_sample_offset(low - 1);
        if (sample < 0) return sample;
    } else {
        sample = store_index_offset;
    }

    pos = sample;
    scanned = 0;
    while (pos < store_data_offset) {
        if (scanned > STORE_SAMPLE_INTERVAL && store_result_count == 0) return -2;
        next = store_read_record(pos, store_scan_word);
        if (next < 0) return next;
        if (next <= pos) return -2;
        cmp = store_compare(store_scan_word, query);
        if (cmp >= 0) {
            if (!store_has_prefix(store_scan_word, query)) break;
            strcpy(store_words[store_result_count], store_scan_word);
            store_offsets[store_result_count] = store_record_offset;
            store_sizes[store_result_count] = store_record_size;
            if (cmp == 0) if (store_exact_index < 0) {
                store_exact_index = store_result_count;
            }
            store_result_count++;
            if (store_result_count >= STORE_MAX_RESULTS) break;
        }
        pos = next;
        scanned++;
    }
    return store_result_count;
}

int store_exact()
{
    return store_exact_index;
}

long store_result_offset(int index)
{
    if (index < 0) return 0;
    if (index >= store_result_count) return 0;
    return store_offsets[index];
}

long store_result_size(int index)
{
    if (index < 0) return 0;
    if (index >= store_result_count) return 0;
    return store_sizes[index];
}

int store_read_result(int index, addr out, int max)
{
    long offset;
    long size;
    int want;
    int got;

    store_truncated = 0;
    if (index < 0) return -1;
    if (index >= store_result_count) return -1;
    if (max <= 0) return -1;
    offset = store_result_offset(index);
    size = store_result_size(index);
    if (!store_valid_definition(offset, size)) return -2;
    want = size;
    if ((long)want != size) return -2;
    if (want > max - 1) {
        want = max - 1;
        store_truncated = 1;
    }
    if (store_seek(offset) != 0) return -3;
    got = 0;
    if (want > 0) got = fread(out, 1, want, store_fp);
    store_buffer_len = 0;
    store_buffer_pos = 0;
    if (got != want) return -3;
    out[want] = 0;
    return want;
}
