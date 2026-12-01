#ifndef C_UTILS_H
#define C_UTILS_H

#include <inttypes.h>
#include <stdlib.h>
#include <stdio.h>

int64_t GetNumber(char* input, uint64_t base) {
    char* endptr;
    int64_t number = strtoll(input, &endptr, base);
    if (*endptr) {
        printf("Got a non-numeric character: %s\n", endptr);
        return -999999;
    }
    return number;
}

// to use with qsort
int ascending_order(const void* value1, const void* value2) {
    int a = *((int*)value1);
    int b = *((int*)value2);
    if (a > b) {
        return 1;
    } else if (a < b) {
        return -1;
    } else {
        return 0;
    }
}
int descending_order(const void* value1, const void* value2) {
    int a = *((int*)value1);
    int b = *((int*)value2);
    if (a < b) {
        return 1;
    } else if (a > b) {
        return -1;
    } else {
        return 0;
    }
}

#endif // C_UTILS_H
