/**
 * @file codegen.h
 * @author Samuel Vajda (xvajdas00)
 * @brief Code generator for IFJcode25 language
 */

#ifndef CODEGEN_H
#define CODEGEN_H

#include <stdio.h>
#include <stdbool.h>
#include "parser.h"

/**
 * @brief Code generator state structure
 */
typedef struct
{
    FILE* output;              // Output stream (stdout)
    int labelCounter;          // Counter for unique label generation
    int tempVarCounter;        // Counter for temporary variables
    int frameDepth;            // Current frame nesting depth
    bool inFunction;           // Flag if currently inside function body
    char* currentFunction;     // Name of current function being generated
    bool headerPrinted;        // Flag if ".IFJcode25" was already printed
} CodeGenerator;

void genInit(CodeGenerator* codegen, FILE* out);
void genPrintHeader(CodeGenerator* codegen);
void genFuncStart(CodeGenerator* codegen, const char* name);
void genFuncEnd(CodeGenerator* codegen);

#endif  // CODEGEN_H