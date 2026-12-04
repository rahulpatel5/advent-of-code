#include <stdio.h>
#include <time.h>
#include <inttypes.h>
#include <string.h>
#include <stdlib.h>
#include "../../shared/c_utils.h"

/*
FOR each barcode:
    FIND the minimum repeating pattern
    ADD minimum to total
RETURN total

may be able to collect more information to simplify process
can get unique characters and count of wild cards
examples:
- if there are only wild cards, the minimum is 1
- if there is one non-wild card letter, the minimum is 1
- if there's a total of 3 letters with two non-wild card letters, the min is 2-3

in more complicated cases, can look at increasing pattern sizes
i.e. try if 1 repeating pattern could work, or 2, or 3...
*/

const size_t UNIQUE_LETTERS = 7;
const int8_t WILDCARD = 6;

uint64_t GetMinimumInstructions(char* barcode, size_t barcode_length);

int main(int argc, char* argv[])
{
    struct timeval start, end;
    mingw_gettimeofday(&start, NULL);

    // read puzzle input
    FILE* file;
    // file = fopen("test_input.txt", "r");
    file = fopen("input.txt", "r");
    if (!file) {
        printf("Error opening file\n");
        return -1;
    }

    const uint16_t buffer_length = 20;
    char barcode[buffer_length];
    size_t barcode_length;
    uint64_t total = 0;
    while (fgets(barcode, buffer_length, file)) {
        barcode[strcspn(barcode, "\n")] = 0;
        barcode_length = strlen(barcode);
        uint64_t min = GetMinimumInstructions(barcode, barcode_length);
        if (min == 0) {
            return -1;
        }
        total += min;
    }
    fclose(file);

    printf("Total number of instructions needed: %" PRIu64 "\n", total);

    mingw_gettimeofday(&end, NULL);
    uint64_t elapsed = ((end.tv_sec - start.tv_sec) * 1000000) + (end.tv_usec - start.tv_usec);
    printf("%" PRIu64 " microsec\n", elapsed);
}

uint8_t GetLetterValue(char c) {
    switch (c)
    {
        case 'r': return 0;
        case 'o': return 1;
        case 'y': return 2;
        case 'g': return 3;
        case 'b': return 4;
        case 'v': return 5;
        case '?': return 6;
        default: {
            printf("Got non-valid character: %d\n", c);
            return 10;
        }
    }
}

int8_t* CollectLetters(char* barcode, size_t barcode_length) {
    int8_t* counts = calloc(UNIQUE_LETTERS, sizeof(int8_t));
    for (size_t i = 0; i < barcode_length; i++) {
        uint8_t letter_value = GetLetterValue(barcode[i]);
        if (letter_value == 10) {
            counts[0] = -1;
            return counts;
        }
        counts[letter_value]++;
    }
    return counts;
}

int8_t CountUniqueLetters(int8_t* letter_counts, int8_t exclude_wild_card) {
    int8_t count = 0;
    for (size_t i = 0; i < UNIQUE_LETTERS - exclude_wild_card; i++) {
        if (letter_counts[i] > 0) {
            count++;
        }
    }
    return count;
}

int8_t* GetBarcodeInNumbers(char* barcode_char, size_t barcode_length) {
    int8_t* barcode = calloc(barcode_length, sizeof(int8_t));
    for (size_t i = 0; i < barcode_length; i++) {
        barcode[i] = GetLetterValue(barcode_char[i]);
    }
    return barcode;
}

uint64_t FindMinimum(char* barcode_char, size_t barcode_length, int8_t unique_count) {
    int8_t* barcode_int = GetBarcodeInNumbers(barcode_char, barcode_length);
    for (int8_t i = unique_count; i < barcode_length; i++) {
        int8_t* repeating_pattern = calloc(i, sizeof(int8_t));
        for (int8_t j = 0; j < i; j++) {
            repeating_pattern[j] = barcode_int[j];
        }

        int8_t pattern_works = 1;
        for (int8_t k = i; k < barcode_length; k++) {
            if (repeating_pattern[k % i] == WILDCARD) {
                if (barcode_int[k] != WILDCARD) {
                    repeating_pattern[k % i] = barcode_int[k];
                }
            } else if (barcode_int[k] == WILDCARD) {
                continue;
            } else if (barcode_int[k] != repeating_pattern[k % i]) {
                pattern_works = 0;
                break;
            }
        }
        if (pattern_works > 0) {
            return i;
        }
    }
    return barcode_length;
}

uint64_t GetMinimumInstructions(char* barcode, size_t barcode_length) {
    int8_t* letter_counts = CollectLetters(barcode, barcode_length);
    if (letter_counts[0] == -1) {
        return 0;
    }

    int8_t unique_non_wild_card_letters = CountUniqueLetters(letter_counts, 1);
    if (unique_non_wild_card_letters <= 1) {
        return 1;
    }

    return FindMinimum(barcode, barcode_length, unique_non_wild_card_letters);
}
