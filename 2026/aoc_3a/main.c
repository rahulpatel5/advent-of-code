#include <stdio.h>
#include <time.h>
#include <inttypes.h>
#include <stdbool.h>
#include "../../shared/c_utils.h"

/*
RECORD each point in an array
FOR each point:
    IDENTIFY adjacent points that are to the right or below
    IF other corners exist at equal distances:
        INCREMENT count of squares
RETURN count of squares

visualising what map template looks like, with rows and columns
 012345
0......
1......
2......
3......
4......
5......
*/

typedef struct {
    int64_t x;
    int64_t y;
} position;

uint64_t GetSquares(FILE* file);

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

    uint64_t count_of_squares = GetSquares(file);
    printf("The map contains %" PRIu64 " squares\n", count_of_squares);

    mingw_gettimeofday(&end, NULL);
    uint64_t elapsed = ((end.tv_sec - start.tv_sec) * 1000000) + (end.tv_usec - start.tv_usec);
    printf("%" PRIu64 " microsec\n", elapsed);
}

size_t CountAllPoints(FILE* file) {
    size_t count = 0;
    int64_t c;
    while ((c = fgetc(file)) != EOF) {
        if (c == '#') {
            count++;
        }
    }
    rewind(file);
    return count;
}

position* CollectPoints(FILE* file, size_t arr_length) {
    position* points = calloc(arr_length, sizeof(position));
    int32_t c;
    size_t index = 0;
    size_t x_pos = 0;
    size_t y_pos = 0;
    while ((c = fgetc(file)) != EOF) {
        if (c == '\n') {
            x_pos = 0;
            y_pos++;
            continue;
        }

        if (c == '#') {
            points[index].x = x_pos;
            points[index].y = y_pos;
            index++;
        }
        x_pos++;
    }
    fclose(file);

    return points;
}

void GetPointsByRowAndColumn(size_t* points_by_col, size_t* points_by_row, position* points, size_t arr_length) {
    for (size_t i = 0; i < arr_length; i++) {
        points_by_col[i] = points[i].x;
        points_by_row[i] = points[i].y;
    }
}

bool PointIsPresent(position* points, size_t arr_length, size_t x_pos, size_t y_pos, size_t start_index) {
    for (size_t i = start_index + 1; i < arr_length; i++) {
        if ((points[i].y > y_pos) || ((points[i].y == y_pos) && (points[i].x > x_pos))) {
            return 0;
        }
        if ((points[i].x == x_pos) && (points[i].y == y_pos)) {
            return 1;
        }
    }
    return 0;
}

uint64_t IsValidSquare(position* points, size_t arr_length, size_t x_pos, size_t y_pos, size_t distance, size_t top_right_index) {
    // check bottom-left and bottom-right corners of square
    return (PointIsPresent(points, arr_length, x_pos, y_pos + distance, top_right_index) && PointIsPresent(points, arr_length, x_pos + distance, y_pos + distance, top_right_index)) ? 1 : 0;
}

uint64_t CountSquares(position* points, size_t arr_length, size_t* points_by_col, size_t* points_by_row) {
    uint64_t squares = 0;
    for (size_t i = 0; i < arr_length; i++) {
        size_t current_row = points_by_row[i];
        for (size_t j = i + 1; j < arr_length; j++) {
            if (points_by_row[j] != current_row) {
                break;
            }
            size_t distance = points_by_col[j] - points_by_col[i];
            squares += IsValidSquare(points, arr_length, points_by_col[i], points_by_row[i], distance, j);
        }
    }
    return squares;
}

uint64_t GetSquares(FILE* file) {
    size_t count_of_points = CountAllPoints(file);
    position* points = CollectPoints(file, count_of_points);

    size_t* points_by_col = calloc(count_of_points, sizeof(size_t));
    size_t* points_by_row = calloc(count_of_points, sizeof(size_t));
    GetPointsByRowAndColumn(points_by_col, points_by_row, points, count_of_points);

    return CountSquares(points, count_of_points, points_by_col, points_by_row);
}
