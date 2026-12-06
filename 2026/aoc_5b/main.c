#include <stdio.h>
#include <time.h>
#include <inttypes.h>
#include <string.h>
#include <stdbool.h>
#include "../../shared/c_utils.h"

/*
re-use and adapt the solution to part 1
extend the range of values that can be reached and drop max number of operations
and prevent figures more than 4 digits from being returned

I'm getting a segmentation fault, I believe from using up the stack by a
recursive function
easiest option may be to change the recursive function to an iterative one

the actual reason is that the purpose of the function has changed
in part 1, it was used to check to a set depth if a number could be reached
now, it's not used to check for individual numbers, so the recursion overloads
need to change the logic to check what happens when operating on each number

the issue is we can't test each and every number since it assumes all numbers
can be reached
need to iteratively look at numbers and try operations on ones that can be
reached and keep going until no more numbers are added

COLLECT available operations
FOR each number less than 5 digits long:
    IF can be generated from <=3 button presses:
        ADD to total
RETURN total
*/

const uint64_t g_MAX_NUMBER = 9999;

typedef enum {
    APPEND,
    MULTIPLY,
    DIVIDE,
    CHANGE,
    OCTAL,
    SHORTEN,
    ERROR
} all_operations_t;

typedef enum {
    UNCHECKED,
    REACHABLE,
    TESTED,
    MAX_CHECK
} check_t;

typedef struct {
    all_operations_t operation;
    uint64_t value1;
    uint64_t value2;
} operation;

size_t CountOperations(char* buffer);
void CollectOperations(operation* operations, char* buffer, size_t count);
uint64_t PerformOperation(operation instruction, uint64_t start_value);
uint64_t FindSumOfValidNumbersInRange(operation* operations, size_t count, uint64_t max_number);

int main(int argc, char* argv[])
{
    struct timeval start, end;
    mingw_gettimeofday(&start, NULL);

    // read puzzle input
    FILE* file;
    // file = fopen("../aoc_5a/test_input.txt", "r");
    file = fopen("../aoc_5a/input.txt", "r");
    if (!file) {
        printf("Error opening file\n");
        return -1;
    }

    const uint16_t buffer_length = 100;
    char buffer[buffer_length];
    while (fgets(buffer, buffer_length, file)) {
        buffer[strcspn(buffer, "\n")] = 0;
    }
    fclose(file);

    size_t count_of_operations = CountOperations(buffer);
    operation* operations = calloc(count_of_operations, sizeof(operation));
    CollectOperations(operations, buffer, count_of_operations);

    uint64_t max_number = g_MAX_NUMBER;
    uint64_t sum = FindSumOfValidNumbersInRange(operations, count_of_operations, max_number);
    printf("sum of reachable numbers: %" PRIu64 "\n", sum);

    mingw_gettimeofday(&end, NULL);
    uint64_t elapsed = ((end.tv_sec - start.tv_sec) * 1000000) + (end.tv_usec - start.tv_usec);
    printf("%" PRIu64 " microsec\n", elapsed);
}

size_t CountOperations(char* buffer) {
    size_t count = 0;
    while (*buffer) {
        if (*buffer == ']') {
            count++;
        }
        buffer++;
    }
    return count;
}

// making function a bit less flexible than it could be
// based on looking at the inputs
void GetOperationInfo(operation* operations, char* operation_name, size_t index) {
    if (strlen(operation_name) == 1) {
        operations[index].operation = APPEND;
        operations[index].value1 = operation_name[0] - '0';
    } else if (operation_name[0] == '*') {
        operations[index].operation = MULTIPLY;
        operations[index].value1 = operation_name[1] - '0';
    } else if (operation_name[0] == '/') {
        operations[index].operation = DIVIDE;
        operations[index].value1 = operation_name[1] - '0';
    } else if (operation_name[1] == '-') {
        operations[index].operation = CHANGE;
        operations[index].value1 = operation_name[0] - '0';
        operations[index].value2 = operation_name[3] - '0';
    } else if (strcmp(operation_name, "oct")) {
        operations[index].operation = OCTAL;
    } else if (strcmp(operation_name, "bksp")) {
        operations[index].operation = SHORTEN;
    } else {
        printf("Got a non-valid operation\n");
        operations[index].operation = ERROR;
    }
}

void CollectOperations(operation* operations, char* buffer, size_t count) {
    size_t index = 0;
    bool operation_started = false;
    char* operation_name = calloc(10, sizeof(char));
    size_t name_length = 0;
    while (*buffer) {
        if (!operation_started && *buffer == '[') {
            operation_started = true;
        } else if (operation_started && *buffer == ']') {
            operation_name[name_length] = '\0';
            GetOperationInfo(operations, operation_name, index);
            index++;
            operation_started = false;
            name_length = 0;
        } else if (operation_started) {
            operation_name[name_length++] = *buffer;
        }
        buffer++;
    }
}

uint64_t GetMaxPower(uint64_t start_value, uint64_t base) {
    uint64_t power = 1;
    while (start_value >= base) {
        power *= base;
        start_value /= base;
    }
    return power;
}

uint64_t Change(uint64_t value, uint64_t value1, uint64_t value2) {
    if ((value == 0) && (value1 == 0)) {
        return value2;
    }
    uint64_t base10_power = GetMaxPower(value, 10);
    uint64_t new_value = 0;
    while (base10_power >= 1) {
        uint64_t quotient = value / base10_power;
        value -= quotient * base10_power;
        quotient = (quotient == value1) ? value2 : quotient;

        new_value += quotient * base10_power;
        base10_power /= 10;
    }
    return new_value;
}

uint64_t ConvertToOctal(uint64_t start_value) {
    uint64_t octal_value = 0;
    uint64_t octal_base = 8;
    uint64_t start_octal_power = GetMaxPower(start_value, octal_base);
    while (start_octal_power >= 1) {
        octal_value = 10 * octal_value + (start_value / start_octal_power);
        start_value -= (start_value / start_octal_power) * start_octal_power;
        start_octal_power /= octal_base;
    }
    return octal_value;
}

uint64_t PerformOperation(operation instruction,uint64_t start_value) {
    uint64_t value = start_value;
    if (instruction.operation == APPEND) {
        value *= 10;
        value += instruction.value1;
    } else if (instruction.operation == MULTIPLY) {
        value *= instruction.value1;
    } else if (instruction.operation == DIVIDE) {
        value /= instruction.value1;
    } else if (instruction.operation == CHANGE) {
        value = Change(start_value, instruction.value1, instruction.value2);
    } else if (instruction.operation == OCTAL) {
        value = ConvertToOctal(start_value);
    } else if (instruction.operation == SHORTEN) {
        value /= 10;
    }
    return value;
}

void PerformEachOperation(operation* operations, size_t operation_count, uint64_t* checklist, uint64_t list_count, uint64_t* sum) {
    for (size_t c = 0; c < list_count; c++) {
        if (checklist[c] != REACHABLE) {
            continue;
        }

        for (size_t i = 0; i < operation_count; i++) {
            uint64_t new_value = PerformOperation(operations[i], c);
            if ((new_value <= g_MAX_NUMBER) && (checklist[new_value] == UNCHECKED)) {
                checklist[new_value] = REACHABLE;
                (*sum) += new_value;
            }
        }
        checklist[c] = TESTED;
    }
}

uint64_t FindSumOfValidNumbersInRange(operation* operations, size_t operation_count, uint64_t max_number) {
    uint64_t* number_checklist = calloc(max_number + 1, sizeof(uint64_t));
    uint64_t sum = 0;
    // 0 is reached by default (null case)
    number_checklist[0] = REACHABLE;
    sum += 0;
    uint64_t previous_sum = sum + 1;

    while (sum != previous_sum) {
        previous_sum = sum;
        PerformEachOperation(operations, operation_count, number_checklist, max_number + 1, &sum);
    }

    return sum;
}
