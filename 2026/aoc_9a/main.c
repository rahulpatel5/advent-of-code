#include <stdio.h>
#include <time.h>
#include <inttypes.h>
#include <string.h>
#include <stdbool.h>
#include "../../shared/c_utils.h"

/*
WHILE changes possible:
    DEDUCE trace or other for position
RETURN total time to print board

I feel like my initial logic is too complex, trying to account for each case
might be simpler to try each position and count if there's only one valid option
the second part might ask about something where this wouldn't work
but no point making a known problem harder based on speculation

it would be a more flexible way to give directions to each trace
then can use the adjusted positions and test if this causes an error
only need to check 1 position away since we're looking for guaranteed positions

if I add obstructions around the whole outside of the board
then I don't need to check for out of bounds separately
nope, that involves mutating a string. Better to add an out of bounds check

things I learned:
    check that coordinates are going in a consistent direction!!
    if logic isn't working, chuck it and try again
*/

#define DIRECTIONS 4

const int64_t g_ROW_POSITION_FACTOR = 1;
const int64_t g_COL_POSITION_FACTOR = 1000;
const int64_t g_CARDINALS[DIRECTIONS][2] = {
    {0,1},  // east
    {-1,0}, // north
    {0,-1}, // west
    {1,0}   // south
};
const char g_CHAR_ERROR = -1;
const int64_t g_JOIN_ERROR = -2;

void AddLineToBoard(char*** board, int64_t* line_count, int64_t line_length, char* buffer);
void DeduceTraces(char*** board, int64_t line_count, int64_t line_length);
int64_t TimeToPrintBoard(char** board, int64_t line_count, int64_t line_length);
void VisualiseBoard(char*** board, int64_t line_count);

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

    size_t lines = CountLines(file);
    char** board = malloc(lines * sizeof(char*));
    int64_t line_length = 0;
    int64_t line_count = 0;
    const uint16_t buffer_length = 256;
    char buffer[buffer_length];
    while (fgets(buffer, buffer_length, file)) {
        buffer[strcspn(buffer, "\n")] = 0;
        if (line_length == 0) {
            line_length = strlen(buffer);
        }
        AddLineToBoard(&board, &line_count, line_length, buffer);
    }
    fclose(file);

    DeduceTraces(&board, line_count, line_length);
    // VisualiseBoard(&board, line_count);

    int64_t time_taken = TimeToPrintBoard(board, line_count, line_length);
    FreeCharArray(board, lines);
    printf("Time taken to print board: %" PRIi64 " microseconds\n", time_taken);

    mingw_gettimeofday(&end, NULL);
    uint64_t elapsed = ((end.tv_sec - start.tv_sec) * 1000000) + (end.tv_usec - start.tv_usec);
    printf("%" PRIu64 " microsec\n", elapsed);

    return 0;
}

void AddLineToBoard(char*** board, int64_t* line_count, int64_t line_length, char* buffer) {
    (*board)[*line_count] = malloc(line_length * sizeof(char));
    strcpy((*board)[(*line_count)++], buffer);
}

bool IsPositionInBounds(int64_t row, int64_t col, int64_t line_count, int64_t line_length) {
    return ((row >= 0) && (row < line_count) && (col >= 0) && (col < line_length));
}

char GetObjectAtPosition(char*** board, int64_t row, int64_t col, int64_t line_count, int64_t line_length) {
    if (!IsPositionInBounds(row, col, line_count, line_length)) {
        return g_CHAR_ERROR;
    }
    return (*board)[row][col];
}

void AddTraceAtPosition(char*** board, int64_t row, int64_t col, char trace) {
    (*board)[row][col] = trace;
}

// 1: available join, 0: no join, g_JOIN_ERROR: non-valid join
int64_t TraceHasReceivingJoin(char trace, size_t direction) {
    switch (trace)
    {
    case '|': return ((direction == 1) || (direction == 3)) ? 1 : g_JOIN_ERROR;
    case '-': return ((direction == 0) || (direction == 2)) ? 1 : g_JOIN_ERROR;
    case 'F': return ((direction == 1) || (direction == 2)) ? 1 : g_JOIN_ERROR;
    case '7': return ((direction == 0) || (direction == 1)) ? 1 : g_JOIN_ERROR;
    case 'L': return ((direction == 2) || (direction == 3)) ? 1 : g_JOIN_ERROR;
    case 'J': return ((direction == 0) || (direction == 3)) ? 1 : g_JOIN_ERROR;
    case '.': return 0;
    default:  return g_JOIN_ERROR;
    }
}

char GetTrace(int64_t direction_1, int64_t direction_2) {
    if ((direction_1 == 0) && (direction_2 == 1)) return 'L';
    if ((direction_1 == 0) && (direction_2 == 2)) return '-';
    if ((direction_1 == 0) && (direction_2 == 3)) return 'F';
    if ((direction_1 == 1) && (direction_2 == 2)) return 'J';
    if ((direction_1 == 1) && (direction_2 == 3)) return '|';
    if ((direction_1 == 2) && (direction_2 == 3)) return '7';
    printf("Given unexpected directions in GetTrace()\n");
    exit(1);
}

int64_t CountActualJoins(char*** board, int64_t row, int64_t col, int64_t line_count, int64_t line_length) {
    int64_t max_join_count = 0;
    for (size_t i = 0; i < DIRECTIONS; i++) {
        int64_t status = TraceHasReceivingJoin(GetObjectAtPosition(board, row + g_CARDINALS[i][0], col + g_CARDINALS[i][1], line_count, line_length), i);
        if (status == 1) {
            max_join_count++;
        }
    }
    return max_join_count;
}

int64_t CountMaxPossibleJoins(char*** board, int64_t row, int64_t col, int64_t line_count, int64_t line_length) {
    int64_t max_join_count = 0;
    for (size_t i = 0; i < DIRECTIONS; i++) {
        int64_t status = TraceHasReceivingJoin(GetObjectAtPosition(board, row + g_CARDINALS[i][0], col + g_CARDINALS[i][1], line_count, line_length), i);
        if (status != g_JOIN_ERROR) {
            max_join_count++;
        }
    }
    return max_join_count;
}

char FindFixedTrace(char*** board, int64_t row, int64_t col, int64_t line_count, int64_t line_length) {
    int64_t first_direction = g_JOIN_ERROR;
    for (size_t i = 0; i < DIRECTIONS; i++) {
        if (TraceHasReceivingJoin(GetObjectAtPosition(board, row + g_CARDINALS[i][0], col + g_CARDINALS[i][1], line_count, line_length), i) == 1) {
            if (first_direction == g_JOIN_ERROR) {
                first_direction = i;
            } else {
                return GetTrace(first_direction, i);
            }
        }
    }
    printf("Failed to find a trace in FindFixedTrace()\n");
    exit(1);
}

char FindValidTrace(char*** board, int64_t row, int64_t col, int64_t line_count, int64_t line_length) {
    int64_t first_direction = g_JOIN_ERROR;
    for (size_t i = 0; i < DIRECTIONS; i++) {
        if (TraceHasReceivingJoin(GetObjectAtPosition(board, row + g_CARDINALS[i][0], col + g_CARDINALS[i][1], line_count, line_length), i) >= 0) {
            if (first_direction == g_JOIN_ERROR) {
                first_direction = i;
            } else {
                return GetTrace(first_direction, i);
            }
        }
    }
    printf("Failed to find a trace in FindValidTrace()\n");
    exit(1);
}

void AddDeducibleTraces(char*** board, int64_t line_count, int64_t line_length, size_t* change_count) {
    for (int64_t row = 0; row < line_count; row++) {
        for (int64_t col = 0; col < line_length; col++) {
            if (GetObjectAtPosition(board, row, col, line_count, line_length) != '.') {
                continue;
            }

            if (CountActualJoins(board, row, col, line_count, line_length) == 2) {
                char fixed_trace = FindFixedTrace(board, row, col, line_count, line_length);
                AddTraceAtPosition(board, row, col, fixed_trace);
                (*change_count)++;
            } else if (CountMaxPossibleJoins(board, row, col, line_count, line_length) == 2) {
                char valid_trace = FindValidTrace(board, row, col, line_count, line_length);
                AddTraceAtPosition(board, row, col, valid_trace);
                (*change_count)++;
            }
        }
    }
}

void DeduceTraces(char*** board, int64_t line_count, int64_t line_length) {
    size_t change_count = 1;
    while (change_count > 0) {
        change_count = 0;
        AddDeducibleTraces(board, line_count, line_length, &change_count);
    }
}

int64_t TimeToPrintTrace(char trace) {
    switch (trace)
    {
    case '|': return 2;
    case '-': return 3;
    case 'F': return 5;
    case '7': return 7;
    case 'L': return 11;
    case 'J': return 13;
    default:  return 0;
    }
}

int64_t TimeToPrintBoard(char** board, int64_t line_count, int64_t line_length) {
    int64_t time = 0;
    for (size_t row = 0; row < line_count; row++) {
        for (size_t col = 0; col < line_length; col++) {
            time += TimeToPrintTrace(GetObjectAtPosition(&board, row, col, line_count, line_length)) * (1 + row * g_ROW_POSITION_FACTOR + col * g_COL_POSITION_FACTOR);
        }
    }
    return time;
}

void VisualiseBoard(char*** board, int64_t line_count) {
    for (int64_t i = 0; i < line_count; i++) {
        printf("%s\n", (*board)[i]);
    }
}
