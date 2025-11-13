/**
 * @file codegen.c
 * @author Samuel Vajda (xvajdas00)
 * @brief IFJcode25 code generator implementation.
 */

#include "codegen.h"
#include <stdio.h>

/**
 * @brief Initializes the code generator.
 * @param codegen Pointer to CodeGenerator structure.
 * @param out Output stream for generated code.
 */
void genInit(CodeGenerator* codegen, FILE* out)
{
    codegen->output = out;
    codegen->labelCounter = 0;
    codegen->tempVarCounter = 0;
    codegen->frameDepth = 0;
    codegen->inFunction = false;
    codegen->currentFunction = NULL;
    codegen->headerPrinted = false;
}

/**
 * @brief Prints the .IFJcode25 header if not printed yet.
 * @param codegen Pointer to CodeGenerator structure.
 */
void genPrintHeader(CodeGenerator* codegen)
{
    if (!codegen->headerPrinted)
    {
        fprintf(codegen->output, ".IFJcode25\n");
        codegen->headerPrinted = true;
    }
}

/**
 * @brief Writes the prologue of a function.
 *
 * Outputs:
 * - LABEL func_<name>
 * - CREATEFRAME
 * - PUSHFRAME
 *
 * @param codegen Pointer to CodeGenerator structure.
 * @param name Name of the generated function.
 */
void genFuncStart(CodeGenerator* codegen, const char* name)
{
    codegen->inFunction = true;
    codegen->currentFunction = (char*)name;
    codegen->frameDepth = 1;

    fprintf(codegen->output, "LABEL func_%s\n", name);
    fprintf(codegen->output, "CREATEFRAME\n");
    fprintf(codegen->output, "PUSHFRAME\n");
}

/**
 * @brief Writes the epilogue of a function.
 *
 * Outputs:
 * - POPFRAME
 * - RETURN
 *
 * @param codegen Pointer to CodeGenerator structure.
 */
void genFuncEnd(CodeGenerator* codegen)
{
    if (!codegen->inFunction)
        return;

    fprintf(codegen->output, "POPFRAME\n");
    fprintf(codegen->output, "RETURN\n");

    codegen->inFunction = false;
    codegen->currentFunction = NULL;
    codegen->frameDepth = 0;
}