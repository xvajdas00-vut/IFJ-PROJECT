/**
 * @file error.h
 * @author Filip Knapo (xknapof00)
 * @brief Error Handling, exiting program and printing error messages
 * @version 0.1
 * @date 2025-11-01
 *
 * @copyright Copyright (c) 2025
 *
 */
#ifndef ERROR_H
#define ERROR_H

#include <stdio.h>
#include <stdlib.h>

typedef enum
{
    LEXICAL_ERROR = 1,
    SYNTAX_ERROR = 2,
    SEM_UNDEF = 3,
    SEM_REDEF = 4,
    SEM_ARG = 5,
    SEM_TYPE = 6,
    SEM_OTHER = 10,
    INTERNAL_ERROR = 99,
    RUN_TYPE_ARG = 25,
    RUN_TYPE_COMPAT = 26
} ErrorCode;

/**
 * @brief Error Handling function writes message to stout and end programm with ErrorCode
 *
 * @param code
 * @param msg
 */

void errorExit(ErrorCode code, const char *msg);

#endif
