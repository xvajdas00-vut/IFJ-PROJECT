/**
 * @file error.c
 * @author Filip Knapo (xknapof00)
 * @brief Error Handling, exiting program and printing error messages
 * @version 0.1
 * @date 2025-11-01
 *
 * @copyright Copyright (c) 2025
 *
 */
#include "error.h"

void errorExit(ErrorCode code, const char *msg, long line)
{
    if (msg)
    {
        fprintf(stderr, "Line %d \tERROR[%d]: %s\n", line, code, msg);
    }
    exit(code);
}