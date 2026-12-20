#include <ctype.h>
#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "model.h"
#include "utils.h"

void *appMalloc(size_t size) {
#ifdef FAIL_ALLOC_AT
    static int allocCount = 0;
    allocCount++;
    if (allocCount == FAIL_ALLOC_AT) {
        return NULL;
    }
#endif
    return malloc(size);
}

void safeCopy(char *dst, size_t size, const char *src) {
    if (dst == NULL || size == 0) {
        return;
    }
    if (src == NULL) {
        dst[0] = '\0';
        return;
    }
    size_t len = strlen(src);
    if (len >= size) {
        len = size - 1;
    }
    memcpy(dst, src, len);
    dst[len] = '\0';
}

int clearInputCheck(int *sawNonSpace) {
    int ch;
    int nonSpace = 0;

    while ((ch = getchar()) != '\n' && ch != EOF) {
        if (ch != ' ' && ch != '\t' && ch != '\r') {
            nonSpace = 1;
        }
    }
    if (sawNonSpace != NULL) {
        *sawNonSpace = nonSpace;
    }
    return (ch == EOF) ? ERR_EOF : OK;
}

void clearInput(void) {
    (void)clearInputCheck(NULL);
}

static int isPrintableAscii(const char *s) {
    if (s == NULL) {
        return 0;
    }
    for (size_t i = 0; s[i] != '\0'; i++) {
        unsigned char c = (unsigned char)s[i];
        if (c < 32 || c > 126) {
            return 0;
        }
    }
    return 1;
}

static void trim(char *s) {
    if (s == NULL) {
        return;
    }
    size_t start = 0;
    while (s[start] == ' ' || s[start] == '\t') {
        start++;
    }
    size_t len = strlen(s + start);
    while (len > 0 && (s[start + len - 1] == ' ' || s[start + len - 1] == '\t')) {
        len--;
    }
    if (start > 0) {
        memmove(s, s + start, len);
    }
    s[len] = '\0';
}

/* Reads one line into buf[0..bufSize-1].
 * Returns OK, ERR_INVALID (line exceeded bufSize-1), or ERR_EOF. */
static int readLine(char *buf, int bufSize) {
    if (buf == NULL || bufSize < 2) {
        return ERR_INVALID;
    }
    if (fgets(buf, bufSize, stdin) == NULL) {
        return ERR_EOF;
    }
    size_t len = strlen(buf);
    int sawNewline = (len > 0 && buf[len - 1] == '\n');
    if (sawNewline) {
        buf[--len] = '\0';
        if (len > 0 && buf[len - 1] == '\r') {
            buf[--len] = '\0';
        }
    } else if (!feof(stdin)) {
        /* Line did not fit; discard remainder so nothing leaks to next prompt. */
        clearInput();
        return ERR_INVALID;
    } else {
        if (len > 0 && buf[len - 1] == '\r') {
            buf[--len] = '\0';
        }
    }
    return OK;
}

int readText(const char *prompt, char *buf, int maxLen) {
    if (buf == NULL || maxLen < 1 || maxLen > 250) {
        return ERR_INVALID;
    }
    char raw[256];
    int bufCap = maxLen + 2; /* space for maxLen chars + '\n' + '\0' */

    for (int attempt = 0; attempt < MAX_INPUT_ATTEMPTS; attempt++) {
        if (prompt != NULL) {
            printf("%s", prompt);
            fflush(stdout);
        }
        int rc = readLine(raw, bufCap);
        if (rc == ERR_EOF) {
            return ERR_EOF;
        }
        if (rc != OK) {
            printf("Invalid: input too long (maximum %d characters).\n", maxLen);
            continue;
        }
        trim(raw);
        size_t len = strlen(raw);
        if (len == 0) {
            printf("Invalid: input cannot be empty or blank.\n");
            continue;
        }
        if ((int)len > maxLen) {
            printf("Invalid: input too long (maximum %d characters).\n", maxLen);
            continue;
        }
        if (!isPrintableAscii(raw)) {
            printf("Invalid: use printable ASCII characters only (codes 32-126).\n");
            continue;
        }
        safeCopy(buf, (size_t)maxLen + 1, raw);
        return OK;
    }
    printf("Cancelled after %d invalid attempts.\n", MAX_INPUT_ATTEMPTS);
    return ERR_INVALID;
}

int parseBoundedIntToken(const char *token, int minVal, int maxVal, int *out) {
    if (token == NULL || out == NULL || token[0] == '\0') {
        return ERR_INVALID;
    }
    if (minVal > maxVal) {
        return ERR_INVALID;
    }

    size_t i = 0;
    if (token[0] == '-') {
        i = 1;
    }
    if (token[i] == '\0') {
        return ERR_INVALID;
    }
    for (; token[i] != '\0'; i++) {
        if (!isdigit((unsigned char)token[i])) {
            return ERR_INVALID;
        }
    }

    errno = 0;
    char *end = NULL;
    long long val = strtoll(token, &end, 10);
    if (end == token || *end != '\0' || errno == ERANGE) {
        return ERR_INVALID;
    }
    if (val < (long long)minVal || val > (long long)maxVal) {
        return ERR_INVALID;
    }
    *out = (int)val;
    return OK;
}

int readIntOnce(const char *prompt, int minVal, int maxVal, int *out) {
    if (out == NULL) {
        return ERR_INVALID;
    }
    if (prompt != NULL) {
        printf("%s", prompt);
        fflush(stdout);
    }

    /* Non-blocking check for empty line before scanf("%31s", ...). */
    int ch;
    while ((ch = getchar()) == ' ' || ch == '\t' || ch == '\r') {
        /* skip horizontal whitespace only */
    }
    if (ch == EOF) {
        return ERR_EOF;
    }
    if (ch == '\n') {
        return ERR_INVALID;
    }
    if (ungetc(ch, stdin) == EOF) {
        return ERR_EOF;
    }

    char token[32];
    int rc = scanf("%31s", token);
    if (rc == EOF) {
        return ERR_EOF;
    }

    int sawExtra = 0;
    (void)clearInputCheck(&sawExtra);

    if (rc != 1 || sawExtra) {
        return ERR_INVALID;
    }
    return parseBoundedIntToken(token, minVal, maxVal, out);
}

int readInt(const char *prompt, int minVal, int maxVal, int *out) {
    for (int attempt = 0; attempt < MAX_INPUT_ATTEMPTS; attempt++) {
        int rc = readIntOnce(prompt, minVal, maxVal, out);
        if (rc == ERR_EOF || rc == OK) {
            return rc;
        }
        printf("Invalid: enter a whole number from %d to %d.\n", minVal, maxVal);
    }
    printf("Cancelled after %d invalid attempts.\n", MAX_INPUT_ATTEMPTS);
    return ERR_INVALID;
}

void formatTime(long epoch, char *buf, size_t size) {
    if (buf == NULL || size == 0) {
        return;
    }
    if (epoch <= 0) {
        safeCopy(buf, size, "-");
        return;
    }
    time_t t = (time_t)epoch;
    struct tm *tmInfo = localtime(&t);
    if (tmInfo == NULL) {
        safeCopy(buf, size, "Unknown");
        return;
    }
    strftime(buf, size, "%Y-%m-%d %H:%M:%S", tmInfo);
}

void formatDuration(long seconds, char *buf, size_t size) {
    if (buf == NULL || size == 0) {
        return;
    }
    if (seconds < 0) {
        seconds = 0;
    }
    long hours = seconds / 3600;
    long mins = (seconds % 3600) / 60;
    long secs = seconds % 60;

    if (hours > 0) {
        snprintf(buf, size, "%ldh %02ldm %02lds", hours, mins, secs);
    } else if (mins > 0) {
        snprintf(buf, size, "%ldm %02lds", mins, secs);
    } else {
        snprintf(buf, size, "%lds", secs);
    }
}

void nowString(char buf[20]) {
    if (buf == NULL) {
        return;
    }
    time_t now = time(NULL);
    struct tm *tmInfo = localtime(&now);
    if (tmInfo == NULL) {
        safeCopy(buf, 20, "1970-01-01 00:00:00");
        return;
    }
    strftime(buf, 20, "%Y-%m-%d %H:%M:%S", tmInfo);
}
