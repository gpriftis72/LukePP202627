/* db.c - Record parsing, persistence and helper functions. */
#include <errno.h>
#include <limits.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>

#include "PinakasTouPikaso.h"
#include "TaxySort.h"

/* ======================================================================
 * Paths
 * ==================================================================== */
static const char *db_dir(void)
{
    const char *d = getenv("DB_DIR");
    return (d && *d) ? d : "data";
}

static void db_path(char *out, size_t n, const char *file)
{
    snprintf(out, n, "%s/%s", db_dir(), file);
}

/* ======================================================================
 * Error helper
 * ==================================================================== */
void fail(const char *fmt, ...)
{
    va_list ap;
    printf("ΣΦΑΛΜΑ: ");
    va_start(ap, fmt);
    vprintf(fmt, ap);
    va_end(ap);
    printf("\n");
    fflush(stdout);
    exit(1);
}

void print_padded(const char *s, int width)
{
    int chars = 0;
    for (const unsigned char *p = (const unsigned char *)s; *p; p++)
        if ((*p & 0xC0) != 0x80)            /* not a UTF-8 continuation byte */
            chars++;
    fputs(s, stdout);
    for (; chars < width; chars++)
        putchar(' ');
}

/* ======================================================================
 * Validation / parsing
 * ==================================================================== */
int parse_am(const char *s, unsigned int *out)
{
    char *end;
    if (!s || !*s || *s == '-' || *s == '+')
        return -1;
    errno = 0;
    unsigned long v = strtoul(s, &end, 10);
    if (errno || *end || v == 0 || v > UINT_MAX)
        return -1;
    *out = (unsigned int)v;
    return 0;
}

int parse_int_range(const char *s, int *out, int min, int max)
{
    char *end;
    if (!s || !*s)
        return -1;
    errno = 0;
    long v = strtol(s, &end, 10);
    if (errno || *end || v < min || v > max)
        return -1;
    *out = (int)v;
    return 0;
}

int parse_grade(const char *s, double *out)
{
    char *end;
    if (!s || !*s)
        return -1;
    errno = 0;
    double v = strtod(s, &end);
    if (errno || *end || v < 0.0 || v > 10.0)
        return -1;
    *out = v;
    return 0;
}

/* Non-empty, fits in dst, contains no field separator or newline. */
int copy_field(char *dst, size_t n, const char *src)
{
    if (!src || !*src)
        return -1;
    if (strlen(src) >= n)
        return -1;
    if (strpbrk(src, "|\n\r"))
        return -1;
    strcpy(dst, src);
    return 0;
}

/* ======================================================================
 * Comparators
 * ==================================================================== */
static int cmp_uint(unsigned int x, unsigned int y)
{
    return (x > y) - (x < y);
}

int cmp_student(const void *a, const void *b)
{
    return cmp_uint(((const Student *)a)->am, ((const Student *)b)->am);
}

int cmp_student_am(const void *elem, const void *key_am)
{
    return cmp_uint(((const Student *)elem)->am, *(const unsigned int *)key_am);
}

int cmp_course(const void *a, const void *b)
{
    return strcmp(((const Course *)a)->code, ((const Course *)b)->code);
}

int cmp_course_code(const void *elem, const void *key_code)
{
    return strcmp(((const Course *)elem)->code, (const char *)key_code);
}

int cmp_grade(const void *a, const void *b)
{
    const Grade *x = a, *y = b;
    int c = cmp_uint(x->am, y->am);
    return c ? c : strcmp(x->code, y->code);
}

int cmp_grade_am(const void *elem, const void *key_am)
{
    return cmp_uint(((const Grade *)elem)->am, *(const unsigned int *)key_am);
}

/* ======================================================================
 * Line parsing / formatting per record type
 * ==================================================================== */
static int split_fields(char *line, char **f, int max)
{
    int n = 0;
    char *p = line;
    f[n++] = p;
    while ((p = strchr(p, '|')) != NULL) {
        if (n == max)
            return -1;
        *p++ = '\0';
        f[n++] = p;
    }
    return n;
}

static int parse_student(char *line, void *out)
{
    char *f[4];
    Student *s = out;
    memset(s, 0, sizeof *s);
    if (split_fields(line, f, 4) != 4)
        return -1;
    if (parse_am(f[0], &s->am) || copy_field(s->name, NAME_LEN, f[1]) ||
        copy_field(s->surname, NAME_LEN, f[2]) ||
        parse_int_range(f[3], &s->year, YEAR_MIN, YEAR_MAX))
        return -1;
    return 0;
}

static void fmt_student(FILE *fp, const void *e)
{
    const Student *s = e;
    fprintf(fp, "%u|%s|%s|%d\n", s->am, s->name, s->surname, s->year);
}

static int parse_course(char *line, void *out)
{
    char *f[4];
    Course *c = out;
    memset(c, 0, sizeof *c);
    if (split_fields(line, f, 4) != 4)
        return -1;
    if (copy_field(c->code, CODE_LEN, f[0]) || copy_field(c->title, TITLE_LEN, f[1]) ||
        parse_int_range(f[2], &c->semester, SEM_MIN, SEM_MAX) ||
        copy_field(c->desc, DESC_LEN, f[3]))
        return -1;
    return 0;
}

static void fmt_course(FILE *fp, const void *e)
{
    const Course *c = e;
    fprintf(fp, "%s|%s|%d|%s\n", c->code, c->title, c->semester, c->desc);
}

static int parse_grade_line(char *line, void *out)
{
    char *f[3];
    Grade *g = out;
    memset(g, 0, sizeof *g);
    if (split_fields(line, f, 3) != 3)
        return -1;
    if (parse_am(f[0], &g->am) || copy_field(g->code, CODE_LEN, f[1]) ||
        parse_grade(f[2], &g->grade))
        return -1;
    return 0;
}

static void fmt_grade(FILE *fp, const void *e)
{
    const Grade *g = e;
    fprintf(fp, "%u|%s|%.2f\n", g->am, g->code, g->grade);
}

/* ======================================================================
 * Generic load (into any container through an "add" callback)
 * ==================================================================== */
typedef int (*parse_fn)(char *line, void *out);
typedef void (*fmt_fn)(FILE *fp, const void *elem);
typedef int (*add_fn)(void *container, const void *elem);

static int add_to_vec(void *c, const void *e)  { return vec_push(c, e); }
static int add_to_list(void *c, const void *e) { return list_push_back(c, e); }

static int load_generic(const char *file, size_t elem_size, parse_fn parse,
                        add_fn add, void *container)
{
    char path[1024];
    db_path(path, sizeof path, file);

    FILE *fp = fopen(path, "r");
    if (!fp)
        return errno == ENOENT ? 0 : -1;    /* missing file = empty table */

    void *elem = malloc(elem_size);
    char *line = NULL;
    size_t cap = 0;
    ssize_t len;
    long lineno = 0;
    int rc = 0;

    if (!elem) {
        fclose(fp);
        return -1;
    }
    while ((len = getline(&line, &cap, fp)) != -1) {
        lineno++;
        while (len > 0 && (line[len - 1] == '\n' || line[len - 1] == '\r'))
            line[--len] = '\0';
        if (len == 0)
            continue;
        if (parse(line, elem) < 0) {
            fprintf(stderr, "[db] %s:%ld: invalid line skipped\n", path, lineno);
            continue;
        }
        if (add(container, elem) < 0) {
            rc = -1;
            break;
        }
    }
    free(line);
    free(elem);
    fclose(fp);
    return rc;
}

/* ======================================================================
 * Generic atomic save: write to <file>.tmp, fsync, rename over the file.
 * ==================================================================== */
static FILE *save_begin(const char *file, char *tmp, size_t n)
{
    mkdir(db_dir(), 0755);                  /* ignore EEXIST */
    char path[1024];
    db_path(path, sizeof path, file);
    snprintf(tmp, n, "%s.tmp", path);
    return fopen(tmp, "w");
}

static int save_end(FILE *fp, const char *file, const char *tmp)
{
    char path[1024];
    db_path(path, sizeof path, file);
    int err = (fflush(fp) != 0) | (fsync(fileno(fp)) != 0);
    err |= (fclose(fp) != 0);
    if (err || rename(tmp, path) != 0) {
        unlink(tmp);
        return -1;
    }
    return 0;
}

static int save_vec_generic(const char *file, const Vector *v, fmt_fn fmt)
{
    char tmp[1100];
    FILE *fp = save_begin(file, tmp, sizeof tmp);
    if (!fp)
        return -1;
    for (size_t i = 0; i < v->size; i++)
        fmt(fp, vec_at(v, i));
    return save_end(fp, file, tmp);
}

static int save_list_generic(const char *file, const List *l, fmt_fn fmt)
{
    char tmp[1100];
    FILE *fp = save_begin(file, tmp, sizeof tmp);
    if (!fp)
        return -1;
    for (const ListNode *n = l->head; n; n = n->next)
        fmt(fp, n->data);
    return save_end(fp, file, tmp);
}

/* Vectors are checked after loading; if the file was edited by hand and is
 * no longer sorted, it is sorted with quicksort so binary search stays valid. */
static int load_vec_sorted(const char *file, Vector *v, size_t sz,
                           parse_fn parse, cmp_fn cmp)
{
    vec_init(v, sz);
    if (load_generic(file, sz, parse, add_to_vec, v) < 0)
        return -1;
    if (!is_sorted(v->data, v->size, sz, cmp)) {
        fprintf(stderr, "[db] %s was not sorted - sorting with quicksort\n", file);
        quick_sort(v->data, v->size, sz, cmp);
    }
    return 0;
}

/* ======================================================================
 * Public load / save
 * ==================================================================== */
int students_load_vec(Vector *v)
{ return load_vec_sorted(STUDENTS_FILE, v, sizeof(Student), parse_student, cmp_student); }
int students_save_vec(const Vector *v)
{ return save_vec_generic(STUDENTS_FILE, v, fmt_student); }

int courses_load_vec(Vector *v)
{ return load_vec_sorted(COURSES_FILE, v, sizeof(Course), parse_course, cmp_course); }
int courses_save_vec(const Vector *v)
{ return save_vec_generic(COURSES_FILE, v, fmt_course); }

int grades_load_vec(Vector *v)
{ return load_vec_sorted(GRADES_FILE, v, sizeof(Grade), parse_grade_line, cmp_grade); }
int grades_save_vec(const Vector *v)
{ return save_vec_generic(GRADES_FILE, v, fmt_grade); }

int students_load_list(List *l)
{ list_init(l, sizeof(Student)); return load_generic(STUDENTS_FILE, sizeof(Student), parse_student, add_to_list, l); }
int students_save_list(const List *l)
{ return save_list_generic(STUDENTS_FILE, l, fmt_student); }

int courses_load_list(List *l)
{ list_init(l, sizeof(Course)); return load_generic(COURSES_FILE, sizeof(Course), parse_course, add_to_list, l); }
int courses_save_list(const List *l)
{ return save_list_generic(COURSES_FILE, l, fmt_course); }

int grades_load_list(List *l)
{ list_init(l, sizeof(Grade)); return load_generic(GRADES_FILE, sizeof(Grade), parse_grade_line, add_to_list, l); }
int grades_save_list(const List *l)
{ return save_list_generic(GRADES_FILE, l, fmt_grade); }

/* ======================================================================
 * Binary-search lookups
 * ==================================================================== */
Student *find_student(const Vector *v, unsigned int am)
{
    size_t i = lower_bound(v->data, v->size, sizeof(Student), &am, cmp_student_am);
    if (i < v->size && ((Student *)vec_at(v, i))->am == am)
        return vec_at(v, i);
    return NULL;
}

Course *find_course(const Vector *v, const char *code)
{
    size_t i = lower_bound(v->data, v->size, sizeof(Course), code, cmp_course_code);
    if (i < v->size && strcmp(((Course *)vec_at(v, i))->code, code) == 0)
        return vec_at(v, i);
    return NULL;
}

Grade *find_grade(const Vector *v, unsigned int am, const char *code)
{
    Grade key;
    memset(&key, 0, sizeof key);
    key.am = am;
    snprintf(key.code, CODE_LEN, "%s", code);
    size_t i = lower_bound(v->data, v->size, sizeof(Grade), &key, cmp_grade);
    if (i < v->size && cmp_grade(vec_at(v, i), &key) == 0)
        return vec_at(v, i);
    return NULL;
}
