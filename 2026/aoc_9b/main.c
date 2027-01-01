#include <stdio.h>
#include <time.h>
#include <inttypes.h>
#include <string.h>
#include <stdbool.h>
#include "../../shared/c_utils.h"

/*
re-use the solution to part 1
need to figure out logic to fill in some spaces where there is a choice
the brute force way would be to try each trace until finding a combination that
works. But this is likely to take too long
need to focus on points that are most important, e.g. crossways
something that might be helpful is to track what traces are options in each
position, which might help to understand approaches that may work and
help to fill in the puzzle once other positions are filled

just realised I missed an important part of the puzzle: that it's one circuit
need to avoid closed loops
so, the two main conditions are:
- fill the board (no damaged positions left)
- create a circuit that spans the entire board (except obstructions)

a few things that may help:
- following each connection and finding the end points
- can make sure that end points don't connect together (if they're adjacent)
- holding position data for free spaces

things I learned:
    - can use __FUNCTION__ to call the name of the current function in printf()
    - checking for possible errors and including debugging info is helpful
    - creating a function to print output for important errors is very helpful
    - small functions are much easier to manage and debug
    - I tend to focus too much on writing code, instead of planning what I need

WHILE board is unfilled:
    DEDUCE trace or other for position
    IDENTIFY other positions that can be filled
RETURN total time to print filled board
*/

#define TOLERANCE 3

const int64_t g_ROW_POSITION_FACTOR = 1;
const int64_t g_COL_POSITION_FACTOR = 1000;
typedef struct {
    int64_t x;
    int64_t y;
} position_t;
typedef enum {
    EAST,
    NORTH,
    WEST,
    SOUTH,
    MAX_DIRECTIONS
} direction_t;
const position_t g_CARDINALS[MAX_DIRECTIONS] = {
    {1,0},  // east
    {0,-1}, // north
    {-1,0}, // west
    {0,1}   // south
};

const char g_CHAR_ERROR = -1;
const int64_t g_JOIN_ERROR = -2;
const size_t g_MAX_CHARS = 6;
const char* g_CHARACTERS = "|-F7LJ";

void AddLineToBoard(char*** board, int64_t* line_count, int64_t line_length, char* buffer);
void DeduceTraces(char*** board, int64_t line_count, int64_t line_length, int64_t* free_space_count);
int64_t CountAllInstancesOfObject(char*** board, char target, int64_t line_count, int64_t line_length);
void FillBoard(char*** board, int64_t line_count, int64_t line_length, int64_t* free_space_count);
void CheckForNonValidJoins(char*** board, int64_t line_count, int64_t line_length);
int64_t TimeToPrintBoard(char** board, int64_t line_count, int64_t line_length);
void VisualiseBoard(char*** board, int64_t line_count);
void VisualiseBoardSelection(char*** board, position_t position, int64_t max_tolerance, int64_t line_count, int64_t line_length);

char GetObjectAtPosition(char*** board, position_t position, int64_t line_count, int64_t line_length);

int main(int argc, char* argv[])
{
    struct timeval start, end;
    mingw_gettimeofday(&start, NULL);

    // read puzzle input
    FILE* file;
    // file = fopen("../aoc_9a/test_input.txt", "r");
    file = fopen("../aoc_9a/input.txt", "r");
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

    int64_t free_space_count = CountAllInstancesOfObject(&board, '.', line_count, line_length);
    DeduceTraces(&board, line_count, line_length, &free_space_count);

    FillBoard(&board, line_count, line_length, &free_space_count);
    CheckForNonValidJoins(&board, line_count, line_length);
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

/* SIMPLE FUNCTIONS HANDLING POSITION */
bool IsPositionInBounds(position_t position, int64_t line_count, int64_t line_length) {
    return ((position.y >= 0) && (position.y < line_count) && (position.x >= 0) && (position.x < line_length));
}

char GetObjectAtPosition(char*** board, position_t position, int64_t line_count, int64_t line_length) {
    if (!IsPositionInBounds(position, line_count, line_length)) {
        return g_CHAR_ERROR;
    }
    return (*board)[position.y][position.x];
}

void NonValidDirection(direction_t dir, const char* function_name) {
    if (!(dir >= 0 && dir < MAX_DIRECTIONS)) {
        printf("ERROR: Got an unexpected direction %d in %s\n", dir, function_name);
        exit(1);
    }
}

void NonValidTrace(char trace, const char* function_name) {
    printf("ERROR: Given an unexpected trace %c in %s()\n", trace, function_name);
    exit(1);
}

position_t GetNewPosition(position_t current, direction_t dir) {
    NonValidDirection(dir, __FUNCTION__);
    position_t new_position = {current.x + g_CARDINALS[dir].x, current.y + g_CARDINALS[dir].y};
    return new_position;
}

bool IsSamePosition(position_t pos_1, position_t pos_2) {
    return ((pos_1.x == pos_2.x) && (pos_1.y == pos_2.y));
}

bool ArePositionsAdjacent(position_t pos_1, position_t pos_2, int64_t line_count, int64_t line_length) {
    if (!IsPositionInBounds(pos_1, line_count, line_length) && !IsPositionInBounds(pos_2, line_count, line_length)) {
        printf("Passed positions that are out of bounds in %s(): %" PRIi64 ",%" PRIi64 "; %" PRIi64 ",%" PRIi64 "\n", __FUNCTION__, pos_1.x, pos_1.y, pos_2.x, pos_2.y);
        exit(1);
    }
    int64_t diff_x = (pos_1.x > pos_2.x) ? (pos_1.x - pos_2.x) : (pos_2.x - pos_1.x);
    int64_t diff_y = (pos_1.y > pos_2.y) ? (pos_1.y - pos_2.y) : (pos_2.y - pos_1.y);
    return (diff_x + diff_y == 1);
}

/* SIMPLE FUNCTIONS HANDLING TRACES */
bool IsValidTrace(char trace) {
    for (size_t i = 0; i < g_MAX_CHARS; i++) {
        if (g_CHARACTERS[i] == trace) {
            return true;
        }
    }
    return false;
}

int64_t CountAllInstancesOfObject(char*** board, char target, int64_t line_count, int64_t line_length) {
    int64_t object_count = 0;
    for (int64_t y = 0; y < line_count; y++) {
        for (int64_t x = 0; x < line_length; x++) {
            position_t position = {x, y};
            if (GetObjectAtPosition(board, position, line_count, line_length) == target) {
                object_count++;
            }
        }
    }
    return object_count;
}

int64_t CountSurroundingInstancesOfObject(char*** board, char target, position_t position, int64_t line_count, int64_t line_length) {
    int64_t object_count = 0;
    for (direction_t d = 0; d < MAX_DIRECTIONS; d++) {
        if (GetObjectAtPosition(board, GetNewPosition(position, d), line_count, line_length) == target) {
            object_count++;
        }
    }
    return object_count;
}

direction_t GetOppositeDirection(direction_t current) {
    switch (current)
    {
    case EAST:  return WEST;
    case NORTH: return SOUTH;
    case WEST:  return EAST;
    case SOUTH: return NORTH;
    default:    NonValidDirection(current, __FUNCTION__);
    }
}

direction_t GetOneEndOfTrace(char trace) {
    switch (trace)
    {
    case '|': return 1;
    case '-': return 0;
    case 'F': return 0;
    case '7': return 2;
    case 'L': return 1;
    case 'J': return 1;
    default:  NonValidTrace(trace, __FUNCTION__);
    }
}

direction_t GetOtherEndOfTrace(char trace, direction_t current) {
    NonValidDirection(current, __FUNCTION__);
    switch (trace)
    {
    case '|': return (4 - current);
    case '-': return (2 - current);
    case 'F': return (3 - current);
    case '7': return (5 - current);
    case 'L': return (1 - current);
    case 'J': return (3 - current);
    default:  NonValidTrace(trace, __FUNCTION__);
    }
}

// 1: available join, 0: no join, g_JOIN_ERROR: non-valid join
int64_t TraceHasReceivingJoin(char trace, direction_t direction) {
    NonValidDirection(direction, __FUNCTION__);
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
bool TraceHasSendingJoin(char trace, direction_t direction) {
    NonValidDirection(direction, __FUNCTION__);
    switch (trace)
    {
    case '|': return ((direction == 1) || (direction == 3));
    case '-': return ((direction == 0) || (direction == 2));
    case 'F': return ((direction == 0) || (direction == 3));
    case '7': return ((direction == 2) || (direction == 3));
    case 'L': return ((direction == 0) || (direction == 1));
    case 'J': return ((direction == 1) || (direction == 2));
    default:  return false;
    }
}

char GetTrace(direction_t direction_1, direction_t direction_2) {
    NonValidDirection(direction_1, __FUNCTION__);
    NonValidDirection(direction_2, __FUNCTION__);
    if (direction_1 > direction_2) {
        direction_t temp = direction_1;
        direction_1 = direction_2;
        direction_2 = temp;
    }
    if ((direction_1 == 0) && (direction_2 == 1)) return 'L';
    if ((direction_1 == 0) && (direction_2 == 2)) return '-';
    if ((direction_1 == 0) && (direction_2 == 3)) return 'F';
    if ((direction_1 == 1) && (direction_2 == 2)) return 'J';
    if ((direction_1 == 1) && (direction_2 == 3)) return '|';
    if ((direction_1 == 2) && (direction_2 == 3)) return '7';
}

/* ALL OTHER FUNCTIONS */
void NonValidTraceInPosition(char*** board, position_t position, char trace, int64_t line_count, int64_t line_length) {
    int64_t surrounding_free_spaces = CountSurroundingInstancesOfObject(board, '.', position, line_count, line_length);
    direction_t dir1 = GetOneEndOfTrace(trace);
    direction_t dir2 = GetOtherEndOfTrace(trace, dir1);
    for (direction_t d = 0; d < MAX_DIRECTIONS; d++) {
        if ((surrounding_free_spaces >= MAX_DIRECTIONS - 1) || IsValidTrace(GetObjectAtPosition(board, GetNewPosition(position, d), line_count, line_length)) && (TraceHasReceivingJoin(GetObjectAtPosition(board, GetNewPosition(position, d), line_count, line_length), d) == 1) && (d != dir1) && (d != dir2)) {
            printf("ERROR: Added trace (%c) with non-valid join in %s(), at: %" PRIi64 ",%" PRIi64 ", with surrounding tiles looking like:\n", trace, __FUNCTION__, position.x, position.y);
            VisualiseBoardSelection(board, position, TOLERANCE, line_count, line_length);
            exit(1);
        }
    }
}

void AddTraceAtPosition(char*** board, position_t position, char trace, int64_t line_count, int64_t line_length) {
    (*board)[position.y][position.x] = trace;
    NonValidTraceInPosition(board, position, trace, line_count, line_length);
}

int64_t CountActualJoins(char*** board, position_t position, int64_t line_count, int64_t line_length) {
    int64_t max_join_count = 0;
    for (size_t i = 0; i < MAX_DIRECTIONS; i++) {
        int64_t status = TraceHasReceivingJoin(GetObjectAtPosition(board, GetNewPosition(position, i), line_count, line_length), i);
        if (status == 1) {
            max_join_count++;
        }
    }
    return max_join_count;
}

int64_t CountMaxPossibleJoins(char*** board, position_t position, int64_t line_count, int64_t line_length) {
    int64_t max_join_count = 0;
    for (direction_t i = 0; i < MAX_DIRECTIONS; i++) {
        int64_t status = TraceHasReceivingJoin(GetObjectAtPosition(board, GetNewPosition(position, i), line_count, line_length), i);
        if (status != g_JOIN_ERROR) {
            max_join_count++;
        }
    }
    return max_join_count;
}

char FindFixedTrace(char*** board, position_t position, int64_t line_count, int64_t line_length) {
    int64_t first_direction = g_JOIN_ERROR;
    for (direction_t i = 0; i < MAX_DIRECTIONS; i++) {
        if (TraceHasReceivingJoin(GetObjectAtPosition(board, GetNewPosition(position, i), line_count, line_length), i) == 1) {
            if (first_direction == g_JOIN_ERROR) {
                first_direction = i;
            } else {
                return GetTrace(first_direction, i);
            }
        }
    }
    printf("ERROR: Failed to find a trace next to position %" PRIi64 ",%" PRIi64 " in %s()\n", position.x, position.y, __FUNCTION__);
    exit(1);
}

char FindValidTrace(char*** board, position_t position, int64_t line_count, int64_t line_length) {
    int64_t first_direction = g_JOIN_ERROR;
    for (direction_t i = 0; i < MAX_DIRECTIONS; i++) {
        if (TraceHasReceivingJoin(GetObjectAtPosition(board, GetNewPosition(position, i), line_count, line_length), i) >= 0) {
            if (first_direction == g_JOIN_ERROR) {
                first_direction = i;
            } else {
                return GetTrace(first_direction, i);
            }
        }
    }
    printf("ERROR: Failed to find a trace next to position %" PRIi64 ",%" PRIi64 " in %s()\n", position.x, position.y, __FUNCTION__);
    exit(1);
}

void AddDeducibleTraces(char*** board, int64_t line_count, int64_t line_length, int64_t* free_space_count) {
    for (int64_t row = 0; row < line_count; row++) {
        for (int64_t col = 0; col < line_length; col++) {
            position_t position = {col, row};
            if (GetObjectAtPosition(board, position, line_count, line_length) != '.') {
                continue;
            }

            if (CountActualJoins(board, position, line_count, line_length) == 2) {
                char fixed_trace = FindFixedTrace(board, position, line_count, line_length);
                AddTraceAtPosition(board, position, fixed_trace, line_count, line_length);
                (*free_space_count)--;
            } else if (CountMaxPossibleJoins(board, position, line_count, line_length) == 2) {
                char valid_trace = FindValidTrace(board, position, line_count, line_length);
                AddTraceAtPosition(board, position, valid_trace, line_count, line_length);
                (*free_space_count)--;
            }
        }
    }
}

void DeduceTraces(char*** board, int64_t line_count, int64_t line_length, int64_t* free_space_count) {
    int64_t previous_count = 0;
    while (previous_count != *free_space_count) {
        previous_count = *free_space_count;
        AddDeducibleTraces(board, line_count, line_length, free_space_count);
    }
}

direction_t FindOutwardDirection(char*** board, position_t position, int64_t line_count, int64_t line_length) {
    char current_trace = GetObjectAtPosition(board, position, line_count, line_length);
    direction_t first_direction = GetOneEndOfTrace(current_trace);
    if (GetObjectAtPosition(board, GetNewPosition(position, first_direction), line_count, line_length) == '.') {
        return first_direction;
    } else if (GetObjectAtPosition(board, GetNewPosition(position, GetOtherEndOfTrace(current_trace, first_direction)), line_count, line_length) == '.') {
        return GetOtherEndOfTrace(current_trace, first_direction);
    } else {
        return false;
    }
}

bool IsEndNodeOfCircuit(char*** board, position_t position, int64_t line_count, int64_t line_length) {
    char trace = GetObjectAtPosition(board, position, line_count, line_length);
    if (!IsValidTrace(trace)) {
        return false;
    }

    direction_t trace_out = GetOneEndOfTrace(trace);
    if ((GetObjectAtPosition(board, GetNewPosition(position, trace_out), line_count, line_length) == '.') || (GetObjectAtPosition(board, GetNewPosition(position, GetOtherEndOfTrace(trace, trace_out)), line_count, line_length) == '.')) {
        return true;
    } else {
        return false;
    }
}

// assumes there isn't a complete circuit, or would get infinite loop
// must check that there are remaining free spaces, before using this function
position_t FindOtherEndOfCircuit(char*** board, position_t start_position, int64_t line_count, int64_t line_length) {
    position_t position = start_position;
    direction_t dir = FindOutwardDirection(board, position, line_count, line_length);
    dir = GetOtherEndOfTrace(GetObjectAtPosition(board, position, line_count, line_length), dir);
    while ((GetObjectAtPosition(board, GetNewPosition(position, dir), line_count, line_length) != '.')) {
        position = GetNewPosition(position, dir);
        dir = GetOtherEndOfTrace(GetObjectAtPosition(board, position, line_count, line_length), GetOppositeDirection(dir));
    }
    return position;
}

// 0 = matching x axis (column), 1 = matching y axis (row), -1 = no match
int64_t FindMatchingAxis(position_t pos_1, position_t pos_2) {
    if (IsSamePosition(pos_1, pos_2)) {
        return -1;
    }
    if (pos_1.x == pos_2.x) {
        return 0;
    } else if (pos_1.y == pos_2.y) {
        return 1;
    } else {
        return -1;
    }
}

direction_t GetDirectionOfAdjacent(position_t source, position_t destination, int64_t line_count, int64_t line_length) {
    if (!ArePositionsAdjacent(source, destination, line_count, line_length)) {
        printf("ERROR: Given non-adjacent positions %" PRIi64 ",%" PRIi64 " and %" PRIi64 ",%" PRIi64 " in %s()\n", source.x, source.y, destination.x, destination.y, __FUNCTION__);
        exit(1);
    }
    for (direction_t d = 0; d < MAX_DIRECTIONS; d++) {
        if ((g_CARDINALS[d].x == (destination.x - source.x)) && (g_CARDINALS[d].y == (destination.y - source.y))) {
            return d;
        }
    }
    printf("ERROR: Did not find a valid direction for positions %" PRIi64 ",%" PRIi64 " and %" PRIi64 ",%" PRIi64 " in %s()\n", source.x, source.y, destination.x, destination.y, __FUNCTION__);
    exit(1);
}

void FindAdjacentFreeSpaces(char*** board, position_t* adjacent_1, position_t* adjacent_2, position_t end_1, position_t end_2, int64_t line_count, int64_t line_length) {
    for (direction_t d_1 = 0; d_1 < MAX_DIRECTIONS; d_1++) {
        position_t candidate_1 = GetNewPosition(end_1, d_1);
        if ((GetObjectAtPosition(board, candidate_1, line_count, line_length) != '.') || (!TraceHasSendingJoin(GetObjectAtPosition(board, end_1, line_count, line_length), d_1))) {
            continue;
        }
        for (direction_t d_2 = 0; d_2 < MAX_DIRECTIONS; d_2++) {
            position_t candidate_2 = GetNewPosition(end_2, d_2);
            if ((GetObjectAtPosition(board, candidate_2, line_count, line_length) != '.') || !ArePositionsAdjacent(candidate_1, candidate_2, line_count, line_length) || (!TraceHasSendingJoin(GetObjectAtPosition(board, end_2, line_count, line_length), d_2))) {
                continue;
            }
            int64_t matching_axis = FindMatchingAxis(candidate_1, candidate_2);
            if (matching_axis == -1) {
                printf("ERROR: Given positions %" PRIi64 ",%" PRIi64 " and %" PRIi64 ",%" PRIi64 " that aren't adjacent in %s()\n", adjacent_1->x, adjacent_1->y, adjacent_2->x, adjacent_2->y, __FUNCTION__);
                exit(1);
            }
            *adjacent_1 = candidate_1;
            *adjacent_2 = candidate_2;
        }
    }
}

char FindOtherTrace(char*** board, position_t position, direction_t avoid_direction, direction_t back_to_source, int64_t line_count, int64_t line_length) {
    NonValidDirection(avoid_direction, __FUNCTION__);
    NonValidDirection(back_to_source, __FUNCTION__);
    direction_t other_valid_direction = -1;
    for (direction_t d = 0; d < MAX_DIRECTIONS; d++) {
        if ((d != avoid_direction) && (d != back_to_source)) {
            if (TraceHasReceivingJoin(GetObjectAtPosition(board, GetNewPosition(position, d), line_count, line_length), d) != g_JOIN_ERROR) {
                other_valid_direction = d;
                break;
            }
        }
    }

    return GetTrace(back_to_source, other_valid_direction);
}

char GetPossibleTraceNextToEnd(char*** board, position_t end, position_t free_space, position_t adjacent_free_space, int64_t line_count, int64_t line_length) {
    // need to account for a join back to the end position
    if (CountMaxPossibleJoins(board, free_space, line_count, line_length) != 3) {
        return g_CHAR_ERROR;
    }

    direction_t close_loop = GetDirectionOfAdjacent(free_space, adjacent_free_space, line_count, line_length);
    direction_t back_to_end = GetDirectionOfAdjacent(free_space, end, line_count, line_length);
    if (TraceHasReceivingJoin(GetObjectAtPosition(board, end, line_count, line_length), back_to_end) != 1) {
        return g_CHAR_ERROR;
    }
    return FindOtherTrace(board, free_space, close_loop, back_to_end, line_count, line_length);
}

void CheckAndAddTracesNextToEnds(char*** board, position_t end_1, position_t end_2, int64_t line_count, int64_t line_length, int64_t* free_space_count) {
    position_t adjacent_1 = end_1;
    position_t adjacent_2 = end_2;
    FindAdjacentFreeSpaces(board, &adjacent_1, &adjacent_2, end_1, end_2, line_count, line_length);
    if (IsSamePosition(adjacent_1, end_1)) {
        return;
    }

    char candidate_trace_1 = GetPossibleTraceNextToEnd(board, end_1, adjacent_1, adjacent_2, line_count, line_length);
    if (candidate_trace_1 != g_CHAR_ERROR) {
        AddTraceAtPosition(board, adjacent_1, candidate_trace_1, line_count, line_length);
        (*free_space_count)--;
    }
}

void AddTracesAtEndOfCircuits(char*** board, int64_t line_count, int64_t line_length, int64_t* free_space_count) {
    for (int64_t y = 0; y < line_count; y++) {
        for (int64_t x = 0; x < line_length; x++) {
            position_t candidate = {x, y};
            if (IsEndNodeOfCircuit(board, candidate, line_count, line_length) && (*free_space_count > 0)) {
                position_t other_end = FindOtherEndOfCircuit(board, candidate, line_count, line_length);
                if (IsSamePosition(candidate, other_end)) {
                    continue;
                }
                CheckAndAddTracesNextToEnds(board, candidate, other_end, line_count, line_length, free_space_count);
            }
        }
    }
}

void FillBoard(char*** board, int64_t line_count, int64_t line_length, int64_t* free_space_count) {
    while (*free_space_count > 0) {
        AddTracesAtEndOfCircuits(board, line_count, line_length, free_space_count);

        DeduceTraces(board, line_count, line_length, free_space_count);
    }
}

bool IsNonValidJoin(char*** board, position_t position, direction_t dir, int64_t line_count, int64_t line_length) {
    char current_trace = GetObjectAtPosition(board, position, line_count, line_length);
    char adjacent_trace = GetObjectAtPosition(board, GetNewPosition(position, dir), line_count, line_length);
    bool current_sending_join = TraceHasSendingJoin(current_trace, dir);
    int64_t adjacent_receiving_join = TraceHasReceivingJoin(adjacent_trace, dir);
    if (current_sending_join && (adjacent_receiving_join == 1)) {
        // fine if there's a connection
        return false;
    } else if (!current_sending_join && (adjacent_receiving_join != 1)) {
        // fine if there's no connection either way
        return false;
    } else {
        // otherwise, we have problems
        return true;
    }
}

void CheckForNonValidJoins(char*** board, int64_t line_count, int64_t line_length) {
    for (int64_t y = 0; y < line_count; y++) {
        for (int64_t x = 0; x < line_length; x++) {
            for (direction_t d = 0; d < MAX_DIRECTIONS; d++) {
                if (IsNonValidJoin(board, (position_t){x, y}, d, line_count, line_length)) {
                    printf("ERROR: Found a non-valid join at position %" PRIi64 ",%" PRIi64 " in %s(), which looks like\n", x, y, __FUNCTION__);
                    VisualiseBoardSelection(board, (position_t){x, y}, TOLERANCE, line_count, line_length);
                    exit(1);
                }
            }
        }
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
    case '.':
        printf("ERROR: Got unexpected free space in %s()\n", __FUNCTION__);
        exit(1);
    default:  return 0;
    }
}

int64_t TimeToPrintBoard(char** board, int64_t line_count, int64_t line_length) {
    int64_t time = 0;
    for (size_t row = 0; row < line_count; row++) {
        for (size_t col = 0; col < line_length; col++) {
            position_t position = {col, row};
            time += TimeToPrintTrace(GetObjectAtPosition(&board, position, line_count, line_length)) * (1 + row * g_ROW_POSITION_FACTOR + col * g_COL_POSITION_FACTOR);
        }
    }
    return time;
}

void VisualiseBoard(char*** board, int64_t line_count) {
    for (int64_t i = 0; i < line_count; i++) {
        printf("%s\n", (*board)[i]);
    }
}

void VisualiseBoardSelection(char*** board, position_t position, int64_t max_tolerance, int64_t line_count, int64_t line_length) {
    if (max_tolerance >= line_count) {
        VisualiseBoard(board, line_count);
        return;
    }
    int64_t min_x = (position.x - max_tolerance >= 0) ? (position.x - max_tolerance) : 0;
    int64_t max_x = (position.x + max_tolerance < line_length) ? (position.x + max_tolerance) : line_length - 1;
    int64_t min_y = (position.y - max_tolerance >= 0) ? (position.y - max_tolerance) : 0;
    int64_t max_y = (position.y + max_tolerance < line_count) ? (position.y + max_tolerance) : line_count - 1;
    for (int64_t y = min_y; y <= max_y; y++) {
        for (int64_t x = min_x; x <= max_x; x++) {
            printf("%c", (*board)[y][x]);
        }
        printf("\n");
    }
}
