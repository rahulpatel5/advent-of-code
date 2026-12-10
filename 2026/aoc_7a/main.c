#include <stdio.h>
#include <time.h>
#include <inttypes.h>
#include <string.h>
#include <stdlib.h>
#include <stdbool.h>
#include "../../shared/c_utils.h"

/*
COLLECT instructions
IDENTIFY path to identify position of item
RETURN coordinates for item

split lines by spaces and commas
use regular patterns for the structure of lines to collect grouped data
this includes collecting coordinate data together and collecting
data with relative position data

there is likely a more efficient way to find the path to the item and then
work back from that, to find coordinates along the essential path
but I'll start with an approach of finding all possible coordinates
and then getting the coordinates of the final item

things I learned:
    alloc calls such as malloc() and alloc() need to be free()'d
    to pass a mutable array of strings to a function, need to use &char**
    when adding elements to the char** array, set size of element with malloc()
    when assigning to a dereferenced char*** array, need to do (*arr)[index]
    i.e. the square brackets is higher priority than the dereferencing
    use strcpy() to copy a char* array to a char** array
    remember to use strcmp() when comparing strings (obvs)
    always end main() with return 0
*/

const int64_t g_MAX_ELEMENTS_PER_LINE = 4;
const int64_t g_MAX_ELEMENT_LENGTH = 10;

typedef enum {
    UNKNOWN,
    COORDINATE,
    RELATIVE,
    BETWEEN,
    MAX_POS
} array_data_t;

void SortAndSaveInput(char* buffer, char*** coordinate_array, size_t* coordinate_index, char*** relative_array, size_t* relative_index, char*** between_array, size_t* between_index);
void FreeArray(char*** array, size_t array_length);
void FindCoordinatesOfItem(const char* target_item, int64_t* x_coordinates, int64_t* y_coordinates, char** coordinate_array, size_t coordinate_index, char** relative_array, size_t relative_index, char** between_array, size_t between_index, size_t line_count);

int main(int argc, char* argv[])
{
    // I don't understand why this is necessary
    // been trying to debug why the program fails to run without it
    // or putting a printf() call with a newline before the AddKnownCoordinates()
    // function (or, specifically, the 102nd iteration of the for loop in that)
    // used this stackoverflow answer: https://stackoverflow.com/a/7876756
    setvbuf(stdout, NULL, _IONBF, 0);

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

    size_t line_count = CountLines(file);
    // set up arrays to collect data
    // assume up to 4 elements per line
    char** coordinate_array = malloc(line_count * g_MAX_ELEMENTS_PER_LINE * sizeof(char*));
    size_t coordinate_index = 0;
    char** relative_position_array = malloc(line_count * g_MAX_ELEMENTS_PER_LINE * sizeof(char*));
    size_t relative_index = 0;
    char** between_position_array = malloc(line_count * g_MAX_ELEMENTS_PER_LINE * sizeof(char*));
    size_t between_index = 0;

    const uint16_t buffer_length = 80;
    char buffer[buffer_length];
    while (fgets(buffer, buffer_length, file)) {
        buffer[strcspn(buffer, "\n")] = 0;
        SortAndSaveInput(buffer, &coordinate_array, &coordinate_index, &relative_position_array, &relative_index, &between_position_array, &between_index);
    }
    fclose(file);

    int64_t x_coordinate = -1;
    int64_t y_coordinate = -1;
    const char* target_item = "SHOVEL";
    FindCoordinatesOfItem(target_item, &x_coordinate, &y_coordinate, coordinate_array, coordinate_index, relative_position_array, relative_index, between_position_array, between_index, line_count);
    if (x_coordinate == -1) {
        printf("Failed to find a solution\n");
        return -1;
    }
    printf("The coordinates of the target item are: %" PRId64 ",%" PRId64 "\n", x_coordinate, y_coordinate);

    mingw_gettimeofday(&end, NULL);
    uint64_t elapsed = ((end.tv_sec - start.tv_sec) * 1000000) + (end.tv_usec - start.tv_usec);
    printf("%" PRIu64 " microsec\n", elapsed);

    return 0;
}

void SortAndSaveInput(char* buffer, char*** coordinate_array, size_t* coordinate_index, char*** relative_array, size_t* relative_index, char*** between_array, size_t* between_index) {
    char* buffer_copy = buffer;
    char* token = strtok(buffer_copy, " ");
    char* destination = token;
    array_data_t type = UNKNOWN;
    while (token) {
        if ((strcmp(token, "is") == 0) || (strcmp(token, "from") == 0) || (strcmp(token, "and") == 0)) {
            token = strtok(NULL, " ,");
            continue;
        }

        if ((type == UNKNOWN) && (strcmp(token, "at") == 0)) {
            type = COORDINATE;
            (*coordinate_array)[*coordinate_index] = malloc(g_MAX_ELEMENT_LENGTH);
            strcpy((*coordinate_array)[*coordinate_index], destination);
            *coordinate_index += 1;
        } else if ((type == UNKNOWN) && (strcmp(token, "between") == 0)) {
            type = BETWEEN;
            (*between_array)[*between_index] = malloc(g_MAX_ELEMENT_LENGTH);
            strcpy((*between_array)[*between_index], destination);
            *between_index += 1;
        } else if ((type == UNKNOWN) && ((token[0] == '+') || (token[0] == '-'))) {
            type = RELATIVE;
            (*relative_array)[*relative_index] = malloc(g_MAX_ELEMENT_LENGTH);
            strcpy((*relative_array)[*relative_index], destination);
            *relative_index += 1;
        }

        if ((strcmp(token, "at") == 0) || (strcmp(token, "between") == 0)) {
            token = strtok(NULL, " ,");
            continue;
        }

        if (type == COORDINATE) {
            (*coordinate_array)[*coordinate_index] = malloc(g_MAX_ELEMENT_LENGTH);
            strcpy((*coordinate_array)[*coordinate_index], token);
            *coordinate_index += 1;
        } else if (type == BETWEEN) {
            (*between_array)[*between_index] = malloc(g_MAX_ELEMENT_LENGTH);
            strcpy((*between_array)[*between_index], token);
            *between_index += 1;
        } else if (type == RELATIVE) {
            (*relative_array)[*relative_index] = malloc(g_MAX_ELEMENT_LENGTH);
            strcpy((*relative_array)[*relative_index], token);
            *relative_index += 1;
        }

        token = strtok(NULL, " ,");
    }
}

void FreeArray(char*** array, size_t array_length) {
    for (size_t i = 0; i < array_length; i++) {
        free((*array)[i]);
    }
    free(*array);
    *array = NULL;
}

void AddKnownCoordinates(char*** known_positions, int64_t** x_coordinates, int64_t** y_coordinates, size_t* known_index, char** coordinate_array, size_t coordinate_index) {
    for (size_t i = 0; i < coordinate_index; i += 3) {
        (*known_positions)[*known_index] = malloc(g_MAX_ELEMENT_LENGTH);
        strcpy((*known_positions)[*known_index], coordinate_array[i]);

        // too lazy to handle potential error
        // will just look out for any warning printed to the terminal
        int64_t x_coord = GetNumber(coordinate_array[i + 1], 10);
        (*x_coordinates)[*known_index] = x_coord;

        int64_t y_coord = GetNumber(coordinate_array[i + 2], 10);
        (*y_coordinates)[*known_index] = y_coord;

        *known_index += 1;
    }
}

bool PositionFound(char* item, char*** known_positions, size_t* known_index) {
    for (size_t i = 0; i < *known_index; i++) {
        if (strcmp((*known_positions)[i], item) == 0) {
            return true;
        }
    }
    return false;
}

int64_t GetCoordinate(char* item, char*** known_positions, int64_t** coordinates, size_t *known_index) {
    for (size_t i = 0; i < *known_index; i++) {
        if (strcmp((*known_positions)[i], item) == 0) {
            return (*coordinates)[i];
        }
    }
    return -1;
}

void FindAndAddOtherCoordinates(char*** known_positions, int64_t** x_coordinates, int64_t** y_coordinates, size_t* known_index, char** relative_array, size_t relative_index, char** between_array, size_t between_index, const char* target) {
    size_t gap_between_relatives = 4;
    size_t gap_between_betweens = 3;
    size_t count_changes = 1;
    while (count_changes > 0) {
        count_changes = 0;
        for (size_t i = 0; i < relative_index; i += gap_between_relatives) {
            if (!PositionFound(relative_array[i], known_positions, known_index) && PositionFound(relative_array[i + (gap_between_relatives - 1)], known_positions, known_index)) {
                (*known_positions)[*known_index] = malloc(g_MAX_ELEMENT_LENGTH);
                strcpy((*known_positions)[*known_index], relative_array[i]);

                int64_t x_adjustment = GetNumber(relative_array[i + 1], 10);
                int64_t y_adjustment = GetNumber(relative_array[i + 2], 10);
                int64_t x_base_position = GetCoordinate(relative_array[i + (gap_between_relatives - 1)], known_positions, x_coordinates, known_index);
                int64_t y_base_position = GetCoordinate(relative_array[i + (gap_between_relatives - 1)], known_positions, y_coordinates, known_index);

                (*x_coordinates)[*known_index] = x_base_position + x_adjustment;
                (*y_coordinates)[*known_index] = y_base_position + y_adjustment;

                *known_index += 1;
                if (strcmp(relative_array[i], target) == 0) {
                    return;
                }

                count_changes++;
            }
        }

        for (size_t j = 0; j < between_index; j += gap_between_betweens) {
            if (!PositionFound(between_array[j], known_positions, known_index) && PositionFound(between_array[j + 1], known_positions, known_index) && PositionFound(between_array[j + 2], known_positions, known_index)) {
                (*known_positions)[*known_index] = malloc(g_MAX_ELEMENT_LENGTH);
                strcpy((*known_positions)[*known_index], between_array[j]);

                int64_t x_position_1 = GetCoordinate(between_array[j + 1], known_positions, x_coordinates, known_index);
                int64_t y_position_1 = GetCoordinate(between_array[j + 1], known_positions, y_coordinates, known_index);
                int64_t x_position_2 = GetCoordinate(between_array[j + 2], known_positions, x_coordinates, known_index);
                int64_t y_position_2 = GetCoordinate(between_array[j + 2], known_positions, y_coordinates, known_index);

                (*x_coordinates)[*known_index] = (x_position_1 + x_position_2) / 2;
                (*y_coordinates)[*known_index] = (y_position_1 + y_position_2) / 2;

                *known_index += 1;
                if (strcmp(between_array[j], target) == 0) {
                    return;
                }

                count_changes++;
            }
        }
    }
}

void FindCoordinatesOfItem(const char* target_item, int64_t* item_x_coordinate, int64_t* item_y_coordinate, char** coordinate_array, size_t coordinate_index, char** relative_array, size_t relative_index, char** between_array, size_t between_index, size_t line_count) {
    char** known_positions = malloc(line_count);
    int64_t* x_coordinates = calloc(line_count, sizeof(int64_t));
    int64_t* y_coordinates = calloc(line_count, sizeof(int64_t));
    size_t known_index = 0;

    AddKnownCoordinates(&known_positions, &x_coordinates, &y_coordinates, &known_index, coordinate_array, coordinate_index);

    FindAndAddOtherCoordinates(&known_positions, &x_coordinates, &y_coordinates, &known_index, relative_array, relative_index, between_array, between_index, target_item);

    for (size_t i = 0; i < known_index; i++) {
        if (strcmp(known_positions[i], target_item) == 0) {
            *item_x_coordinate = x_coordinates[i];
            *item_y_coordinate = y_coordinates[i];
            return;
        }
    }

    FreeArray(&coordinate_array, coordinate_index);
    FreeArray(&relative_array, relative_index);
    FreeArray(&between_array, between_index);
    FreeArray(&known_positions, known_index);
}
