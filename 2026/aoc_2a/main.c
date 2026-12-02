#include <stdio.h>
#include <time.h>
#include <inttypes.h>

/*
FOR each instruction:
    ADD robot move distance to counter
RETURN total sum of move distance
*/

const size_t COUNT_REPEATING_LETTERS = 6;

uint64_t GetLetterOrder(int32_t c);
uint64_t GetDistanceMoved(int64_t previous, int64_t current);

int main(int argc, char* argv[])
{
    struct timeval start, end;
    mingw_gettimeofday(&start, NULL);

    // read puzzle input
    FILE* file;
    file = fopen("input.txt", "r");
    if (!file) {
        printf("Error opening file\n");
        return -1;
    }

    int64_t c;
    int64_t current_position = GetLetterOrder('r');
    int64_t previous_position;
    uint64_t distance = 0;
    while ((c = fgetc(file)) != '\n') {
        if (current_position == 10) {
            return -1;
        }
        previous_position = current_position;
        current_position = GetLetterOrder(c);
        distance += GetDistanceMoved(previous_position, current_position);
        c++;
    }
    fclose(file);

    printf("Robot moved a total distance of %" PRIu64 "\n", distance);

    mingw_gettimeofday(&end, NULL);
    uint64_t elapsed = ((end.tv_sec - start.tv_sec) * 1000000) + (end.tv_usec - start.tv_usec);
    printf("%" PRIu64 " microsec\n", elapsed);
}

uint64_t GetLetterOrder(int32_t c) {
    switch (c)
    {
        case 'r': return 0;
        case 'o': return 1;
        case 'y': return 2;
        case 'g': return 3;
        case 'b': return 4;
        case 'v': return 5;
        default: {
            printf("Got non-valid character: %d\n", c);
            return 10;
        }
    }
}

uint64_t GetDistanceMoved(int64_t previous, int64_t current) {
    if (previous == current) {
        return COUNT_REPEATING_LETTERS;
    }
    
    int64_t distance;
    distance = (current + ((current < previous) ? 6 : 0) - previous);
    distance %= COUNT_REPEATING_LETTERS;

    return distance;
}
