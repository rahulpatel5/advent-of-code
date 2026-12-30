#ifndef C_UTILS_H
#define C_UTILS_H

#include <inttypes.h>
#include <stdlib.h>
#include <stdio.h>

const int64_t utils_ERROR = -999999;

int64_t GetNumber(char* input, uint64_t base) {
    char* endptr;
    int64_t number = strtoll(input, &endptr, base);
    if (*endptr) {
        printf("Got a non-numeric character: %s\n", endptr);
        return utils_ERROR;
    }
    return number;
}

size_t CountLines(FILE* file) {
    size_t count_lines = 0;
    char c;
    while ((c = fgetc(file)) != EOF) {
        if (c == '\n') {
            count_lines++;
        }
    }
    rewind(file);
    return count_lines;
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

// frees array where memory has been manually assigned for each char* element
void FreeCharArray(char** arr, size_t length) {
    for (size_t i = 0; i < length; i++) {
        free(arr[i]);
        arr[i] = NULL;
    }
    free(arr);
    arr = NULL;
}

#endif // C_UTILS_H
