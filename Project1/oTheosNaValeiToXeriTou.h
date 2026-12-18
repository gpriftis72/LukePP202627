#ifndef DB_H
#define DB_H

#include "PinakasTouPikaso.h"
#include "syndlistes.h"

#define NAME_LEN   64
#define CODE_LEN   16
#define TITLE_LEN  128
#define DESC_LEN   512

#define STUDENTS_FILE "students.txt"
#define COURSES_FILE  "courses.txt"
#define GRADES_FILE   "grades.txt"

typedef struct {
    unsigned int am;
    char name[NAME_LEN];
    char surname[NAME_LEN];
    int  year;
} Student;

typedef struct {
    char code[CODE_LEN];
    char title[TITLE_LEN];
    int  semester;
    char desc[DESC_LEN];
} Course;

typedef struct {
    unsigned int am;
    char   code[CODE_LEN];
    double grade;
} Grade;

/* ---- comparators (element, element) ---- */
int cmp_student(const void *a, const void *b);
int cmp_course(const void *a, const void *b);
int cmp_grade(const void *a, const void *b);          /* AM, then code */

/* ---- comparators (element, key) for lower_bound ---- */
int cmp_student_am(const void *elem, const void *key_am);     /* key: unsigned* */
int cmp_course_code(const void *elem, const void *key_code);  /* key: char*     */
int cmp_grade_am(const void *elem, const void *key_am);       /* key: unsigned* */

/* ---- load / save: dynamic arrays (insert / update / search) ---- */
int students_load_vec(Vector *v);
int students_save_vec(const Vector *v);
int courses_load_vec(Vector *v);
int courses_save_vec(const Vector *v);
int grades_load_vec(Vector *v);
int grades_save_vec(const Vector *v);

/* ---- load / save: linked lists (delete) ---- */
int students_load_list(List *l);
int students_save_list(const List *l);
int courses_load_list(List *l);
int courses_save_list(const List *l);
int grades_load_list(List *l);
int grades_save_list(const List *l);

/* ---- binary-search lookups on sorted vectors (NULL if not found) ---- */
Student *find_student(const Vector *v, unsigned int am);
Course  *find_course(const Vector *v, const char *code);
Grade   *find_grade(const Vector *v, unsigned int am, const char *code);

/* ---- argument parsing / validation (0 = ok, -1 = invalid) ---- */
int parse_am(const char *s, unsigned int *out);
int parse_int_range(const char *s, int *out, int min, int max);
int parse_grade(const char *s, double *out);
int copy_field(char *dst, size_t n, const char *src);

/* printf("%-Ns") that counts UTF-8 characters instead of bytes,
 * so Greek text lines up in the output tables. */
void print_padded(const char *s, int width);

/* Print "ΣΦΑΛΜΑ: ..." to stdout and exit(1). */
void fail(const char *fmt, ...);

#define YEAR_MIN 1
#define YEAR_MAX 20
#define SEM_MIN  1
#define SEM_MAX  12

#endif
