#include <stdio.h>
#include <time.h>
#include <inttypes.h>
#include <string.h>
#include <stdbool.h>
#include "../../shared/c_utils.h"

/*
COLLECT available operations
FOR each number:
    IF can be generated from <=3 button presses:
        ADD to total
RETURN total

need to consider if easier to handle as int, char array, or int array
can find maximum number to determine the range to look over
then check each number to see if it's possible to reach the number

a better way than checking each number individually is tracking which
numbers have been reached in the course of checking other numbers
can do this with a char array for each number and a counter for how many
numbers haven't been checked
'0' for unchecked, '1' for reachable, '2' for unreachable
*/

const int64_t MAX_OPERATIONS = 3;

typedef enum {
    APPEND,
    MULTIPLY,
    DIVIDE,
    CHANGE,
    OCTAL,
    SHORTEN,
    ERROR
} all_operations;

typedef enum {
    UNCHECKED,
    REACHABLE,
    UNREACHABLE,
    MAX_CHECK
} check;

typedef struct {
    all_operations operation;
    uint64_t value1;
    uint64_t value2;
} operation;

size_t CountOperations(char* buffer);
void CollectOperations(operation* operations, char* buffer, size_t count);
uint64_t PerformOperation(operation instruction, uint64_t start_value);
void FindMaximumNumber(operation* operations, size_t operation_count, uint64_t* overall_max, uint64_t value, size_t iteration);
uint64_t FindSumOfValidNumbersInRange(operation* operations, size_t count, uint64_t max_number, uint64_t start_value);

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

    const uint16_t buffer_length = 256;
    char buffer[buffer_length];
    while (fgets(buffer, buffer_length, file)) {
        buffer[strcspn(buffer, "\n")] = 0;
    }
    fclose(file);

    size_t count_of_operations = CountOperations(buffer);
    operation* operations = calloc(count_of_operations, sizeof(operation));
    CollectOperations(operations, buffer, count_of_operations);

    uint64_t start_value = 0;
    uint64_t max_number = 0;
    FindMaximumNumber(operations, count_of_operations, &max_number, start_value, 0);

    uint64_t sum = FindSumOfValidNumbersInRange(operations, count_of_operations, max_number, start_value);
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
    while (value > 0) {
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

void FindMaximumNumber(operation* operations, size_t operation_count, uint64_t* overall_max, uint64_t value, size_t iteration) {
    if (iteration < MAX_OPERATIONS) {
        for (size_t i = 0; i < operation_count; i++) {
            uint64_t new_value = PerformOperation(operations[i], value);
            if (new_value > *overall_max) {
                *overall_max = new_value;
            }
            FindMaximumNumber(operations, operation_count, overall_max, new_value, iteration + 1);
        }
    }
}

void FindTargetNumber(operation* operations, size_t operation_count, uint64_t value, size_t iteration, int64_t* checklist, uint64_t* sum) {
    if (iteration < MAX_OPERATIONS) {
        for (size_t i = 0; i < operation_count; i++) {
            uint64_t new_value = PerformOperation(operations[i], value);
            if (checklist[new_value] == UNCHECKED) {
                checklist[new_value] = REACHABLE;
                *sum += new_value;
            }

            FindTargetNumber(operations, operation_count, new_value, iteration + 1, checklist, sum);
        }
    }
}

uint64_t FindSumOfValidNumbersInRange(operation* operations, size_t operation_count, uint64_t max_number, uint64_t start_value) {
    int64_t* number_checklist = calloc(max_number + 1, sizeof(int64_t));
    uint64_t sum = 0;
    // 0 is reached by default (null case)
    number_checklist[0] = REACHABLE;
    sum += 0;
    // check that max number isn't 0
    if (max_number != 0) {
        sum += max_number;
        number_checklist[max_number] = REACHABLE;
        max_number--;
    }
    for (uint64_t i = 1; i <= max_number; i++) {
        if (number_checklist[i] == UNCHECKED) {
            size_t iteration = 0;
            FindTargetNumber(operations, operation_count, start_value, iteration, number_checklist, &sum);
            if (number_checklist[i] == UNCHECKED) {
                number_checklist[i] = UNREACHABLE;
            }
        }
    }
    return sum;
}
