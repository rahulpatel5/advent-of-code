#include <stdio.h>
#include <time.h>
#include <inttypes.h>
#include <stdbool.h>
#include "../../shared/c_utils.h"

/*
re-use solution to part 1 and add logic to handle rotation

RECORD each point in an array
FOR each point:
    IDENTIFY adjacent points that are to the right and/or below
    IF other corners exist at equal distances:
        INCREMENT count of squares
RETURN count of squares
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
    // file = fopen("../aoc_3a/test_input.txt", "r");
    file = fopen("../aoc_3a/input.txt", "r");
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

/*
visualise getting to the other corners
the following points are known:
 012345
0.#....
1.....#
2......
3......
4......
5......

we can view the x distance and y distance like this:
  <-4->       x-distance = 4
0.#.... |     y-distance = 1
1.....# | 1

then what we're doing is looking for points at where the other corners would be:
 012345
0.#....
1.....#
2......
3x.....
4....x.
5......
*/
uint64_t IsValidSquare(position* points, size_t arr_length, size_t x_pos, size_t y_pos, size_t x_distance, size_t y_distance, size_t top_left_index) {
    // check other corners of square
    return (PointIsPresent(points, arr_length, x_pos - y_distance, y_pos + x_distance, top_left_index) && PointIsPresent(points, arr_length, x_pos + (x_distance - y_distance), y_pos + (y_distance + x_distance), top_left_index)) ? 1 : 0;
}

uint64_t CountSquares(position* points, size_t arr_length, size_t* points_by_col, size_t* points_by_row) {
    uint64_t squares = 0;
    size_t max_y = points_by_row[arr_length - 1];
    for (size_t i = 0; i < arr_length; i++) {
        for (size_t j = i + 1; j < arr_length; j++) {
            // look for a point that's to the right and below the first point
            // so, skip if we're to the left or directly below
            if (points_by_col[j] > points_by_col[i]) {
                size_t x_distance = points_by_col[j] - points_by_col[i];
                size_t y_distance = points_by_row[j] - points_by_row[i];
                // skip if we're going too far down or to the left
                // it shouldn't be possible to be beyond the right border
                if ((points_by_row[i] + x_distance > max_y) || (points_by_col[i] < y_distance) || (points_by_row[j] + x_distance > max_y)) {
                    continue;
                }
                squares += IsValidSquare(points, arr_length, points_by_col[i], points_by_row[i], x_distance, y_distance, i);
            }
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
