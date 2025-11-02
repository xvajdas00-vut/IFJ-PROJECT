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

/* ----------------------------------------------------- */
/* Forward declarations                                  */
/* ----------------------------------------------------- */

typedef struct Parser;
typedef struct ListItem;
typedef struct SLList;
typedef struct AstNodeStruct;
typedef struct AstDataExpression;
typedef struct AstDataIf;
typedef struct AstDataBlock;

/* ----------------------------------------------------- */
/* Single Linked List Structs                            */
/* ----------------------------------------------------- */

/**
 * @brief Item of list with pointer to AST node and next item of list
 *
 */
typedef struct
{
    struct AstNodeStruct* item;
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
    ListItem* lastItem;
} SLList;

/* ----------------------------------------------------- */
/* Abstract Syntactic Tree (AST) Structs                 */
/* ----------------------------------------------------- */

/**
 * @brief Types of nodes in AST
 *
 */
typedef enum
{
    AST_CLASS_DEC,
    AST_VAR_DEC,
    AST_VAR_ASSIGN,
    AST_EXPRESSION,
    AST_RETURN,
    AST_LITERAL,
    AST_IDENTIFIER,
    AST_GLOBAL_IDENTIFIER,
    AST_FUN_DEC,
    AST_FUN_SET,
    AST_FUN_GET,
    AST_FUN_CALL,
    AST_IF_STMT,
    AST_IF_ELSE_STMT,
    AST_ELSE_STMT,
    AST_IFJ,
    AST_BLOCK,
    AST_PARAMS
} AstNodeType;

/**
 * @brief Default type of node
 *
 */
typedef struct
{
    AstNodeType type;  // Type of Node in AST
    Token token;       // Token
    void* data;        // Pointer to Children of AST Binary or with 3 or more
} AstNode;

/**
 * @brief Node data used for Bin Trees
 *
 */
typedef struct
{
    AstNode* right;  // Subtree of condition
    AstNode* left;   // Body of if statment
} AstBin;

/**
 * @brief Node data used for Trees with x children
 *
 */
typedef struct
{
    SLList* stmtList;  // Body of Block
} AstN;

/* ----------------------------------------------------- */
/* Parser Struct                                         */
/* ----------------------------------------------------- */

typedef struct
{
    Scanner* scanner;
    Token current;
    AstNode* root;
} Parser;

/* ----------------------------------------------------- */
/* Parser functions                                      */
/* ----------------------------------------------------- */

/**
 * @brief Initialization of parser struct
 *
 * @param parser is pointer to uninitialized struct Parser
 * @param scanner pointer to initialized struct Scanner
 */
void parserInit(Parser* parser, Scanner* scanner);

/**
 * @brief load of next token to parser
 *
 * @param parser - pointer to initialized struct Parser
 */
void parserAdvance(Parser* parser);

/**
 * @brief Validates if curent token has correct type
 *
 * @param type is TokenType that we want to validate
 */
bool parserValidate(Parser* parser, TokenType type);

/* ----------------------------------------------------- */
/* SLL Functions                                         */
/* ----------------------------------------------------- */

SLList* listInit();
void listAppend(SLList* list, AstNode* node);
void listDispose(SLList* list);

/* ----------------------------------------------------- */
/* AST Functions                                         */
/* ----------------------------------------------------- */

void astInit(AstNode* tree);
void astDispose(AstNode* tree);
AstNode* astCreateNode(AstNodeType type);

/* ----------------------------------------------------- */
/* Parser Gramatic Functions                             */
/* ----------------------------------------------------- */

void parseProgram(Parser* p);
void parseStList(Parser* p, SLList* list);
AstNode* parseBlock(Parser* p);
AstNode* parseClassDec(Parser* p);
AstNode* parseStatement(Parser* p);
AstNode* parseFunDec(Parser* p);
AstNode* parseFunCall(Parser* parser);
AstNode* parseParams(Parser* p);
AstNode* parseIfj(Parser* p);
AstNode* parseIfjTail(Parser* p);
AstNode* parseVarDec(Parser* p);
AstNode* parseVarAssign(Parser* p);
AstNode* parseReturn(Parser* p);
AstNode* parseReturnTail(Parser* p);
AstNode* parseIf(Parser* p);
AstNode* parseElse(Parser* p);
AstNode* parseExp(Parser* p);

#endif  // PARSER_H