#include <stdio.h>
#include <time.h>
#include <inttypes.h>
#include <string.h>
#include <math.h>
#include <stdbool.h>
#include "../../shared/c_utils.h"

/*
re-use the solution to part 1
I'm pretty sure this will be too much memory to handle
but try the same approach to start with

I'm not sure if a char array can even be initialised that's that big
time to figure out if there's some pattern that I can use
I don't think a direct pattern as such, but I'm thinking I can use the fact
that each step has a particular size, so I can figure out which letters the
password is taken from and what letters those were reversed from
if I repeat this back to the beginning, does this give any clue about how
to identify the password without having to perform the repeating pattern?
(or possibly only require repeating the pattern for a limited number of letters?)

can get to the size faster by using that the sum of the first n numbers is
(n + 1) / 2 * 100, e.g. the sum of the first 100 numbers is 5,050
can't use this directly, but would make getting to the right size faster
can use the quadratic formula to get close enough (with float precision)
since (n + 1) / 2 * n = c, where n = number of steps, c = password position
so, n**2 + n - 2c = 0 and can use (-b + sqrt(b**2 + 4ac)) / 2a

think I see a way to jump backwards to reach a point that the naive algorithm
can work for. The indexing is a headache, so might need to adjust that

I think I've got most of the way there. Just need to account for some last bits
- when jumping back, need to account for password starting not at start/end,
  i.e. need to have some shift so I take the password from the right point
- the logic of the sum of the first n numbers makes sense, but I need to account
  for how the position is this sum + the index, e.g. 4 numbers from index 4

got the general approach fine. Struggled with off by one issues at the very
end. This is figuring out how my approach flips forward and backwards
my logic is correct. I'm just not sure I could explain why I put the minus 1s

IDENTIFY positions of password letters
GO backwards to find letters that were reversed and those that contributed
RETURN password
*/

const size_t g_MAX_TEXT_LENGTH = 40;
const size_t g_START_ADD = 100000000000000;

void GetInput(char* buffer, char** seed, size_t* seed_length, size_t* password_start, size_t* password_length);
size_t GetStepsToReachPasswordPosition(size_t position);
void GetEarlierPositionToTakePassword(size_t* earlier_start_position, bool* is_reversed, size_t initial_position, size_t password_length);
void ExtendString(char** extended_string, char* seed, size_t seed_length, size_t target_position, size_t password_length);
void PrintPassword(char* extended_string, size_t password_start, size_t password_length, bool is_reversed);

size_t SumOfFirstNNumbers(size_t n);

int main(int argc, char* argv[])
{
    struct timeval start, end;
    mingw_gettimeofday(&start, NULL);

    // read puzzle input
    FILE* file;
    // file = fopen("../aoc_8a/test_input.txt", "r");
    file = fopen("../aoc_8a/input.txt", "r");
    if (!file) {
        printf("Error opening file\n");
        return -1;
    }

    char* seed = malloc(g_MAX_TEXT_LENGTH);
    size_t seed_length = 0;
    size_t password_start = 0;
    size_t password_length = 0;

    const uint16_t buffer_length = g_MAX_TEXT_LENGTH;
    char buffer[buffer_length];
    while (fgets(buffer, buffer_length, file)) {
        buffer[strcspn(buffer, "\n")] = 0;
        GetInput(buffer, &seed, &seed_length, &password_start, &password_length);
    }
    fclose(file);
    password_start += g_START_ADD;

    size_t earlier_start_position = 0;
    bool is_reversed = false;
    GetEarlierPositionToTakePassword(&earlier_start_position, &is_reversed, password_start, password_length);

    char* extended_string = malloc(earlier_start_position * 3 / 2);
    ExtendString(&extended_string, seed, seed_length, earlier_start_position, password_length);

    PrintPassword(extended_string, earlier_start_position, password_length, is_reversed);

    free(seed);
    free(extended_string);

    mingw_gettimeofday(&end, NULL);
    uint64_t elapsed = ((end.tv_sec - start.tv_sec) * 1000000) + (end.tv_usec - start.tv_usec);
    printf("%" PRIu64 " microsec\n", elapsed);

    return 0;
}

void GetInput(char* buffer, char** seed, size_t* seed_length, size_t* password_start, size_t* password_length) {
    char* token = strtok(buffer, ": ");
    if (strcmp(token, "Seed") == 0) {
        token = strtok(NULL, ": ");
        strcpy(*seed, token);
        *seed_length = strlen(token);
        return;
    }

    token = strtok(NULL, ": ");
    if (strcmp(token, "start") == 0) {
        token = strtok(NULL, ": ");
        *password_start = GetNumber(token, 10) - 1; // account for zero-indexing
        return;
    } else {
        token = strtok(NULL, ": ");
        *password_length = GetNumber(token, 10);
    }
}

size_t QuadraticFormula(int64_t a, int64_t b, int64_t c) {
    double solution_1 = (double)(-b + sqrt(b * b - 4 * a * c)) / (2 * a);
    double solution_2 = (double)(-b - sqrt(b * b - 4 * a * c)) / (2 * a);
    return (solution_1 > 0) ? ceil(solution_1) : ceil(solution_2);
}

size_t SumOfFirstNNumbers(size_t n) {
    return (1 + n) * n / 2;
}

size_t GetStepsToReachPasswordPosition(size_t position) {
    size_t solution = QuadraticFormula(1, 1, -2 * (position + 1));
    return solution;
}

bool IsPasswordWithinNextSegment(size_t position, size_t password_length, bool is_reversed, size_t previous_bound) {
    size_t next_segment = GetStepsToReachPasswordPosition(position);
    size_t next_lower_bound = next_segment - 1;
    size_t next_upper_bound = next_lower_bound * 2;

    size_t shift = 0;
    size_t new_position = 0;
    if (is_reversed) {
        shift = (previous_bound - 1) - position;
        new_position = next_lower_bound + shift;
    } else {
        shift = position - (previous_bound - 1);
        new_position = next_upper_bound - shift;
    }

    size_t comparison_lower_bound = SumOfFirstNNumbers(GetStepsToReachPasswordPosition(new_position) - 1) + 1;
    size_t comparison_upper_bound = SumOfFirstNNumbers(GetStepsToReachPasswordPosition(new_position));
    if (is_reversed) {
        return comparison_lower_bound + password_length <= new_position;
    } else {
        return new_position + password_length <= comparison_upper_bound;
    }
}

void GetEarlierPositionToTakePassword(size_t* earlier_start_position, bool* is_reversed, size_t initial_position, size_t password_length) {
    *earlier_start_position = initial_position;
    size_t previous_segment_bound = SumOfFirstNNumbers(GetStepsToReachPasswordPosition(*earlier_start_position) - 1);
    while (IsPasswordWithinNextSegment(*earlier_start_position, password_length, *is_reversed, previous_segment_bound)) {
        size_t next_segment = GetStepsToReachPasswordPosition(*earlier_start_position);
        size_t next_lower_bound = next_segment - 1;
        size_t next_upper_bound = next_lower_bound * 2;

        if (*is_reversed) {
            size_t shift = (previous_segment_bound - 1) - *earlier_start_position;
            *earlier_start_position = next_lower_bound + shift;
            previous_segment_bound = SumOfFirstNNumbers(GetStepsToReachPasswordPosition(*earlier_start_position) - 1) + 1;
        } else {
            size_t shift = *earlier_start_position - (previous_segment_bound - 1);
            *earlier_start_position = next_upper_bound - shift;
            previous_segment_bound = SumOfFirstNNumbers(GetStepsToReachPasswordPosition(*earlier_start_position));
        }
        *is_reversed = !(*is_reversed);
    }
}

void AddSeed(char** extended_string, size_t* index, char* seed, size_t seed_length) {
    for (size_t i = 0; i < seed_length; i++) {
        (*extended_string)[(*index)++] = seed[i];
    }
}

void ExtendString(char** extended_string, char* seed, size_t seed_length, size_t target_position, size_t password_length) {
    size_t index = 0;
    size_t iteration = 0; // use zero-indexing
    AddSeed(extended_string, &index, seed, seed_length);
    while (index <= target_position + password_length) {
        for (size_t i = iteration * 2; i >= iteration; i--) {
            (*extended_string)[index++] = (*extended_string)[i];
            if (i == 0) {
                break;
            }
        }
        iteration++;
    }
}

void PrintPassword(char* extended_string, size_t target_position, size_t password_length, bool is_reversed) {
    if (is_reversed) {
        char* reversed_text = malloc(password_length);
        size_t index = 0;
        for (size_t i = (target_position - 1) + password_length - 1; i >= (target_position - 1); i--) {
            reversed_text[index++] = extended_string[i];
        }
        reversed_text[index++] = '\0';
        printf("The password is: %s\n", reversed_text);
        free(reversed_text);
    } else {
        printf("The password is: %.*s\n", password_length, extended_string + target_position - 1);
    }
}
