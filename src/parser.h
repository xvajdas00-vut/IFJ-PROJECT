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

#ifndef PARSER_H
#define PARSER_H

#include <stdbool.h>
#include <stdio.h>

#include "scanner.h"

/**
 * @brief Item of list with pointer to AST node and next item of list
 *
 */
typedef struct ListItem
{
    void* item;
    struct ListItem* next;
} ListItem;

/**
 * @brief List for saving nodes as AST childrenn in certain node types
 *
 */
typedef struct
{
    long count;
    ListItem* firstItem;
} SLList;

/**
 * @brief Types of nodes in AST
 *
 */
typedef enum
{
    PROGRAMM,
    DEC_FUNC,
    DEC_VAR,
    EXPRESSION,
    IF_STMT,
    ELSE_STMT,
    RETURN,
} AstNodeType;

/**
 * @brief Default type of node
 *
 */
typedef struct AstNodeStruct
{
    AstNodeType type;
    Token token;
    void* data;  // ukazatel na konkrétní node typ
} AstNode;

/**
 * @brief Node data used for expressions
 *
 */
typedef struct AstDataExpression
{
    Token token;
    AstNode* left;
    AstNode* right;
} AstDataExpression;

typedef struct
{
    Token token;
    AstDataExpression* condition;
    SLList* stmtList;
} AstDataIf;

typedef struct
{
    Token token;
    SLList* stmtList;
} AstDataBlock;

#endif  // PARSER_H