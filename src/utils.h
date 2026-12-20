#ifndef UTILS_H
#define UTILS_H

#include <stddef.h>

/* Allocation wrapper so test builds can inject failures with -DFAIL_ALLOC_AT=N. */
void *appMalloc(size_t size);

/* Consumes remaining characters on stdin up to '\n' or EOF.
 * Sets *sawNonSpace to 1 if any non-whitespace char appeared before '\n'/EOF
 * (may be NULL if caller does not need it). Returns 0 if '\n' was reached,
 * or ERR_EOF if EOF was reached before '\n'. */
int clearInputCheck(int *sawNonSpace);
void clearInput(void);

/* Reads a bounded line of printable ASCII text (1..maxLen chars after trim).
 * Re-prompts up to MAX_INPUT_ATTEMPTS times. Returns OK, ERR_INVALID, or ERR_EOF. */
int readText(const char *prompt, char *buf, int maxLen);

/* Parses a strict decimal integer token within [minVal, maxVal] using strtoll.
 * Exposed for Phase 2 unit testing (E-08). Returns OK or ERR_INVALID. */
int parseBoundedIntToken(const char *token, int minVal, int maxVal, int *out);

/* Reads an integer in [minVal, maxVal] using:
 *   1. non-blocking horizontal-whitespace / empty-line check
 *   2. bounded scanf("%31s", token)
 *   3. trailing-char check + clearInput()
 *   4. strtoll with errno/endptr/range validation before casting to int
 * Re-prompts up to MAX_INPUT_ATTEMPTS times. Returns OK, ERR_INVALID, or ERR_EOF. */
int readInt(const char *prompt, int minVal, int maxVal, int *out);

/* Single-attempt variant (useful for menu loop). */
int readIntOnce(const char *prompt, int minVal, int maxVal, int *out);

/* Safe bounded string copy with guaranteed null terminator. */
void safeCopy(char *dst, size_t size, const char *src);

/* Time formatting helpers. */
void formatTime(long epoch, char *buf, size_t size);
void formatDuration(long seconds, char *buf, size_t size);
void nowString(char buf[20]);

#endif /* UTILS_H */
