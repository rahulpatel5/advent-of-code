#include <stdio.h>
#include <time.h>
#include <inttypes.h>
#include <string.h>
#include <stdlib.h>
#include "../../shared/c_utils.h"

/*
FOR each line:
    READ number
FOR number array:
    SORT array
    COUNT instances of each unique number
RETURN product of 3 most common numbers
*/

void SortIdArrays(int64_t* unique_ids, int64_t* counts, size_t array_length);
size_t CountUnique(int64_t* array, size_t array_length);

int main(int argc, char* argv[])
{
    struct timeval start, end;
    mingw_gettimeofday(&start, NULL);

    // read puzzle input
    FILE* file;
    // file = fopen("test_input.txt", "r");
    file = fopen("input.txt", "r");
    if (file == NULL) {
        printf("Error opening file.\n");
        return 1;
    }

    const uint16_t buffer_length = 256;
    char buffer[buffer_length];
    size_t lines = CountLines(file);
    int64_t id_array[lines - 1];
    size_t index = 0;
    while (fgets(buffer, buffer_length, file)) {
        buffer[strcspn(buffer, "\n")] = 0;
        int64_t number = GetNumber(buffer, 10);
        id_array[index++] = number;
    }
    fclose(file);

    qsort(id_array, index - 1, sizeof(int64_t), ascending_order);
    size_t count_unique = CountUnique(id_array, index);
    int64_t* unique_ids = calloc(count_unique, sizeof(int64_t));
    int64_t* id_counts = calloc(count_unique, sizeof(int64_t));

    size_t unique_counter = 0;
    unique_ids[unique_counter] = id_array[0];
    id_counts[unique_counter] = 1;
    for (size_t j = 1; j < index - 1; j++) {
        if (id_array[j - 1] == id_array[j]) {
            id_counts[unique_counter] += 1;
        } else {
            unique_counter++;
            unique_ids[unique_counter] = id_array[j];
            id_counts[unique_counter] = 1;
        }
    }

    if (unique_counter < 3) {
        printf("Expected at least 3 unique IDs. But got less than that: %llu\n", unique_counter);
        return -1;
    }
    SortIdArrays(unique_ids, id_counts, unique_counter + 1);
    printf("Product of 3 most common IDs: %" PRIu64 "\n", unique_ids[0] * unique_ids[1] * unique_ids[2]);

    mingw_gettimeofday(&end, NULL);
    int64_t elapsed = ((end.tv_sec - start.tv_sec) * 1000000) + (end.tv_usec - start.tv_usec);
    printf("%" PRIu64 " microsec\n", elapsed);
}

void SortIdArrays(int64_t* unique_ids, int64_t* counts, size_t array_length) {
    while (1) {
        uint64_t changes = 0;
        for (size_t i = 1; i < array_length; i++) {
            if (counts[i - 1] < counts[i]) {
                int64_t tmp_count = counts[i];
                counts[i] = counts[i - 1];
                counts[i - 1] = tmp_count;

                int64_t tmp_id = unique_ids[i];
                unique_ids[i] = unique_ids[i - 1];
                unique_ids[i - 1] = tmp_id;

                changes++;
            }
        }
        if (changes == 0) {
            return;
        }
    }
}

size_t CountUnique(int64_t* array, size_t array_length) {
    size_t count = 1;
    for (size_t i = 1; i < array_length; i++) {
        if (array[i - 1] != array[i]) {
            count++;
        }
    }
    return count;
}
