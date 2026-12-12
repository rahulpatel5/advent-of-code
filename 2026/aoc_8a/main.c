#include <stdio.h>
#include <time.h>
#include <inttypes.h>
#include <string.h>
#include <stdbool.h>
#include "../../shared/c_utils.h"

/*
PERFORM algorithm until seed is long enough
RETURN password

would the program be faster to convert the letters to numbers?
I think the answer is ambiguous, so not worth setting it up in that way to start

can try the naive solution first. But wonder if there's a way to derive what
letter a given position would have?
or maybe it's possible to find what indices a letter will have?
I'm not seeing anything obvious yet. Think I'll go with the naive approach first
*/

const size_t g_MAX_TEXT_LENGTH = 40;

void GetInput(char* buffer, char** seed, size_t* seed_length, size_t* password_start, size_t* password_length);
void ExtendString(char** extended_string, char* seed, size_t seed_length, size_t password_start, size_t password_length);
void PrintPassword(char* extended_string, size_t password_start, size_t password_length);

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

    char* extended_string = malloc(password_start * 3 / 2); // ensure enough memory
    ExtendString(&extended_string, seed, seed_length, password_start, password_length);
    PrintPassword(extended_string, password_start, password_length);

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

void AddSeed(char** extended_string, size_t* index, char* seed, size_t seed_length) {
    for (size_t i = 0; i < seed_length; i++) {
        (*extended_string)[(*index)++] = seed[i];
    }
}

void ExtendString(char** extended_string, char* seed, size_t seed_length, size_t password_start, size_t password_length) {
    size_t index = 0;
    size_t iteration = 0; // use zero-indexing
    AddSeed(extended_string, &index, seed, seed_length);
    while (index <= password_start + password_length) {
        for (size_t i = iteration * 2; i >= iteration; i--) {
            (*extended_string)[index++] = (*extended_string)[i];
            if (i == 0) {
                break;
            }
        }
        iteration++;
    }
}

void PrintPassword(char* extended_string, size_t password_start, size_t password_length) {
    printf("The password is: %.*s\n", password_length, extended_string + password_start);
}
