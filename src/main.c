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

#include "error.h"
#include "parser.h"
#include "scanner.h"

/* ----------------------------------------------------- */
/* This part is only for testing (printing)              */
/* ----------------------------------------------------- */

/* Optional: human-readable names for AST nodes and tokens */
const char* astNodeTypeName(AstNodeType type)
{
    switch (type)
    {
        case AST_CLASS_DEC:
            return "CLASS_DEC";
        case AST_VAR_DEC:
            return "VAR_DEC";
        case AST_VAR_ASSIGN:
            return "VAR_ASSIGN";
        case AST_EXPRESSION:
            return "EXPRESSION";
        case AST_RETURN:
            return "RETURN";
        case AST_LITERAL:
            return "LITERAL";
        case AST_IDENTIFIER:
            return "IDENTIFIER";
        case AST_FUN_DEC:
            return "FUN_DEC";
        case AST_FUN_SET:
            return "FUN_SET";
        case AST_FUN_GET:
            return "FUN_GET";
        case AST_FUN_CALL:
            return "FUN_CALL";
        case AST_IF_STMT:
            return "IF_STMT";
        case AST_IF_ELSE_STMT:
            return "IF_ELSE_STMT";
        case AST_ELSE_STMT:
            return "ELSE_STMT";
        case AST_IFJ:
            return "IFJ";
        case AST_BLOCK:
            return "BLOCK";
        case AST_PARAMS:
            return "PARAMS";
        case AST_OPERATOR:
            return "OPERATOR";
        default:
            return "UNKNOWN";
    }
}

const char* tokenTypeName(TokenType type)
{
    switch (type)
    {
        case INT_LITERAL:
            return "INT_LITERAL";
        case FLOAT_LITERAL:
            return "FLOAT_LITERAL";
        case STRING_LITERAL:
            return "STRING_LITERAL";
        case MULTILINE_STRING_LITERAL:
            return "MULTILINE_STRING_LITERAL";
        case IDENTIFIER:
            return "IDENTIFIER";
        case GLOBAL_IDENTIFIER:
            return "GLOBAL_IDENTIFIER";
        case EOF_TOKEN:
            return "EOF";
        default:
            return "OTHER";
    }
}
void printASTTree(AstNode* node, int level, int isLast, int* prefix)
{
    if (!node) return;

    // Print prefix lines
    for (int i = 0; i < level; i++) printf("%s", prefix[i] ? "│  " : "   ");

    // Print branch
    if (level > 0) printf("%s─ ", isLast ? "└" : "├");

    // Print node info
    printf("[AST: %s] [TokenType: %s] [Value: ", astNodeTypeName(node->type),
           tokenTypeName(node->token.type));
    printTokenValue(&node->token);
    printf("]\n");

    // Collect non-NULL children
    int childCount = 0;
    AstNode** children = NULL;

    if (node->data)
    {
        if (node->type == AST_EXPRESSION || node->type == AST_OPERATOR ||
            node->type == AST_VAR_ASSIGN || node->type == AST_IF_STMT ||
            node->type == AST_FUN_DEC || node->type == AST_RETURN || node->type == AST_FUN_SET ||
            node->type == AST_FUN_GET || node->type == AST_FUN_CALL ||
            node->type == AST_CLASS_DEC || node->type == AST_VAR_DEC ||
            node->type == AST_ELSE_STMT || node->type == AST_IF_ELSE_STMT || node->type == AST_IFJ)
        {
            AstBin* bin = (AstBin*)node->data;
            if (bin->left) childCount++;
            if (bin->right) childCount++;
            if (childCount > 0)
            {
                children = malloc(childCount * sizeof(AstNode*));
                int idx = 0;
                if (bin->left) children[idx++] = bin->left;
                if (bin->right) children[idx++] = bin->right;
            }
        }
        else if (node->type == AST_BLOCK || node->type == AST_PARAMS)
        {
            AstN* ndata = (AstN*)node->data;
            ListItem* item = ndata->stmtList ? ndata->stmtList->firstItem : NULL;

            // Count non-NULL children
            ListItem* temp = item;
            while (temp)
            {
                if (temp->item) childCount++;
                temp = temp->next;
            }

            if (childCount > 0)
            {
                children = malloc(childCount * sizeof(AstNode*));
                int idx = 0;
                while (item)
                {
                    if (item->item) children[idx++] = item->item;
                    item = item->next;
                }
            }
        }
    }

    // Recurse into children
    for (int i = 0; i < childCount; i++)
    {
        // Only set prefix[level] to true if there are more *real* siblings after this child
        prefix[level] = (i < childCount - 1);
        printASTTree(children[i], level + 1, i == childCount - 1, prefix);
    }

    if (children) free(children);
}

/* ----------------------------------------------------- */
/* MAIN FUNCTION PART                                    */
/* ----------------------------------------------------- */

int main(int argc, char const* argv[])
{
    if (argc == 2)
    {
        Scanner* scanner = malloc(sizeof(Scanner));
        scanner->firstRead = false;
        scanner->line = 1;
        scanner->prologueRead = false;

        scanner->source = fopen(argv[argc - 1], "r");
        if (scanner->source == NULL)
        {
            fprintf(stderr, "Error: Cannot open source file '%s'\n", argv[argc - 1]);
            exit(EXIT_FAILURE);
        }
        readPrologue(scanner);
    }
    else if (argc == 3)
    {
        int prefix[100] = {0};  // max tree depth 100
        Scanner* scanner = malloc(sizeof(Scanner));
        scanner->firstRead = false;
        scanner->line = 1;
        scanner->prologueRead = false;

        scanner->source = fopen(argv[argc - 1], "r");
        if (scanner->source == NULL)
        {
            fprintf(stderr, "Error: Cannot open source file '%s'\n", argv[argc - 1]);
            exit(EXIT_FAILURE);
        }
        Parser* parser = parserInit(scanner);
        if (strcmp(argv[argc - 2], "--test-scanner") == 0)
        {
            Token* token = malloc(sizeof(Token));
            if (!token)
                errorExit(INTERNAL_ERROR, "Internal error, unable to allocate space for token", 0,
                          NULL);
            // readPrologue(scanner);
            readPrologue(scanner);
            while (token->type != EOF_TOKEN)
            {
                getNextToken(scanner, token);
                printToken(token);
            }
        }
        if (strcmp(argv[argc - 2], "--test-parser") == 0)
        {
            Token* token = malloc(sizeof(Token));
            if (!token)
                errorExit(INTERNAL_ERROR, "Internal error, unable to allocate space for token", 0,
                          NULL);
            readPrologue(scanner);
            parserAdvance(parser);
            parserAdvance(parser);
            parserAdvance(parser);
            parseProgram(parser);
            printASTTree(parser->root, 0, 1, prefix);
        }
    }

    else
    {
        errorExit(INTERNAL_ERROR, "Invalid number of arguments", 0, NULL);
    }

    return 0;
}
