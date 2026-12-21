#ifndef UTILS_H
#define UTILS_H

#include <stddef.h>

void *appMalloc(size_t size);


int clearInputCheck(int *sawNonSpace);
void clearInput(void);


int readText(const char *prompt, char *buf, int maxLen);


int parseBoundedIntToken(const char *token, int minVal, int maxVal, int *out);


int readInt(const char *prompt, int minVal, int maxVal, int *out);


int readIntOnce(const char *prompt, int minVal, int maxVal, int *out);


void safeCopy(char *dst, size_t size, const char *src);


void formatTime(long epoch, char *buf, size_t size);
void formatDuration(long seconds, char *buf, size_t size);
void nowString(char buf[20]);

#endif 
