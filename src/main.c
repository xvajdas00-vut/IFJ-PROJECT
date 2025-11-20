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
    if (argc == 1)
    {
        Scanner* scanner = malloc(sizeof(Scanner));
        FILE* source = stdin;
        SymTableStack* symStack = symTableStackCreate(INITIAL_CAPACITY_STACK);

        if (!source)
        {
            free(scanner);
            errorExit(INTERNAL_ERROR, "Couldnt open source file", 0, NULL);
        }

        initScanner(scanner, source);
        Parser* parser = parserInit(scanner, symStack);

        readPrologue(scanner);
        if (!scanner->prologueRead)
        {
            free(scanner);
            free(parser);
            fclose(source);
            errorExit(SYNTAX_ERROR,
                      "Invalid syntax, expected 'import \"ifj25\" for Ifj' at first line. ", 0,
                      NULL);
        }
        parseProgram(parser);

        generate(parser->root);

        astDispose(parser->root);

        freeSymTableStack(symStack);
        free(parser);
        free(scanner);
        fclose(source);
    }

    else if (argc == 3)
    {
        int prefix[128] = {0};  // in main or root call
        Scanner* scanner = malloc(sizeof(Scanner));
        FILE* source = fopen(argv[argc - 1], "r");
        SymTableStack* symStack = symTableStackCreate(INITIAL_CAPACITY_STACK);

        if (!source) errorExit(INTERNAL_ERROR, "Couldnt open source file", 0, NULL);

        initScanner(scanner, source);
        Parser* parser = parserInit(scanner, symStack);

        if (strcmp(argv[argc - 2], "--test-scanner") == 0)
        {
            Token* token = malloc(sizeof(Token));
            if (!token)
                errorExit(INTERNAL_ERROR, "Internal error, unable to allocate space for token", 0,
                          NULL);
            while (token->type != EOF_TOKEN)
            {
                if (getNextToken(scanner, token) == 1)
                    errorExit(LEXICAL_ERROR, "Chyba lol", 0, NULL);
                printToken(token);
                freeToken(token);
            }
            free(token);
        }
        else if (strcmp(argv[argc - 2], "--test-parser") == 0)
        {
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

        free(parser);
        free(scanner);
        fclose(source);
    }

    else
    {
        errorExit(INTERNAL_ERROR, "Invalid number of arguments", 0, NULL);
    }

    return 0;
}
