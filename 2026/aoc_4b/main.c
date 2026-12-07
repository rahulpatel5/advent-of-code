#include <stdio.h>
#include <time.h>
#include <inttypes.h>
#include <string.h>
#include <stdlib.h>
#include "../../shared/c_utils.h"

/*
re-use and adapt solution to part 1
collect inputs, possibly as int array

can use previous approach to start with a more informed start point
could look at the barcode in chunks, i.e. subsets of the array
but not sure that's any faster than a simple for loop for each element
may save time by assuming all characters are present, or at least that
no easy shortcut to the answer is possible (no point counting unique letters)

is there a way to spot the wild cards and just check the non-wild card letters?

a smarter way may be to get the positions of each letter
if, for example, one letter was at positions [1, 6, 8, 9]
then it's easy to rule out a repeating pattern of <8
may be useful to print out the positions and figure out what to do from there

problem is above doesn't work due to wild cards and needing to account for them
could try generating sequences for each letter + wild cards
then look at the maximum gap between any instance
that should represent the minimum possible repeating pattern
and run the algorithm from there, with a reduced range of possible solutions
(it didn't help)

found flaw in my logic where I was checking if wild cards failed the condition
but only need to check non-wild card characters

COLLECT barcode
FIND the minimum repeating pattern
RETURN minimum
*/

const size_t UNIQUE_LETTERS = 7;
const int8_t WILDCARD = 6;

size_t GetTotalLength(FILE* file);
uint8_t GetLetterValue(int16_t c);
uint64_t GetMinimumInstructions(int8_t* barcode, size_t barcode_length);

int main(int argc, char* argv[])
{
    struct timeval start, end;
    mingw_gettimeofday(&start, NULL);

    // read puzzle input
    FILE* file;
    // file = fopen("test_input.txt", "r");
    file = fopen("../aoc_4a/input.txt", "r");
    if (!file) {
        printf("Error opening file\n");
        return -1;
    }

    size_t total_length = GetTotalLength(file);
    int8_t* full_barcode = calloc(total_length, sizeof(int8_t));
    int32_t c;
    size_t index = 0;
    while ((c = fgetc(file)) != EOF) {
        if (c == '\n') {
            continue;
        }
        int8_t letter_val = GetLetterValue(c);
        if (letter_val == 10) {
            return -1;
        }
        full_barcode[index++] = letter_val;
    }
    fclose(file);

    uint64_t min = GetMinimumInstructions(full_barcode, total_length);
    printf("Minimum number of instructions needed: %" PRIu64 "\n", min);

    mingw_gettimeofday(&end, NULL);
    uint64_t elapsed = ((end.tv_sec - start.tv_sec) * 1000000) + (end.tv_usec - start.tv_usec);
    printf("%" PRIu64 " microsec\n", elapsed);
}

size_t GetTotalLength(FILE* file) {
    size_t total_length = 0;
    const uint64_t buffer_length = 40;
    char barcode[buffer_length];
    while (fgets(barcode, buffer_length, file)) {
        barcode[strcspn(barcode, "\n")] = 0;
        total_length += strlen(barcode);
    }
    rewind(file);
    return total_length;
}

uint8_t GetLetterValue(int16_t c) {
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

void GetCharacterCounts(uint64_t* counts, int8_t* barcode, size_t barcode_length) {
    for (size_t i = 0; i < barcode_length; i++) {
        counts[barcode[i]]++;
    }
}

void GetBounds(uint64_t* bounds, uint64_t* counts, uint64_t wildcard_count) {
    uint64_t position = 0;
    for (size_t i = 0; i < WILDCARD; i++) {
        // lower bounds in first positions
        bounds[i] = position;
        // upper bounds in later positions
        position += counts[i] + wildcard_count;
        bounds[i + (UNIQUE_LETTERS - 1)] = position;
    }
}

void GetCharacterPositions(size_t* positions, uint64_t* bounds, int8_t* barcode, size_t barcode_length) {
    uint64_t* current_counts = calloc(UNIQUE_LETTERS - 1, sizeof(uint64_t));
    for (size_t i = 0; i < barcode_length; i++) {
        if (barcode[i] != WILDCARD) {
            positions[bounds[barcode[i]] + current_counts[barcode[i]]++] = i;
        } else {
            for (size_t j = 0; j < WILDCARD; j++) {
                positions[bounds[j] + current_counts[j]++] = i;
            }
        }
    }
}

int8_t FitsPattern(uint64_t* positions, uint64_t gap, uint64_t current, uint64_t upper_bound, uint64_t lower_bound) {
    for (size_t i = upper_bound; i >= lower_bound; i--) {
        if (current - positions[i] == gap) {
            return 1;
        } else if (current - positions[i] > gap) {
            return 0;
        }
        if (i == lower_bound) {
            return 0;
        }
    }
    return 0;
}

int8_t DoesPatternWork(uint64_t* positions, uint64_t* bounds, uint64_t gap, int8_t* barcode) {
    for (size_t i = 0; i < WILDCARD; i++) {
        for (size_t j = bounds[i] + gap; j < bounds[i + (UNIQUE_LETTERS - 1)]; j++) {
            // only care if we're comparing against a non-wild card character
            if ((barcode[positions[j]] != WILDCARD) && (FitsPattern(positions, gap, positions[j], j - 1, bounds[i]) < 1)) {
                return 0;
            }
        }
    }
    return 1;
}

uint64_t GetMinimumInstructions(int8_t* barcode, size_t barcode_length) {
    uint64_t* character_counts = calloc(UNIQUE_LETTERS, sizeof(uint64_t));
    GetCharacterCounts(character_counts, barcode, barcode_length);
    uint64_t wildcard_count = character_counts[WILDCARD];
    uint64_t* counts_with_wildcard = calloc(UNIQUE_LETTERS - 1, sizeof(uint64_t));
    for (size_t i = 0; i < WILDCARD; i++) {
        counts_with_wildcard[i] = character_counts[i] + wildcard_count;
    }

    // simulate a 2d array, using concepts in this Stack Overflow answer:
    // https://stackoverflow.com/a/9384356
    uint64_t* bounds = calloc((UNIQUE_LETTERS - 1) * 2, sizeof(uint64_t));
    GetBounds(bounds, character_counts, wildcard_count);
    size_t* character_positions = calloc(bounds[(UNIQUE_LETTERS - 1) * 2 - 1], sizeof(size_t));
    GetCharacterPositions(character_positions, bounds, barcode, barcode_length);

    for (uint64_t i = 1; i <= barcode_length; i++) {
        int8_t pattern_works = DoesPatternWork(character_positions, bounds, i, barcode);
        if (pattern_works > 0) {
            return i;
        }
    }
    return barcode_length;
}
