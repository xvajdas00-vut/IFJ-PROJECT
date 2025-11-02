/**
 * @file parser.h
 * @author Filip Knapo (xknapof00)
 * @brief
 * @version 0.1
 * @date 2025-10-29
 *
 * @copyright Copyright (c) 2025
 *
 */

#include "parser.h"

#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>

#include "error.h"

/* ----------------------------------------------------- */
/* Parser functions                                      */
/* ----------------------------------------------------- */

void parserInit(Parser* parser, Scanner* scanner)
{
    parser = malloc(sizeof(Parser));

    if (!parser) errorExit(INTERNAL_ERROR, "Unable to allocate space for Parser");

    parser->scanner = scanner;
    getNextToken(scanner, &parser->current);
    parser->root = NULL;
}

void parserAdvance(Parser* parser)
{
    getNextToken(&parser->scanner, &parser->current);
}

bool parserValidate(Parser* parser, TokenType type)
{
    return parser->current.type == type;
}

/* ----------------------------------------------------- */
/* SLL Functions                                         */
/* ----------------------------------------------------- */

SLList* listInit(void)
{
    SLList* list = malloc(sizeof(SLList));
    if (!list) errorExit(INTERNAL_ERROR, "Unable to allocate space for SLList");

    list->count = 0;
    list->firstItem = NULL;
    list->lastItem = NULL;
    return list;
}

void listAppend(SLList* list, AstNode* node)
{
    ListItem* item = malloc(sizeof(ListItem));
    if (!item) errorExit(INTERNAL_ERROR, "Unable to allocate space for Parser");

    item->item = node;
    item->next = NULL;

    if (list->lastItem)
        list->lastItem->next = item;
    else
        list->firstItem = item;

    list->lastItem = item;
    list->count++;
}

void listDispose(SLList* list)
{
    ListItem* listItem = list->firstItem;
    while (listItem)
    {
        astDispose(listItem->item);
        ListItem* temp = listItem->next;
        free(listItem);
        listItem = temp;
    }

    free(list);
    list = NULL;
}

/* ----------------------------------------------------- */
/* AST Functions                                         */
/* ----------------------------------------------------- */

void astInit(AstNode* tree)
{
    tree = NULL;
}

void astDispose(AstNode* tree)
{
    if (tree->type < 7)
    {
        AstBin* data = tree->data;
        if (!data) return;

        astDispose(data->left);
        astDispose(data->right);
        free(data);
    }
    else
    {
        AstN* data = tree->data;
        if (!data) return;
        listDispose(data->stmtList);
        free(data);
    }
    free(tree);
}

AstNode* astCreateNode(AstNodeType type)
{
    AstNode* node = malloc(sizeof(AstNode));
    if (!node) errorExit(INTERNAL_ERROR, "Unable to allocate space for Node");
    switch (type)
    {
        case AST_CLASS_DEC:
        case AST_VAR_DEC:
        case AST_VAR_ASSIGN:
        case AST_EXPRESSION:
        case AST_RETURN:
        case AST_FUN_DEC:
        case AST_IF_STMT:
        case AST_IF_ELSE_STMT:
        case AST_ELSE_STMT:
        {
            AstBin* data = malloc(sizeof(AstBin));
            if (!data) errorExit(INTERNAL_ERROR, "Unable to allocate space for Node");
            node->data = data;
            data->left = NULL;
            data->right = NULL;
            break;
        }
        case AST_BLOCK:
        case AST_PARAMS:
        {
            SLList* list = listInit();
            AstN* data = malloc(sizeof(AstN));
            if (!data) errorExit(INTERNAL_ERROR, "Unable to allocate space for Node");
            node->data = data;
            data->stmtList = list;
            break;
        }
        default:
            node->data == NULL;
            break;
    }
    node->type = type;

    return node;
}

/* ----------------------------------------------------- */
/* Parser Gramatic Functions                             */
/* ----------------------------------------------------- */

void parseProgram(Parser* parser)
{
    parser->root = parseClassDec(parser);
    parserAdvance(parser);
    if (!parserValidate(parser, EOF_TOKEN)) errorExit(SYNTAX_ERROR, "Invalid syntax expected EOF");
}

AstNode* parseClassDec(Parser* parser)
{
    AstNode* node = astCreateNode(AST_CLASS_DEC);

    if (!parserValidate(parser, KW_CLASS))
        errorExit(SYNTAX_ERROR, "Invalid syntax expected 'class'");
    parserAdvance(parser);
    if (!parserValidate(parser, IDENTIFIER))
        errorExit(SYNTAX_ERROR, "Invalid syntax expected identifier");
    node->token = parser->current;

    AstBin* data = node->data;
    parserAdvance(parser);
    data->right = parseBlock(parser);
    return node;
}

AstNode* parseBlock(Parser* parser)
{
    if (!parserValidate(parser, LCURLY)) errorExit(SYNTAX_ERROR, "Invalid syntax expected '{'");
    parserAdvance(parser);
    if (!parserValidate(parser, EOL)) errorExit(SYNTAX_ERROR, "Invalid Syntax expected new line");

    AstNode* node = astCreateNode(AST_BLOCK);
    AstN* data = node->data;
    parserAdvance(parser);
    parseStList(parser, data->stmtList);
    return node;
}

void parseStList(Parser* parser, SLList* list)
{
    AstNode* node;
    bool isStatement = true;

    while (isStatement)
    {
        if (parserValidate(parser, KW_IFJ))
        {
            node = parseIfj(parser);
            listAppend(list, node);
        }
        else if (parserValidate(parser, LCURLY))
        {
            node = parseBlock(parser);
            listAppend(list, node);
        }
        else if (parserValidate(parser, KW_RETURN))
        {
            node = parseReturn(parser);
            listAppend(list, node);
        }
        else if (parserValidate(parser, KW_STATIC))
        {
            node = parseFunDec(parser);
            listAppend(list, node);
        }
        else if (parserValidate(parser, KW_IF))
        {
            node = parseIf(parser);
            listAppend(list, node);
        }
        else if (parserValidate(parser, KW_VAR))
        {
            node = parseVarDec(parser);
            listAppend(list, node);
        }
        else if (parserValidate(parser, IDENTIFIER) || parserValidate(parser, GLOBAL_IDENTIFIER))
        {
            node = parseVarAssign(parser);
            listAppend(list, node);
        }

        else
        {
            break;
        }
    }
}

AstNode* parseFunDec(Parser* parser)
{
    AstNode* node = astCreateNode(AST_FUN_DEC);
    AstBin* data = node->data;
    if (!parserValidate(parser, KW_STATIC))
        errorExit(SYNTAX_ERROR, "Invalid syntax, expected 'static'");
    parserAdvance(parser);
    if (!parserValidate(parser, IDENTIFIER))
        errorExit(SYNTAX_ERROR, "Invalid syntax, expected function name");
    node->token = parser->current;
    parserAdvance(parser);

    if (parserValidate(parser, LPAR))
    {
        data->left = parseParams(parser);
        if (!parserValidate(parser, RPAR)) errorExit(SYNTAX_ERROR, "Invalid syntax, expected ')'");
        data->right = parseBlock(parser);
    }
    else if (parserValidate(parser, ASSIGN))
    {
        AstNode* params = astCreateNode(AST_PARAMS);
        AstN* paramsData = params->data;
        data->left = params;

        if (!parserValidate(parser, LPAR)) errorExit(SYNTAX_ERROR, "Invalid syntax, expected '('");
        if (parserValidate(parser, IDENTIFIER))
        {
            AstNode* leaf = astCreateNode(AST_IDENTIFIER);
            leaf->token = parser->current;
            listAppend(paramsData, leaf);
        }
        else
        {
            AstNode* leaf = astCreateNode(AST_GLOBAL_IDENTIFIER);
            leaf->token = parser->current;
            listAppend(paramsData, leaf);
        }
        if (!parserValidate(parser, RPAR)) errorExit(SYNTAX_ERROR, "Invalid syntax, expected ')'");
    }
    else if (parserValidate(parser, LCURLY))
    {
        data->right = parseBlock(parser);
    }
    else
    {
        errorExit(SYNTAX_ERROR, "Invalid syntax, expected '(' or '=' or '{' after identifier");
    }
}
AstNode* parseParams(Parser* parser)
{
    AstNode* node = astCreateNode(AST_PARAMS);
    AstN* data = node->data;
    parserAdvance(parser);
    while (parserValidate(parser, IDENTIFIER) || parserValidate(parser, GLOBAL_IDENTIFIER))
    {
        if (parser->current.type == IDENTIFIER)
        {
            AstNode* leaf = astCreateNode(AST_IDENTIFIER);
            leaf->token = parser->current;
            listAppend(data->stmtList, leaf);
        }
        else
        {
            AstNode* leaf = astCreateNode(AST_GLOBAL_IDENTIFIER);
            leaf->token = parser->current;
            listAppend(data->stmtList, leaf);
        }
        parserAdvance(parser);
    }
    if (data->stmtList->count > 0) return node;
    return NULL;
}

AstNode* parseFunCall(Parser* parser)
{
    if (!parserValidate(parser, IDENTIFIER))
        errorExit(SYNTAX_ERROR, "Invalid syntax, expected function identifier");
    parserAdvance(parser);
    if (!parserValidate(parser, LPAR))
        errorExit(SYNTAX_ERROR, "Invalid syntax, expected '(' after identifier");
    AstNode* node = astCreateNode(AST_FUN_CALL);
    AstBin* data = node->data;
}
AstNode* parseIfj(Parser* parser);
AstNode* parseIfjTail(Parser* parser);
AstNode* parseVarDec(Parser* parser);
AstNode* parseVarAssign(Parser* parser);
AstNode* parseReturn(Parser* parser);
AstNode* parseReturnTail(Parser* parser);
AstNode* parseIf(Parser* parser);
AstNode* parseElse(Parser* parser);
AstNode* parseExp(Parser* parser);
