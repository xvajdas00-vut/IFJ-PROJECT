/**
 * @file main.c
 * @author Filip Knapo (xknapof00)
 * @brief This is main file of compiler.
 * @version 0.1
 * @date 2025-11-05
 *
 * @copyright Copyright (c) 2025
 *
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "codegen.h"
#include "error.h"
#include "parser.h"
#include "scanner.h"
#include "utils.h"  // delete before final check leave now for testing etc

int main(int argc, char const* argv[])
{
    if (argc == 2)
    {
        Scanner* scanner = NULL;
        FILE* source = fopen(argv[argc - 1], "r");

        if (!source)
        {
            fprintf(stderr, "Error: Cannot open source file '%s'\n", argv[argc - 1]);
            exit(EXIT_FAILURE);
        }
        initScanner(scanner, source);
        readPrologue(scanner);
    }
    else if (argc == 3)
    {
        int prefix[100] = {0};  // max tree depth 100
        Scanner* scanner = malloc(sizeof(Scanner));
        FILE* source = fopen(argv[argc - 1], "r");

        if (!source) errorExit(INTERNAL_ERROR, "Couldnt open source file", 0, NULL);

        initScanner(scanner, source);
        // readPrologue(scanner);
        Parser* parser = parserInit(scanner);

        if (strcmp(argv[argc - 2], "--test-scanner") == 0)
        {
            Token* token = malloc(sizeof(Token));
            if (!token)
                errorExit(INTERNAL_ERROR, "Internal error, unable to allocate space for token", 0,
                          NULL);
            while (token->type != EOF_TOKEN)
            {
                getNextToken(scanner, token);
                printToken(token);
            }
        }
        else if (strcmp(argv[argc - 2], "--test-parser") == 0)
        {
            Token* token = malloc(sizeof(Token));
            if (!token)
                errorExit(INTERNAL_ERROR, "Internal error, unable to allocate space for token", 0,
                          NULL);

            readPrologue(scanner);
            if (!scanner->prologueRead)
                errorExit(SYNTAX_ERROR,
                          "Invalid syntax, expected 'import \"ifj25\" from Ifj' at first line. ", 0,
                          NULL);
            parseProgram(parser);
            printASTTree(parser->root, 0, 1, prefix);
            astDispose(parser->root);
        }
        else if (strcmp(argv[argc - 2], "--test-codegen") == 0)
        {
            Token* token = malloc(sizeof(Token));
            if (!token)
                errorExit(INTERNAL_ERROR, "Internal error, unable to allocate space for token", 0,
                          NULL);

            readPrologue(scanner);
            if (!scanner->prologueRead)
                errorExit(SYNTAX_ERROR,
                          "Invalid syntax, expected 'import \"ifj25\" from Ifj' at first line. ", 0,
                          NULL);
            parseProgram(parser);
            printASTTree(parser->root, 0, 1, prefix);

            generate(parser->root);

            astDispose(parser->root);
        }
    }

    else
    {
        errorExit(INTERNAL_ERROR, "Invalid number of arguments", 0, NULL);
    }

    return 0;
}
